module okc.link;

import openkal.types;
import openkal.version;
import openkal.macros;
import openkal.stream;
import openkal.process;
import openkal.link;
import openkal.fs;      // a channel reached by a name is in a directory
import okc.report;
import okc.spec;

namespace okc::link {
#ifdef MCPP_FEATURE_LINK
namespace {

// The calls of 0.26's net and channel interfaces, spelled in 0.27's link (clause 7.22).
constexpr kal_uintptr kStream = 0;
constexpr kal_uintptr kMessages = kal::macros::KAL_LINK_MESSAGE_M | kal::macros::KAL_LINK_HANDLES_M;
int listen_address(const kal_endpoint* e, kal_listener* out) { const kal_place p{sizeof(kal_place), kal_dir{}, nullptr, 0, e}; return kal_link_listen(kStream, &p, out); }
int connect_address(const kal_endpoint* e, kal_link* out) { const kal_place p{sizeof(kal_place), kal_dir{}, nullptr, 0, e}; return kal_link_connect(kStream, &p, out); }
int listen_name(kal_uintptr shape, kal_dir d, const char* n, kal_uintptr len, kal_listener* out) { const kal_place p{sizeof(kal_place), d, n, len, nullptr}; return kal_link_listen(shape, &p, out); }
int connect_name(kal_uintptr shape, kal_dir d, const char* n, kal_uintptr len, kal_link* out) { const kal_place p{sizeof(kal_place), d, n, len, nullptr}; return kal_link_connect(shape, &p, out); }
kal_stream link_stream(kal_link l) { return kal_stream_of(kal_handle{kal::macros::KAL_KIND_LINK_M, l.h}); }
void link_close(kal_link l) { kal_close(kal_handle{kal::macros::KAL_KIND_LINK_M, l.h}); }
void listener_close(kal_listener l) { kal_close(kal_handle{kal::macros::KAL_KIND_LISTENER_M, l.h}); }
int endpoint_of(kal_uintptr kind, kal_uintptr h, int which, kal_endpoint* out) { return kal_link_endpoint(kal_handle{kind, h}, which, out); }
int msg_send(kal_link l, const void* bytes, kal_uintptr len, const kal_handle* hs, kal_uintptr n) {
    kal_message m{sizeof(kal_message), const_cast<void*>(bytes), len, const_cast<kal_handle*>(hs), n};
    kal_uintptr sent = 0;
    return kal_link_send(l, &m, &sent);
}
int msg_receive(kal_link l, void* bytes, kal_uintptr room, kal_uintptr* len, kal_handle* hs, kal_uintptr slots, kal_uintptr* count) {
    kal_message m{sizeof(kal_message), bytes, room, hs, slots};
    const int e = kal_link_receive(l, &m);
    *len = m.len; *count = m.count;
    return e;
}
}
#endif

#ifdef MCPP_FEATURE_LINK
namespace {

bool same(const char* a, const char* b, kal_uintptr n) {
    for (kal_uintptr i = 0; i < n; ++i)
        if (a[i] != b[i]) return false;
    return true;
}

// One message of bytes and no handle, received whole into room enough.
bool round_trip(kal_channel from, kal_channel to, const char* text, kal_uintptr n) {
    if (msg_send(from, text, n, nullptr, 0) != kal_ok) return false;
    char buf[64];
    kal_uintptr len = 0, count = 0;
    return msg_receive(to, buf, sizeof buf, &len, nullptr, 0, &count) == kal_ok
        && len == n && count == 0 && same(buf, text, n);
}

void messages() {
    kal_channel a{}, b{};
    if (kal_link_pair(kMessages, &a, &b) != kal_ok) {
        observe(kind::behaviour, false, "a pair of endpoints is made");
        return;
    }
    observe(kind::behaviour, round_trip(a, b, "first", 5) && round_trip(b, a, "back", 4),
            "a message sent on one endpoint is received on the other, either way");

    observe(kind::behaviour,
            msg_send(a, "one", 3, nullptr, 0) == kal_ok && msg_send(a, "two!", 4, nullptr, 0) == kal_ok,
            "two messages are sent");
    char small[2];
    kal_uintptr len = 0, count = 0;
    observe(kind::behaviour,
            msg_receive(b, small, sizeof small, &len, nullptr, 0, &count) == kal_err_no_space && len == 3,
            "too little room is kal_err_no_space, with the length the message needs");
    char buf[16];
    observe(kind::behaviour,
            msg_receive(b, buf, sizeof buf, &len, nullptr, 0, &count) == kal_ok && len == 3 && same(buf, "one", 3),
            "and the message stays, received whole with more room");
    observe(kind::behaviour,
            msg_receive(b, buf, sizeof buf, &len, nullptr, 0, &count) == kal_ok && len == 4 && same(buf, "two!", 4),
            "messages are received in the order sent, one at a time");

    const kal_handle unknown{ 99, 1 };
    observe(kind::behaviour, msg_send(a, "x", 1, &unknown, 1) == kal_err_invalid,
            "an unknown kind of handle is kal_err_invalid");

    link_close(a);
    observe(kind::behaviour, msg_receive(b, buf, sizeof buf, &len, nullptr, 0, &count) == kal_err_closed,
            "the other end closed, with nothing left, is kal_err_closed");
    link_close(b);
}

void handles() {
    kal_channel a{}, b{}, c{}, d{};
    if (kal_link_pair(kMessages, &a, &b) != kal_ok || kal_link_pair(kMessages, &c, &d) != kal_ok) {
        observe(kind::behaviour, false, "two pairs are made");
        return;
    }
    // A channel carried on a channel: the receiver's copy speaks to the same peer.
    const kal_handle sent{ kal::macros::KAL_KIND_LINK_M, c.h };
    observe(kind::behaviour, msg_send(a, "c", 1, &sent, 1) == kal_ok, "a channel is sent with a message");
    link_close(c);   // the sender's own; the receiver's copy stays
    char buf[8];
    kal_handle got[2]{};
    kal_uintptr len = 0, count = 0;
    observe(kind::behaviour,
            msg_receive(b, buf, sizeof buf, &len, got, 0, &count) == kal_err_no_space && count == 1,
            "no room for a handle is kal_err_no_space, with the number of handles the message carries");
    const bool received = msg_receive(b, buf, sizeof buf, &len, got, 2, &count) == kal_ok
                       && len == 1 && count == 1 && got[0].kind == kal::macros::KAL_KIND_LINK_M;
    observe(kind::behaviour, received, "and it is received with its handle, of the kind sent");
    if (received) {
        const kal_channel copy{ got[0].h };
        observe(kind::behaviour, round_trip(copy, d, "via", 3),
                "the received channel speaks to the same peer, after the sender released its own");
        link_close(copy);
    }

    // A stream carried: written through the receiver's copy, read at the far end.
    kal_stream mine{}, theirs{};
    if (kal_process_pipe(&mine, &theirs) == kal_ok) {
        const kal_handle stream{ kal::macros::KAL_KIND_STREAM_M, theirs.h };
        const bool sent_stream = msg_send(a, "s", 1, &stream, 1) == kal_ok;
        kal_close(kal_handle{kal::macros::KAL_KIND_STREAM_OWNED_M, (theirs).h});
        const bool got_stream = sent_stream
            && msg_receive(b, buf, sizeof buf, &len, got, 2, &count) == kal_ok
            && count == 1 && got[0].kind == kal::macros::KAL_KIND_STREAM_M;
        if (got_stream) {
            const kal_stream copy{ got[0].h };
            const bool wrote = kal_stream_write(copy, "ok", 2) == 2;
            kal_close(kal_handle{kal::macros::KAL_KIND_STREAM_OWNED_M, (copy).h});
            char read[4];
            observe(kind::behaviour, wrote && kal_stream_read(mine, read, sizeof read) == 2 && same(read, "ok", 2),
                    "a stream is carried: what is written through the received copy is read at its far end");
        } else {
            observe(kind::behaviour, false, "a stream is carried");
        }
        kal_close(kal_handle{kal::macros::KAL_KIND_STREAM_OWNED_M, (mine).h});
    }

    // A stream that is not an endpoint is not adopted as one; an endpoint's own stream is.
    kal_channel adopted{};
    observe(kind::behaviour, kal_link_adopt(link_stream(b), kMessages, &adopted) == kal_ok,
            "an endpoint placed where a stream goes is taken back as the channel it is");
    if (adopted.h != 0) {
        observe(kind::behaviour, round_trip(a, adopted, "adopt", 5), "and it receives what its peer sends");
    }
    kal_stream pipe_mine{}, pipe_theirs{};
    if (kal_process_pipe(&pipe_mine, &pipe_theirs) == kal_ok) {
        kal_channel not_one{};
        observe(kind::behaviour, kal_link_adopt(pipe_mine, kMessages, &not_one) == kal_err_invalid,
                "a stream that is not one end of a channel is kal_err_invalid");
        kal_close(kal_handle{kal::macros::KAL_KIND_STREAM_OWNED_M, (pipe_mine).h});
        kal_close(kal_handle{kal::macros::KAL_KIND_STREAM_OWNED_M, (pipe_theirs).h});
    }
    link_close(a);
    if (adopted.h != 0 && adopted.h != b.h) link_close(adopted);
    link_close(b);
    link_close(d);
}

// A CHANNEL REACHED BY A NAME, where the working directory's volume claims
// local endpoints: what a connector sends before it is accepted is received
// once it is, with its handles, and the name's rules are entry 27's.
void rendezvous() {
    const kal_dir here = kal::fs::working();
    const char name[] = "okc-channel-rendezvous";
    const kal_uintptr len = sizeof name - 1;
    if ((kal_fs_props(here) & kal::fs::local_endpoint.bits) == 0) {
        unobserved(kind::behaviour, "a channel reached by a name",
                   "the working directory does not claim KAL_FS_PROP_LOCAL_ENDPOINT");
        return;
    }
    kal_fs_remove(here, name, len);
    kal_listener l{};
    const int lr = listen_name(kMessages, here, name, len, &l);
    observe(kind::behaviour, lr == kal_ok, "a channel listener is opened at a name");
    if (lr == kal_ok) {
        kal_listener second{};
        observe(kind::behaviour, listen_name(kMessages, here, name, len, &second) == kal_err_exists,
                "a second listener at the same name is refused with kal_err_exists");
        kal_channel c{}, s{};
        const int cr = connect_name(kMessages, here, name, len, &c);
        observe(kind::behaviour, cr == kal_ok, "a channel is connected at the name");
        if (cr == kal_ok) {
            kal_channel x{}, y{};
            const bool paired = kal_link_pair(kMessages, &x, &y) == kal_ok;
            const kal_handle carried{ kal::macros::KAL_KIND_LINK_M, y.h };
            observe(kind::behaviour, paired && msg_send(c, "hello", 5, &carried, 1) == kal_ok,
                    "the connector sends a message with a handle before it is accepted");
            if (paired) link_close(y);
            const int ar = kal_link_accept(l, &s);
            observe(kind::behaviour, ar == kal_ok, "the listener accepts the connector");
            if (ar == kal_ok) {
                char buf[16];
                kal_handle got[2]{};
                kal_uintptr n = 0, count = 0;
                const bool received = msg_receive(s, buf, sizeof buf, &n, got, 2, &count) == kal_ok
                    && n == 5 && same(buf, "hello", 5) && count == 1 && got[0].kind == kal::macros::KAL_KIND_LINK_M;
                observe(kind::behaviour, received, "and receives what was sent before, with its handle");
                if (received) {
                    const kal_channel copy{ got[0].h };
                    observe(kind::behaviour, paired && round_trip(x, copy, "far", 3),
                            "the handle carried through a connection made at a name speaks to its peer");
                    link_close(copy);
                }
                observe(kind::behaviour, round_trip(s, c, "back", 4), "the accepted end answers the connector");
                link_close(s);
                char rest[4];
                observe(kind::behaviour, msg_receive(c, rest, sizeof rest, &n, nullptr, 0, &count) == kal_err_closed,
                        "the accepted end closed is the connector's kal_err_closed");
            }
            if (paired) link_close(x);
            link_close(c);
        }
        listener_close(l);
    }
    kal_fs_remove(here, name, len);

    // A connection never accepted ends with the listener.
    kal_listener lone{};
    if (listen_name(kMessages, here, name, len, &lone) == kal_ok) {
        kal_channel waiting{};
        const bool made = connect_name(kMessages, here, name, len, &waiting) == kal_ok;
        listener_close(lone);
        char b[4];
        kal_uintptr n = 0, count = 0;
        observe(kind::behaviour,
                made && msg_receive(waiting, b, sizeof b, &n, nullptr, 0, &count) == kal_err_closed,
                "a connection the listener never accepted ends, kal_err_closed, when the listener closes");
        if (made) link_close(waiting);
        kal_fs_remove(here, name, len);
    }

    kal_channel none{};
    observe(kind::behaviour, connect_name(kMessages, here, name, len, &none) == kal_err_not_found,
            "a channel connected at a name nothing listens at is kal_err_not_found");
}

}  // namespace
#endif

void run_messages() {
    heading("openkal.link: messages");
#ifndef MCPP_FEATURE_LINK
    unobserved(kind::behaviour, "openkal.channel", "the interface was not selected");
    return;
#else
    kal_uintptr bytes = 0, handles_max = 0;
    observe(kind::behaviour,
            kal_link_limits(kMessages, &bytes, &handles_max) == kal_ok && bytes >= 4096 && handles_max >= 16,
            "a message carries at least 4096 bytes and 16 handles");
    messages();
    handles();
    rendezvous();
#endif
}

void run() {
    run_streams();
    run_messages();
}

}  // namespace okc::link
