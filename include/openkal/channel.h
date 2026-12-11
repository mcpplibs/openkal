/* openkal.channel --- a pair of endpoints that carries messages, each of bytes
 * and of the handles sent with them. Version 0.26.3 (clause 7.22, clause 11
 * entry 70); it settles entry 9.
 *
 * WHAT IT IS FOR. A program speaks to a service through a protocol, and a
 * protocol has to pass handles as well as bytes: the buffer a GPU renders into,
 * the terminal a session hands to whoever joins it, the directory a request is
 * about. `kal_process_channel' conveys one stream, once, across a start; nothing
 * else conveyed a handle between programs that are already running (entry 9).
 * This interface is that mechanism and nothing more of it: what the messages
 * mean is the protocol's, stated by whichever specification defines it.
 *
 * A MESSAGE IS WHOLE. It is received entire --- its bytes and every handle sent
 * with it --- or not at all: a buffer too small for it is kal_err_no_space, and
 * the message stays in the channel to be received with more room. Messages are
 * received in the order they were sent.
 *
 * A HANDLE SENT IS STILL THE SENDER'S. The receiver gets a handle of its own to
 * the same resource, and each side releases its own. Four kinds may be carried:
 * a stream, a directory, a file and a channel --- each something a program may
 * already be granted (clause 7.13). A program and a unit are not: ending a
 * program is its starter's to do (`kal_process_open_id'), and a handle that
 * conveyed it would convey that right.
 *
 * REACHING A STARTED PROGRAM NEEDS NO NEW START. `struct kal_spawn' is frozen
 * (entry 14). One end of a channel is placed where a stream goes
 * (`kal_channel_stream' in a `kal_spawn_streams'), and the started program
 * takes that stream as a channel (`kal_channel_adopt'). Every further grant ---
 * the named grant entry 18 asks for --- is a message on it.
 *
 * Optional (clause 6.1): an implementation that does not provide it has none of
 * these names, which clause 8 lets a patch release add. */
#ifndef OPENKAL_CHANNEL_H
#define OPENKAL_CHANNEL_H
#include "types.h"
#include "stream.h"
#include "fs.h"

#ifdef __cplusplus
extern "C" {
#endif

struct kal_channel { kal_uintptr h; };

/* What a message carries beside its bytes: a handle, and which kind it is. */
#define KAL_CARRY_STREAM  1u   /* struct kal_stream  */
#define KAL_CARRY_DIR     2u   /* struct kal_dir     */
#define KAL_CARRY_FILE    3u   /* struct kal_file    */
#define KAL_CARRY_CHANNEL 4u   /* struct kal_channel */
struct kal_carried { kal_uintptr kind; kal_uintptr h; };

/* Two endpoints of one channel, each owned by the caller and released by
 * kal_channel_close. A message sent on one is received on the other. */
int kal_channel_pair(struct kal_channel* a, struct kal_channel* b);

/* Sends one message: `len' bytes and `count' handles. A message larger than
 * kal_channel_limits reports is kal_err_invalid, and so is an unknown kind or a
 * handle that is not of its kind; nothing is sent then. The other end closed is
 * kal_err_closed. The handles remain the caller's. */
int kal_channel_send(struct kal_channel, const void* bytes, kal_uintptr len,
                     const struct kal_carried* handles, kal_uintptr count);

/* Receives the next message, waiting for one: its bytes into `bytes' (at most
 * `room', the length in `*len') and its handles into `handles' (at most `slots',
 * the number in `*count'), each the caller's to release. Too little room for
 * either is kal_err_no_space with `*len' and `*count' set to what the message
 * needs, and the message is not consumed. The other end closed with nothing
 * left to receive is kal_err_closed. */
int kal_channel_receive(struct kal_channel, void* bytes, kal_uintptr room, kal_uintptr* len,
                        struct kal_carried* handles, kal_uintptr slots, kal_uintptr* count);

/* Releases this endpoint. The other end then receives what was sent before and
 * after it kal_err_closed. */
void kal_channel_close(struct kal_channel);

/* The largest message this implementation carries: its bytes and its handles.
 * At least 4096 bytes and 16 handles. */
int kal_channel_limits(kal_uintptr* bytes, kal_uintptr* handles);

/* This endpoint as a stream, to be placed in a `kal_spawn_streams' so that the
 * started program receives it. The stream belongs to the channel: it is not
 * released apart from it. */
struct kal_stream kal_channel_stream(struct kal_channel);

/* The started side: one of this program's streams taken as the channel it is.
 * A stream that is not one end of a channel is kal_err_invalid. The channel is
 * the caller's to release; the stream is not used again. */
int kal_channel_adopt(struct kal_stream, struct kal_channel* out);

#ifdef __cplusplus
}
#endif

#endif /* OPENKAL_CHANNEL_H */
