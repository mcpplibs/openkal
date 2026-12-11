module okc.channel;

import openkal.types;
import openkal.stream;
import openkal.process;
import openkal.channel;
import okc.report;
import okc.spec;

namespace okc::channel {

#ifdef MCPP_FEATURE_CHANNEL
namespace {

bool same(const char* a, const char* b, kal_uintptr n) {
    for (kal_uintptr i = 0; i < n; ++i)
        if (a[i] != b[i]) return false;
    return true;
}

// One message of bytes and no handle, received whole into room enough.
bool round_trip(kal_channel from, kal_channel to, const char* text, kal_uintptr n) {
    if (kal_channel_send(from, text, n, nullptr, 0) != kal_ok) return false;
    char buf[64];
    kal_uintptr len = 0, count = 0;
    return kal_channel_receive(to, buf, sizeof buf, &len, nullptr, 0, &count) == kal_ok
        && len == n && count == 0 && same(buf, text, n);
}

void messages() {
    kal_channel a{}, b{};
    if (kal_channel_pair(&a, &b) != kal_ok) {
        observe(kind::behaviour, false, "a pair of endpoints is made");
        return;
    }
    observe(kind::behaviour, round_trip(a, b, "first", 5) && round_trip(b, a, "back", 4),
            "a message sent on one endpoint is received on the other, either way");

    observe(kind::behaviour,
            kal_channel_send(a, "one", 3, nullptr, 0) == kal_ok && kal_channel_send(a, "two!", 4, nullptr, 0) == kal_ok,
            "two messages are sent");
    char small[2];
    kal_uintptr len = 0, count = 0;
    observe(kind::behaviour,
            kal_channel_receive(b, small, sizeof small, &len, nullptr, 0, &count) == kal_err_no_space && len == 3,
            "too little room is kal_err_no_space, with the length the message needs");
    char buf[16];
    observe(kind::behaviour,
            kal_channel_receive(b, buf, sizeof buf, &len, nullptr, 0, &count) == kal_ok && len == 3 && same(buf, "one", 3),
            "and the message stays, received whole with more room");
    observe(kind::behaviour,
            kal_channel_receive(b, buf, sizeof buf, &len, nullptr, 0, &count) == kal_ok && len == 4 && same(buf, "two!", 4),
            "messages are received in the order sent, one at a time");

    const kal_carried unknown{ 99, 1 };
    observe(kind::behaviour, kal_channel_send(a, "x", 1, &unknown, 1) == kal_err_invalid,
            "an unknown kind of handle is kal_err_invalid");

    kal_channel_close(a);
    observe(kind::behaviour, kal_channel_receive(b, buf, sizeof buf, &len, nullptr, 0, &count) == kal_err_closed,
            "the other end closed, with nothing left, is kal_err_closed");
    kal_channel_close(b);
}

void handles() {
    kal_channel a{}, b{}, c{}, d{};
    if (kal_channel_pair(&a, &b) != kal_ok || kal_channel_pair(&c, &d) != kal_ok) {
        observe(kind::behaviour, false, "two pairs are made");
        return;
    }
    // A channel carried on a channel: the receiver's copy speaks to the same peer.
    const kal_carried sent{ kal::channel::carry_channel, c.h };
    observe(kind::behaviour, kal_channel_send(a, "c", 1, &sent, 1) == kal_ok, "a channel is sent with a message");
    kal_channel_close(c);   // the sender's own; the receiver's copy stays
    char buf[8];
    kal_carried got[2]{};
    kal_uintptr len = 0, count = 0;
    observe(kind::behaviour,
            kal_channel_receive(b, buf, sizeof buf, &len, got, 0, &count) == kal_err_no_space && count == 1,
            "no room for a handle is kal_err_no_space, with the number of handles the message carries");
    const bool received = kal_channel_receive(b, buf, sizeof buf, &len, got, 2, &count) == kal_ok
                       && len == 1 && count == 1 && got[0].kind == kal::channel::carry_channel;
    observe(kind::behaviour, received, "and it is received with its handle, of the kind sent");
    if (received) {
        const kal_channel copy{ got[0].h };
        observe(kind::behaviour, round_trip(copy, d, "via", 3),
                "the received channel speaks to the same peer, after the sender released its own");
        kal_channel_close(copy);
    }

    // A stream carried: written through the receiver's copy, read at the far end.
    kal_stream mine{}, theirs{};
    if (kal_process_channel(&mine, &theirs) == kal_ok) {
        const kal_carried stream{ kal::channel::carry_stream, theirs.h };
        const bool sent_stream = kal_channel_send(a, "s", 1, &stream, 1) == kal_ok;
        kal_process_channel_close(theirs);
        const bool got_stream = sent_stream
            && kal_channel_receive(b, buf, sizeof buf, &len, got, 2, &count) == kal_ok
            && count == 1 && got[0].kind == kal::channel::carry_stream;
        if (got_stream) {
            const kal_stream copy{ got[0].h };
            const bool wrote = kal_stream_write(copy, "ok", 2) == 2;
            kal_process_channel_close(copy);
            char read[4];
            observe(kind::behaviour, wrote && kal_stream_read(mine, read, sizeof read) == 2 && same(read, "ok", 2),
                    "a stream is carried: what is written through the received copy is read at its far end");
        } else {
            observe(kind::behaviour, false, "a stream is carried");
        }
        kal_process_channel_close(mine);
    }

    // A stream that is not an endpoint is not adopted as one; an endpoint's own stream is.
    kal_channel adopted{};
    observe(kind::behaviour, kal_channel_adopt(kal_channel_stream(b), &adopted) == kal_ok,
            "an endpoint placed where a stream goes is taken back as the channel it is");
    if (adopted.h != 0) {
        observe(kind::behaviour, round_trip(a, adopted, "adopt", 5), "and it receives what its peer sends");
    }
    kal_stream pipe_mine{}, pipe_theirs{};
    if (kal_process_channel(&pipe_mine, &pipe_theirs) == kal_ok) {
        kal_channel not_one{};
        observe(kind::behaviour, kal_channel_adopt(pipe_mine, &not_one) == kal_err_invalid,
                "a stream that is not one end of a channel is kal_err_invalid");
        kal_process_channel_close(pipe_mine);
        kal_process_channel_close(pipe_theirs);
    }
    kal_channel_close(a);
    if (adopted.h != 0 && adopted.h != b.h) kal_channel_close(adopted);
    kal_channel_close(b);
    kal_channel_close(d);
}

}  // namespace
#endif

void run() {
    heading("openkal.channel");
#ifndef MCPP_FEATURE_CHANNEL
    unobserved(kind::behaviour, "openkal.channel", "the interface was not selected");
    return;
#else
    kal_uintptr bytes = 0, handles_max = 0;
    observe(kind::behaviour,
            kal_channel_limits(&bytes, &handles_max) == kal_ok && bytes >= 4096 && handles_max >= 16,
            "a message carries at least 4096 bytes and 16 handles");
    messages();
    handles();
#endif
}

}  // namespace okc::channel
