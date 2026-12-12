/* openkal.conn --- a connection to another program: bytes, messages, and the handles beside them.
 * Version 0.27 (clause 7.22); it replaces `openkal.net' and `openkal.channel'.
 *
 * ONE TRANSPORT, ITS SHAPE CHOSEN WHEN IT IS OPENED. Two programs that speak through a connection
 * need it in one of a few shapes, and the operations upon it are the same in each:
 *
 *   0                                  a stream: bytes as they were written, boundaries the
 *                                      protocol's own. The peer may be any program; reached at an
 *                                      address and a port, or at a name in a directory.
 *   KAL_CONN_HANDLES                   a stream with handles beside its bytes, in the convention the
 *                                      environment's own programs share. For a protocol another
 *                                      program defines (a display server's, a system service's).
 *                                      Reached at a name in a directory.
 *   KAL_CONN_MESSAGE                   messages, each received whole, in openkal's own format: both
 *   KAL_CONN_MESSAGE|KAL_CONN_HANDLES  ends are openkal programs. Reached as a pair, at a name in a
 *                                      directory, or by a started program given one end.
 *
 * The format follows from the shape and is not chosen apart: a stream is the environment's own
 * protocol, so it is bytes as written and any program may be at the other end; a message is
 * openkal's, so an implementation may frame it and convey its handles in its own way, as the channel
 * of 0.26.3 did.
 *
 * WHY NOT TWO INTERFACES (clause 3.4). Files and connections are two interfaces because a file is
 * positioned and a connection is not. A stream and a message connection are not two resources in
 * that sense:
 * every operation here applies to both --- sending, receiving, half-closing, releasing --- and what
 * differs is what one send delivers, which is a property of the shape. A datagram is different: it
 * has no connection, so a connect, an accept and a half-close can never apply to it, and
 * `openkal.datagram' remains its own interface.
 *
 * WHAT VARIES IS A PROPERTY (clause 6.2). An implementation that has no convention for handles on a
 * stream, or no address to reach, provides the interface and says so: kal_props(KAL_IFACE_CONN)
 * withholds the position, and opening that shape or that place is kal_err_not_supported. */
#ifndef OPENKAL_CONN_H
#define OPENKAL_CONN_H
#include "types.h"
#include "stream.h"
#include "fs.h"

struct kal_conn     { kal_uintptr h; };
struct kal_listener { kal_uintptr h; };

/* The shape, chosen when a connection is opened. */
#define KAL_CONN_MESSAGE ((kal_uintptr)1u << 0)   /* messages, received whole; else a stream */
#define KAL_CONN_HANDLES ((kal_uintptr)1u << 1)   /* handles travel beside the bytes */

/* Positions in kal_props(KAL_IFACE_CONN). */
#define KAL_CONN_PROP_IPV6           ((kal_uintptr)1u << 0)   /* an address may be IPv6 */
#define KAL_CONN_PROP_HALFCLOSE      ((kal_uintptr)1u << 1)   /* kal_conn_shutdown ends one direction */
#define KAL_CONN_PROP_ADDRESS        ((kal_uintptr)1u << 2)   /* a stream reaches an address and a port */
#define KAL_CONN_PROP_STREAM_HANDLES ((kal_uintptr)1u << 3)   /* the shape KAL_CONN_HANDLES */

/* Which end kal_conn_endpoint reports. */
#define KAL_CONN_PEER  0
#define KAL_CONN_LOCAL 1

/* Directions for kal_conn_shutdown. */
#define KAL_SHUT_READ  1
#define KAL_SHUT_WRITE 2
#define KAL_SHUT_BOTH  3

/* Where a connection reaches: a name in a directory (`dir', `name', `len'), or an endpoint. Exactly one is
 * given; the other is zero. `size' is sizeof (struct kal_place) (clause 4.4, rule 4).
 *
 * A NAME IN A DIRECTORY is reachable by a program that holds the directory and by no other --- the
 * confinement clause 7.13 gives every grant. Its rules are clause 11 entry 27's: one component; the
 * listener creates it and fails with kal_err_exists where it is, a name a listener that has ended left
 * behind included, which a caller removes with kal_fs_remove; closing a listener does not remove it;
 * a connect where nothing listens is kal_err_not_found; a directory that cannot hold such a name (by
 * KAL_FS_PROP_LOCAL_ENDPOINT) is kal_err_not_supported, and a name the environment cannot place
 * kal_err_invalid. */
struct kal_place {
    kal_uintptr                 size;
    struct kal_dir              dir;
    const char*                 name;
    kal_uintptr                 len;
    const struct kal_endpoint*  endpoint;
};

/* What a send carries, and the room a receive offers. For a send, all of it is in. For a receive,
 * `len' and `count' are the room in and what arrived out. `size' is sizeof (struct kal_message). */
struct kal_message {
    kal_uintptr         size;
    void*               bytes;
    kal_uintptr         len;
    struct kal_handle*  handles;
    kal_uintptr         count;
};

#ifdef __cplusplus
extern "C" {
#endif

/* Two connected ends, each owned by the caller. A message shape is a channel between two parts of
 * this program, or, with one end given to a started program, between it and that program: the end is
 * placed where a stream goes (`kal_stream_of' in a `kal_spawn_streams') and the started program takes
 * it back with kal_conn_adopt. A stream shape is a connected pair of streams. */
int kal_conn_pair(kal_uintptr shape, struct kal_conn* a, struct kal_conn* b);

/* A listener at a place, for connections of a shape. */
int kal_conn_listen(kal_uintptr shape, const struct kal_place* at, struct kal_listener* out);

/* The next connection a listener has, waiting for one. A connection connected but never accepted ends ---
 * kal_err_closed at the connector --- when the listener is released or its program ends. */
int kal_conn_accept(struct kal_listener l, struct kal_conn* out);

/* A connection to whatever listens at a place. A connector may send before it is accepted. */
int kal_conn_open(kal_uintptr shape, const struct kal_place* at, struct kal_conn* out);

/* The started side: one of this program's streams taken as the connection it is, of the shape its starter
 * opened. A stream that is not one end of such a connection is kal_err_invalid; the stream is not used
 * again, and the connection is the caller's. */
int kal_conn_adopt(struct kal_stream s, kal_uintptr shape, struct kal_conn* out);

/* Sends.
 *
 * A message shape sends one message whole or not at all: more bytes or handles than kal_conn_limits
 * reports, an unknown kind, or a handle not of its kind is kal_err_invalid and nothing is sent; `*sent'
 * is the length on success.
 *
 * A stream shape writes as kal_stream_write does and reports in `*sent' how many bytes it wrote, which
 * may be fewer than given. Handles (KAL_CONN_HANDLES) travel with the first byte written, all of them
 * or none: a send that wrote nothing conveyed nothing. So `len' is at least one when `count' is not
 * zero. A stream, a directory and a file may be conveyed this way.
 *
 * WHAT A MESSAGE CARRIES: streams, directories, files, and message-shaped connections. A connection is openkal's
 * own and travels only in a message; a stream-shaped connection travels as its stream (kal_stream_of) and is
 * taken back with kal_conn_adopt. A handle of another kind is kal_err_invalid.
 *
 * A handle sent remains the sender's. The peer gone is kal_err_closed. */
int kal_conn_send(struct kal_conn l, const struct kal_message* m, kal_uintptr* sent);

/* Receives, waiting for something to arrive.
 *
 * A message shape receives the next message whole: too little room for its bytes or its handles is
 * kal_err_no_space with `len' and `count' set to what it needs, and the message stays. Its handles
 * arrive with the kinds they were sent as, except a stream: the receiver owns the one it received,
 * so it arrives as KAL_KIND_STREAM_OWNED whichever kind of stream was sent.
 *
 * A stream shape returns what has arrived, at most `len' bytes; zero is the end of input. A handle is
 * received no later than the first byte it was sent with, so a protocol that reads a message and then
 * the handles it names finds them. A handle from another program arrives without a kind --- the
 * environment conveys none --- and is received as a file (KAL_KIND_FILE): a file can be read, written,
 * mapped and made a stream, which is everything a protocol does with a handle. `count' fewer than
 * kal_conn_limits reports is kal_err_invalid and nothing is read: a receive with too little room would
 * lose what arrived.
 *
 * Every handle received is the caller's to release. Ending the read direction (kal_conn_shutdown) ends
 * a receive waiting in it, as it ends a read. */
int kal_conn_recv(struct kal_conn l, struct kal_message* m);

/* Ends one direction while the other continues (KAL_CONN_PROP_HALFCLOSE).
 *
 * THE TWO DIRECTIONS ARE INDEPENDENT. A transfer waiting in one shall not delay a transfer in the other,
 * nor this operation (version 0.13: an implementation that serialised them left every full-duplex
 * protocol waiting for ever). ENDING THE READ DIRECTION ENDS A READ OR RECEIVE WAITING IN IT, which then
 * reports the end of input (version 0.17); it is how a program ends a connection another of its contexts
 * reads from, since the handle is not to be released while an operation uses it. */
int kal_conn_shutdown(struct kal_conn l, int direction);

/* The endpoint of a connection (KAL_KIND_CONN) or a listener (KAL_KIND_LISTENER): its peer's, or the one this
 * end was given --- which is how a listener opened on port zero learns its port (clause 7.11). A connection
 * reached at a name has no address: kal_err_not_supported. */
int kal_conn_endpoint(struct kal_handle h, int which, struct kal_endpoint* out);

/* The most bytes and handles one message carries, or one stream send conveys, in a shape: at least
 * 4096 bytes and 16 handles for a message shape. A shape not provided is kal_err_not_supported. */
int kal_conn_limits(kal_uintptr shape, kal_uintptr* bytes, kal_uintptr* handles);

/* A connection and a listener are released with kal_close (KAL_KIND_CONN, KAL_KIND_LISTENER); the peer then
 * receives what was sent before and after it the end of input (a stream) or kal_err_closed (a
 * message shape). A stream-shaped connection's stream is kal_stream_of (KAL_KIND_CONN). */

#ifdef __cplusplus
}
#endif

#endif /* OPENKAL_CONN_H */
