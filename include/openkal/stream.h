/* openkal.stream --- byte streams; the stream of any resource, and the release of any handle. Core. */
#ifndef OPENKAL_STREAM_H
#define OPENKAL_STREAM_H
#include "types.h"

/* An opaque handle occupying one machine word. The width is fixed and the
 * interpretation is not, which is what allows an implementation to be placed
 * above a C library, beneath one, or without one. */
struct kal_stream { kal_uintptr h; };

#ifdef __cplusplus
extern "C" {
#endif

/* The program's standard streams. These handles are borrowed. */
struct kal_stream kal_stdin (void);
struct kal_stream kal_stdout(void);
struct kal_stream kal_stderr(void);

/* Transfers the whole buffer and reports how many bytes it moved, or the
 * negated error value when it moved none. Clause 7.4: a partial transfer is not
 * a successful outcome and the loop that avoids one belongs here rather than in
 * every caller, so the ordinary result is `len'. */
kal_intptr kal_stream_write(struct kal_stream s, const void* buf, kal_uintptr len);

/* Transfers at most len bytes and reports how many it moved, or the negated
 * error value when it moved none. Zero denotes end of input. */
kal_intptr kal_stream_read(struct kal_stream s, void* buf, kal_uintptr len);

/* Commits any buffering the implementation performs. */
int kal_stream_flush(struct kal_stream s);

/* Properties of one stream.
 *
 * An enquiry rather than a word, because the property varies between the
 * resources of the interface and not between implementations: the same
 * implementation answers differently for a terminal and for a file. It is not
 * an operation upon the stream and therefore is not the defect clause 6.4
 * describes; nothing is transferred and no resource can fail to answer.
 *
 * A C library requires the answer before it has transferred anything: it must
 * choose a buffering discipline, and one that defers a prompt until a buffer
 * fills leaves an interactive program appearing not to respond. A library that
 * had to assume would be silently wrong for one of the two cases. */
kal_uintptr kal_stream_props(struct kal_stream s);

/* The stream a resource is read and written through: a file (KAL_KIND_FILE), a stream-shaped connection
 * (KAL_KIND_CONN), a stream itself or an end of a pipe. Borrowed from the resource and valid while it
 * is open. A kind that has no stream gives a stream on which every operation is kal_err_invalid.
 * Version 0.27: replaces kal_fs_stream, kal_net_stream and kal_channel_stream. */
struct kal_stream kal_stream_of(struct kal_handle h);

/* Releases an owned handle of any kind. The meaning is the same for every kind: the caller's
 * reference ends, and the resource is not ended by it --- a program keeps running, a unit keeps its
 * members, a connection's peer sees the end of input. An implementation shall not treat a released handle as
 * valid. A stream (KAL_KIND_STREAM) is borrowed and is not released; it and a kind this version does
 * not assign are ignored. Version 0.27: replaces the release of every interface. */
void kal_close(struct kal_handle h);

/* Positions in the result of kal_stream_props. */
#define KAL_STREAM_PROP_INTERACTIVE ((kal_uintptr)1u << 0)

#ifdef __cplusplus
}
#endif
#endif /* OPENKAL_STREAM_H */
