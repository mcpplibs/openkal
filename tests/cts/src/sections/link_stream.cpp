module okc.link;

import openkal.types;
import openkal.version;
import openkal.macros;
import openkal.stream;
import openkal.link;
import openkal.process;   // a pipe is the handle a stream with handles carries
import openkal.task;
import openkal.time;
import openkal.fs;     // a rendezvous at a name is in a directory (0.17)
import okc.report;
import okc.spec;
import okc.atomic;

namespace okc::link {
#ifdef MCPP_FEATURE_LINK
namespace {

// Helpers that spell the calls this section makes in 0.27's link (clause 7.22).
constexpr kal_uintptr kStream = 0;
int listen_address(const kal_endpoint* e, kal_listener* out) { const kal_place p{sizeof(kal_place), kal_dir{}, nullptr, 0, e}; return kal_link_listen(kStream, &p, out); }
int connect_address(const kal_endpoint* e, kal_link* out) { const kal_place p{sizeof(kal_place), kal_dir{}, nullptr, 0, e}; return kal_link_connect(kStream, &p, out); }
int listen_name(kal_uintptr shape, kal_dir d, const char* n, kal_uintptr len, kal_listener* out) { const kal_place p{sizeof(kal_place), d, n, len, nullptr}; return kal_link_listen(shape, &p, out); }
int connect_name(kal_uintptr shape, kal_dir d, const char* n, kal_uintptr len, kal_link* out) { const kal_place p{sizeof(kal_place), d, n, len, nullptr}; return kal_link_connect(shape, &p, out); }
kal_stream link_stream(kal_link l) { return kal_stream_of(kal_handle{kal::macros::KAL_KIND_LINK_M, l.h}); }
void link_close(kal_link l) { kal_close(kal_handle{kal::macros::KAL_KIND_LINK_M, l.h}); }
void listener_close(kal_listener l) { kal_close(kal_handle{kal::macros::KAL_KIND_LISTENER_M, l.h}); }
int endpoint_of(kal_uintptr kind, kal_uintptr h, int which, kal_endpoint* out) { return kal_link_endpoint(kal_handle{kind, h}, which, out); }
}
#endif

#ifdef MCPP_FEATURE_LINK
namespace {

// The loopback address, written byte by byte because that is what an endpoint
// carries. Constructing it here rather than parsing a string is the whole point
// of clause 3.4: this suite resolves no name.
kal_endpoint loopback_v4(kal_u32 port) {
    kal_endpoint ep{};
    ep.addr[0] = 127; ep.addr[1] = 0; ep.addr[2] = 0; ep.addr[3] = 1;
    ep.addr_len = 4;
    ep.port = port;
    return ep;
}

#if defined(MCPP_FEATURE_TASK) && defined(MCPP_FEATURE_TIME)
// The two contexts of the observation that a connection's directions are
// independent. One reads from the client end and waits; the other, after a
// bound, writes from the server end so that the reader is released whatever
// the implementation did. The bound is what turns a serialised implementation
// into an observation that does not hold rather than a suite that never ends.
kal_stream g_reader_stream{};
kal_stream g_releaser_stream{};
constexpr kal_u64 kReleaseAfterNs = 2000ull * 1000ull * 1000ull;

void reads_and_waits(void*) {
    char b[8];
    kal_stream_read(g_reader_stream, b, sizeof b);
}

void releases_the_reader(void*) {
    kal_time_sleep(kReleaseAfterNs);
    const char x = 'r';
    kal_stream_write(g_releaser_stream, &x, 1);
}

// The context of the observation that ending the read direction ends a read
// waiting in it: it reads once, and records what the read answered.
kal_stream g_waiting_stream{};
volatile kal_intptr g_waiting_answer = -1;
volatile kal_u32 g_waiting_done = 0;

void waits_for_the_end(void*) {
    char b[8];
    g_waiting_answer = kal_stream_read(g_waiting_stream, b, sizeof b);
    okc::store_release(&g_waiting_done, 1u);
    kal_uintptr woken = 0;
    kal_task_wake(const_cast<const kal_u32*>(&g_waiting_done), 1, &woken);
}
#endif

}  // namespace
#endif

void run_streams() {
    heading("openkal.link: streams");
#ifndef MCPP_FEATURE_LINK
    unobserved(kind::behaviour, "openkal.link", "the interface was not selected");
    return;
#else
    claim("kal_props(kal::macros::KAL_IFACE_LINK_M)", kal_props(kal::macros::KAL_IFACE_LINK_M));

    // A LISTENER ON PORT ZERO, AND THE PORT READ BACK. The environment chooses
    // the port, so a suite that named one would fail on a machine where that
    // port was in use --- and would be examining the machine rather than the
    // implementation. Reading it back is also the observation that
    // kal_link_endpoint answers for a listener, which is the inverse clause 7.11 requires.
    kal_endpoint want = loopback_v4(0);
    kal_listener listener{};
    const int lrc = listen_address(&want, &listener);
    if (lrc != kal_ok) {
        unobserved(kind::behaviour, "openkal.link",
                   "a loopback listener could not be opened in this environment");
        return;
    }
    observe(kind::behaviour, true, "a listener opens on the loopback address");

    kal_endpoint bound{};
    const int brc = endpoint_of(kal::macros::KAL_KIND_LISTENER_M, listener.h, kal::macros::KAL_LINK_LOCAL_M, &bound);
    observe(kind::behaviour, brc == kal_ok && bound.port != 0,
            "a listener opened on port zero reports the port it was given");
    observe(kind::behaviour, brc == kal_ok && bound.addr_len == 4,
            "the reported endpoint carries the length of the address it holds");

    if (brc != kal_ok || bound.port == 0) {
        listener_close(listener);
        return;
    }

    // A connection to that listener, accepted, and bytes carried across it. The
    // transfer uses kal_stream_read and kal_stream_write and not an operation of
    // this interface, which is the property that makes a connection a stream.
    kal_endpoint to = loopback_v4(bound.port);
    kal_link client{};
    const int crc = connect_address(&to, &client);
    observe(kind::behaviour, crc == kal_ok, "a connection to the listener is established");
    if (crc != kal_ok) { listener_close(listener); return; }

    kal_link server{};
    const int arc = kal_link_accept(listener, &server);
    observe(kind::behaviour, arc == kal_ok, "the listener accepts the connection");
    if (arc != kal_ok) { link_close(client); listener_close(listener); return; }

    // The streams the connections own. Borrowed and released with the
    // connection, which is the arrangement openkal.fs already uses.
    const kal_stream cs{link_stream(client)};
    const kal_stream ss{link_stream(server)};

    {
        const char msg[] = "openkal";
        const kal_intptr w = kal_stream_write(cs, msg, sizeof msg - 1);
        observe(kind::behaviour, w == static_cast<kal_intptr>(sizeof msg - 1),
                "a connection carries bytes through the stream operations");

        char buf[16] = {0};
        const kal_intptr r = kal_stream_read(ss, buf, sizeof buf);
        bool same = r == static_cast<kal_intptr>(sizeof msg - 1);
        for (kal_intptr i = 0; same && i < r; ++i)
            if (buf[i] != msg[i]) same = false;
        observe(kind::behaviour, same, "the bytes read are the bytes written");
    }

    // A CONNECTION HAS TWO INDEPENDENT DIRECTIONS. Version 0.13, clause 6.6.
    //
    // A context waits in a read on the client end. Another context writes on
    // the same end, and that write shall complete without waiting for the read.
    // A third context releases the reader after two seconds, so an
    // implementation that serialises the directions makes the write take that
    // long, which is observed, instead of waiting for ever.
#if defined(MCPP_FEATURE_TASK) && defined(MCPP_FEATURE_TIME)
    {
        g_reader_stream = cs;
        g_releaser_stream = ss;
        kal_task reader{}, releaser{};
        const int re = kal_task_start(reads_and_waits, nullptr, &reader);
        const int le = re == kal_ok
            ? kal_task_start(releases_the_reader, nullptr, &releaser) : re;
        if (re == kal_ok && le == kal_ok) {
            kal_time_sleep(200ull * 1000ull * 1000ull);
            const kal_duration t0 = kal_time_monotonic();
            const char y = 'w';
            const kal_intptr w = kal_stream_write(cs, &y, 1);
            const kal_duration elapsed = kal_time_monotonic() - t0;
            observe(kind::behaviour,
                    w == 1 && elapsed < kReleaseAfterNs / 2,
                    "a write is not delayed by a read waiting on the same connection");
            char b[4];
            kal_stream_read(ss, b, 1);
            kal_task_join(releaser);
            kal_task_join(reader);
        } else {
            if (re == kal_ok) {
                const char x = 'r';
                kal_stream_write(ss, &x, 1);
                kal_task_join(reader);
            }
            unobserved(kind::behaviour,
                       "a write is not delayed by a read waiting on the same connection",
                       "an execution context could not be started");
        }
    }
#else
    unobserved(kind::behaviour,
               "a write is not delayed by a read waiting on the same connection",
               "the observation needs openkal.task and openkal.time");
#endif

    // The peer of each end is the other end. Observed on the accepted side,
    // whose peer is the client's local address; the two are the same machine
    // here, so what is asserted is that the lengths agree and the call answers.
    {
        kal_endpoint peer{};
        const int rc = endpoint_of(kal::macros::KAL_KIND_LINK_M, server.h, kal::macros::KAL_LINK_PEER_M, &peer);
        observe(kind::behaviour, rc == kal_ok && peer.addr_len == 4,
                "an accepted connection reports its peer");
    }

    // HALF-CLOSURE IS WHAT DISTINGUISHES A CONNECTION FROM A FILE, and it is
    // observed only where the implementation claims it. An implementation that
    // cannot express it refuses and withholds the position, and both of those
    // are conforming; what would not be conforming is claiming the position and
    // then refusing.
    {
        const bool claims = kal::link::has(kal::link::halfclose);
        const int rc = kal::link::shutdown(client, kal::link::shut::write);
        if (claims) {
            observe(kind::behaviour, rc == kal_ok,
                    "a claimed half-closure is performed when asked for");
            char buf[4] = {0};
            const kal_intptr r = kal_stream_read(ss, buf, sizeof buf);
            observe(kind::behaviour, r == 0,
                    "the peer observes end of input after a half-closure");
        } else {
            observe(kind::behaviour, rc == kal_err_not_supported,
                    "an unclaimed half-closure is refused rather than ignored");
        }
    }

    // ENDING THE READ DIRECTION ENDS A READ WAITING IN IT (0.17). A program ends
    // a connection that another of its contexts reads from by ending the
    // direction; the waiting read reports the end of input, as every later
    // read does. One system left the read pending, and a program waited two
    // minutes for its reader there alone. On a connection of its own, whose
    // peer has sent nothing and ended nothing, so the read does wait; bounded:
    // after two seconds both ends are released whatever the implementation did.
#if defined(MCPP_FEATURE_TASK) && defined(MCPP_FEATURE_TIME)
    if (kal::link::has(kal::link::halfclose)) {
        kal_link near{}, far{};
        if (connect_address(&to, &near) == kal_ok && kal_link_accept(listener, &far) == kal_ok) {
            g_waiting_stream = link_stream(far);
            kal_task waiter{};
            if (kal_task_start(waits_for_the_end, nullptr, &waiter) == kal_ok) {
                kal_time_sleep(200ull * 1000ull * 1000ull);
                const bool waited = okc::load_acquire(&g_waiting_done) == 0;
                const kal_duration t0 = kal_time_monotonic();
                const int rc = kal::link::shutdown(far, kal::link::shut::read);
                while (okc::load_acquire(&g_waiting_done) == 0 && kal_time_monotonic() - t0 < kReleaseAfterNs)
                    kal_task_wait(const_cast<const kal_u32*>(&g_waiting_done), 0, 50ull * 1000ull * 1000ull);
                const bool ended = okc::load_acquire(&g_waiting_done) != 0;
                const kal_duration took = kal_time_monotonic() - t0;
                if (!ended) kal::link::shutdown(near, kal::link::shut::both);   // the peer's end releases it
                kal_task_join(waiter);
                const bool held = waited && rc == kal_ok && ended && g_waiting_answer == 0;
                observe(kind::behaviour, held,
                        "ending the read direction ends a read waiting in it with the end of input");
                if (!held) {
                    put(waited ? "  the read waited; " : "  the read did not wait; ");
                    put("the shutdown answered "); put_signed(rc);
                    put(ended ? ", the read ended after " : ", the read was still waiting after ");
                    put_signed(static_cast<long long>(took / 1000000ull)); put(" ms");
                    if (ended) { put(" and answered "); put_signed(static_cast<long long>(g_waiting_answer)); }
                    put("\n");
                }
                char b[4];
                observe(kind::behaviour, kal_stream_read(link_stream(far), b, sizeof b) == 0,
                        "and a later read reports the end of input too");
            } else {
                unobserved(kind::behaviour, "ending the read direction ends a read waiting in it",
                           "an execution context could not be started");
            }
        } else {
            unobserved(kind::behaviour, "ending the read direction ends a read waiting in it",
                       "a second connection could not be made");
        }
        if (near.h) link_close(near);
        if (far.h) link_close(far);
    }
#endif

    link_close(server);
    link_close(client);
    listener_close(listener);

    // An endpoint whose length this implementation does not know is refused
    // rather than read as one it does. This is the evolution rule of the
    // endpoint type, and an implementation that ignored the length would
    // misread every address a later revision defines.
    {
        kal_endpoint odd{};
        odd.addr_len = 7;     // not 4, not 16, not 20
        odd.port = 9;
        kal_link c{};
        const int rc = connect_address(&odd, &c);
        observe(kind::behaviour, rc == kal_err_invalid,
                "an endpoint of unknown length is refused, not misread");
        if (rc == kal_ok) link_close(c);
    }

    // A RENDEZVOUS AT A NAME (version 0.17), where the working directory's
    // volume claims it. The listener does not remove its name, so the name is
    // removed before and after.
#ifdef MCPP_FEATURE_FS
    {
        const kal_dir here = kal::fs::working();
        const char name[] = "okc-rendezvous";
        const kal_uintptr len = sizeof name - 1;
        if ((kal_fs_props(here) & kal::fs::local_endpoint.bits) != 0) {
            kal_fs_remove(here, name, len);
            kal_listener l{};
            const int lr = listen_name(kStream, here, name, len, &l);
            observe(kind::behaviour, lr == kal_ok, "a listener is opened at a name");
            if (lr == kal_ok) {
                kal_listener second{};
                observe(kind::behaviour, listen_name(kStream, here, name, len, &second) == kal_err_exists,
                        "a second listener at the same name is refused with kal_err_exists");
                kal_link c{}, s{};
                const int cr = connect_name(kStream, here, name, len, &c);
                observe(kind::behaviour, cr == kal_ok, "a connection is made at the name");
                if (cr == kal_ok && kal_link_accept(l, &s) == kal_ok) {
                    const kal_stream cs = link_stream(c), sst = link_stream(s);
                    char b[4] = {};
                    const bool moved = kal_stream_write(cs, "okc", 3) == 3
                                       && kal_stream_read(sst, b, 3) == 3 && b[0] == 'o' && b[2] == 'c';
                    observe(kind::behaviour, moved, "bytes cross a connection made at a name");
                    kal_endpoint ep{};
                    observe(kind::behaviour, endpoint_of(kal::macros::KAL_KIND_LINK_M, s.h, kal::macros::KAL_LINK_PEER_M, &ep) == kal_err_not_supported,
                            "a connection made at a name has no address to report");
                    link_close(s);
                }
                if (cr == kal_ok) link_close(c);
                listener_close(l);
            }
            kal_fs_remove(here, name, len);
            kal_link none{};
            observe(kind::behaviour, connect_name(kStream, here, name, len, &none) == kal_err_not_found,
                    "a connection at a name nothing listens at is kal_err_not_found");
        } else {
            unobserved(kind::behaviour, "a rendezvous at a name",
                       "the working directory does not claim KAL_FS_PROP_LOCAL_ENDPOINT");
        }
    }

    // A STREAM WITH HANDLES (0.27): the shape a protocol another program defines uses --- bytes as
    // written, and handles beside them, received no later than the first byte they were sent with,
    // and as files, since the environment conveys no kind.
    {
        const kal_dir here = kal::fs::working();
        const char name[] = "okc-stream-handles";
        const kal_uintptr len = sizeof name - 1;
        constexpr kal_uintptr kHandles = kal::macros::KAL_LINK_HANDLES_M;
        kal_uintptr bytes = 0, most = 0;
        const int le = kal_link_limits(kHandles, &bytes, &most);
        if (!kal::link::has(kal::link::stream_handles)) {
            observe(kind::behaviour, le == kal_err_not_supported,
                    "a stream with handles not claimed is kal_err_not_supported");
        } else if ((kal_fs_props(here) & kal::fs::local_endpoint.bits) == 0) {
            unobserved(kind::behaviour, "a stream with handles",
                       "the working directory does not claim KAL_FS_PROP_LOCAL_ENDPOINT");
        } else {
            observe(kind::behaviour, le == kal_ok && most >= 1, "a stream with handles conveys at least one");
            kal_fs_remove(here, name, len);
            kal_listener l{};
            kal_link c{}, s{};
            const bool made = listen_name(kHandles, here, name, len, &l) == kal_ok
                           && connect_name(kHandles, here, name, len, &c) == kal_ok
                           && kal_link_accept(l, &s) == kal_ok;
            observe(kind::behaviour, made, "a stream with handles is reached at a name");
            kal_stream mine{}, theirs{};
            if (made && kal_process_pipe(&mine, &theirs) == kal_ok) {
                kal_handle h{ kal::macros::KAL_KIND_STREAM_OWNED_M, theirs.h };
                kal_message m{ sizeof(kal_message), const_cast<char*>("fd"), 2, &h, 1 };
                kal_uintptr sent = 0;
                observe(kind::behaviour, kal_link_send(c, &m, &sent) == kal_ok && sent == 2,
                        "a send conveys a handle with its bytes");
                kal_close(h);   // the sender's own; the receiver's copy stays
                kal_handle got[64]{};
                char buf[8] = {};
                kal_message few{ sizeof(kal_message), buf, sizeof buf, got, most > 1 ? most - 1 : 0 };
                if (most > 1)
                    observe(kind::behaviour, kal_link_receive(s, &few) == kal_err_invalid,
                            "a receive with room for fewer handles than a send conveys is kal_err_invalid");
                kal_message r{ sizeof(kal_message), buf, sizeof buf, got, most <= 64 ? most : 64 };
                const bool received = most <= 64 && kal_link_receive(s, &r) == kal_ok && r.len == 2
                    && buf[0] == 'f' && r.count == 1 && got[0].kind == kal::macros::KAL_KIND_FILE_M;
                observe(kind::behaviour, received, "the handle is received with the bytes, as a file");
                if (received) {
                    const kal_stream copy = kal_stream_of(got[0]);
                    const bool wrote = kal_stream_write(copy, "ok", 2) == 2;
                    kal_close(got[0]);
                    char back[4];
                    observe(kind::behaviour, wrote && kal_stream_read(mine, back, sizeof back) == 2 && back[0] == 'o',
                            "what is written through the received handle is read at the pipe's far end");
                }
                kal_message bare{ sizeof(kal_message), nullptr, 0, &h, 1 };
                observe(kind::behaviour, kal_link_send(c, &bare, &sent) == kal_err_invalid,
                        "handles with no byte to travel with are kal_err_invalid");
                kal_close(kal_handle{ kal::macros::KAL_KIND_STREAM_OWNED_M, mine.h });
            }
            if (made) { link_close(s); link_close(c); }
            if (l.h) listener_close(l);
            kal_fs_remove(here, name, len);
        }
    }
#endif
#endif
}

}
