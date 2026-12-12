/* openkal.fs --- directories and open files.
 *
 * Every operation is relative to a directory the program holds. There is no
 * global namespace of paths: a global namespace is unavailable in a
 * capability-based kernel and an implementation upon one would have to
 * construct it, which clause 7.1 excludes. Resolving an absolute path is
 * therefore work a C library performs against a directory the environment
 * supplied, once, rather than work each program performs.
 *
 * WHAT A NAME REFERS TO, AND WHAT A NAME FINALLY REFERS TO, ARE TWO
 * QUESTIONS. A filesystem may hold a node whose content is another name.
 * `kal_fs_info' answers the second by default and the first when asked; the
 * operations that OPEN answer the second always. Clause 11 item 7 stated this
 * and no header did, and two call sites of one implementation consequently
 * chose opposite directions --- so it is stated here, beside each operation it
 * governs, rather than only in the specification.
 */
#ifndef OPENKAL_FS_H
#define OPENKAL_FS_H
#include "types.h"
#include "stream.h"

/* A directory, or an open file. Both are owned: the program obtained them and
 * releases them. */
struct kal_dir  { kal_uintptr h; };
struct kal_file { kal_uintptr h; };

/* What a name refers to. */
enum kal_node_kind {
    kal_node_absent    = 0,
    kal_node_file      = 1,
    kal_node_directory = 2,
    kal_node_link      = 3,
    kal_node_other     = 4
};

/* What is known about a node.
 *
 * THREE MECHANISMS, BECAUSE THERE ARE THREE QUESTIONS, AND CONFLATING THEM
 * WAS THE DEFECT THIS REPLACES.
 *
 *   `self_size'  the caller sets it to `sizeof(struct kal_node_info)' as the
 *                caller knows it, and an implementation writes no more than
 *                that many bytes. This answers HOW MUCH OF THIS STRUCTURE
 *                EXISTS ON YOUR SIDE, so a consumer built against a later
 *                revision may ask an earlier implementation without reading its
 *                own uninitialised memory.
 *
 *   `present'    the implementation sets one position per field it filled. This
 *                answers WHICH OF IT IS TRUE FOR THIS RESOURCE. Whether a node
 *                has an identity, or a modification time, is a property of the
 *                format the node is on and not of the implementation, which
 *                clause 6.2 says can be neither an interface nor a word.
 *
 *   `wanted'     the caller passes it to the operation. This answers WHICH OF
 *                IT I NEED, so an implementation need not compute an identity
 *                for a caller that asked for a size.
 *
 * AN IMPLEMENTATION THAT ALWAYS HAS EVERYTHING IGNORES `wanted' AND WRITES A
 * CONSTANT INTO `present'. That is one line, and if it is not one line the shape
 * is wrong. */
struct kal_node_info {
    kal_u32 self_size;    /* set by the caller before the call                */
    kal_u32 present;      /* set by the implementation: which fields hold     */
    kal_u64 size;         /* a length is not a property of a machine word     */
    kal_u64 modified_ns;  /* wall time, as openkal.time defines it            */
    kal_u64 identity[2];  /* see KAL_INFO_IDENTITY                            */
    int     kind;
    int     writable;
    int     executable;   /* version 0.13; see KAL_INFO_EXECUTABLE           */
    int     reserved;     /* zero; keeps the size a multiple of eight on
                           * every target, including one that aligns a
                           * sixty-four bit field to four bytes             */
};

/* EVERY FIELD IS A FIXED WIDTH, AND `self_size' AND `present' ARE `kal_u32'
 * FOR THE REASON `kal_endpoint.addr_len' IS. Clause 5.3 freezes this layout, so
 * a machine word here would freeze a difference between a thirty-two and a
 * sixty-four bit target that nothing in the structure needs: the size of a
 * structure is not a pointer, and thirty-two positions is more than this
 * enquiry will assign. The layout is consequently fifty-six bytes on both
 * widths (forty-eight before version 0.13 appended `executable'), and a
 * consumer and an implementation built for different widths of the same target
 * agree on where each field is. A word of positions that is
 * only ever RETURNED --- every `kal_<interface>_props' --- keeps the machine
 * word, because a register has no layout to freeze. */

/* Positions in `wanted' and in `present'. A position, once assigned, retains
 * its meaning; a position that has not been assigned reads as zero. */
#define KAL_INFO_KIND     ((kal_u32)1u << 0)
#define KAL_INFO_SIZE     ((kal_u32)1u << 1)
#define KAL_INFO_MODIFIED ((kal_u32)1u << 2)
#define KAL_INFO_WRITABLE ((kal_u32)1u << 3)

/* Whether the node is recorded as one that may be started as a program.
 * Version 0.13.
 *
 * THIS IS A PROPERTY OF THE NODE AND NOT A PERMISSION. A permission presupposes
 * a principal, and clause 11 item 6 declines to define one. What is recorded
 * here presupposes none: a volume that stores the property stores it once for
 * the node, and an environment on which it is stored as three bits (one per
 * class of caller) reports it as set when any of the three is set.
 *
 * The field is filled only for a node of kind `kal_node_file', and only upon a
 * volume for which the implementation claims KAL_FS_PROP_EXECUTABLE. Elsewhere
 * the position is left clear in `present'. An implementation shall not report
 * the property as set where the volume does not record it: an environment that
 * decides what may be started from a name or from the content rather than from
 * a recorded property has no answer to give here, and a constant answer would
 * be a simulation (clause 3.1).
 *
 * The field follows `writable', which clause 4.2 permits because this is the
 * one structure that grows. A caller whose `self_size' does not reach it is not
 * written to beyond that size, and does not receive the position in `present'. */
#define KAL_INFO_EXECUTABLE ((kal_u32)1u << 5)

/* The identity of the node, as two words.
 *
 * OPAQUE, AND COMPARABLE, AND NOTHING ELSE. Two nodes are the same node when
 * both words are equal. The words are not interpretable, not ordered, and are
 * not required to survive a restart. An implementation whose environment has an
 * inode, a file index or an object identifier uses it; one that cannot
 * distinguish nodes leaves this position clear in `present', and a caller is
 * then TOLD that it does not know rather than being told that two different
 * nodes are the same.
 *
 * It presupposes no principal and no format feature: no resource can fail to
 * answer whether it is the same resource as another, which is why this is
 * admissible where a permission is not (clause 6.4, clause 11 item 6). */
#define KAL_INFO_IDENTITY ((kal_u32)1u << 4)

#define KAL_INFO_ALL (KAL_INFO_KIND | KAL_INFO_SIZE | KAL_INFO_MODIFIED \
                    | KAL_INFO_WRITABLE | KAL_INFO_IDENTITY \
                    | KAL_INFO_EXECUTABLE)

/* Positions in the flags word of kal_fs_info. */
#define KAL_FS_NO_RESOLVE ((kal_uintptr)1u << 0)  /* the name itself, not what
                                                   * it finally refers to     */

/* Positions in the result of kal_fs_props.
 *
 * AN ENQUIRY TAKING A DIRECTORY, NOT A WORD PER IMPLEMENTATION. Every
 * position below is a property of the FORMAT a resource is on and not of the
 * environment: one machine mounts a case-sensitive volume beside a
 * case-insensitive one, a volume with links beside one without, and a rename
 * that is atomic within a volume and not across two. A single word per
 * implementation could state none of them honestly --- measured: one
 * implementation claimed case sensitivity unconditionally while offering a
 * preopen on a volume that has none, and no implementation ever claimed links
 * while all three met them. Clause 6.2 names this case and names the remedy. */
#define KAL_FS_PROP_CASE_SENSITIVE ((kal_uintptr)1u << 0)
#define KAL_FS_PROP_LINKS          ((kal_uintptr)1u << 1)
#define KAL_FS_PROP_MODIFIED_TIME  ((kal_uintptr)1u << 2)
#define KAL_FS_PROP_ATOMIC_RENAME  ((kal_uintptr)1u << 3)
#define KAL_FS_PROP_MAKE_LINKS     ((kal_uintptr)1u << 4)  /* kal_fs_link_create
                                                            * is answered here */
#define KAL_FS_PROP_LOCKS          ((kal_uintptr)1u << 5)  /* kal_fs_lock and
                                                            * kal_fs_unlock are
                                                            * answered here. 0.10 */
#define KAL_FS_PROP_CAPACITY       ((kal_uintptr)1u << 6)  /* kal_fs_capacity is
                                                            * answered here. 0.10 */
#define KAL_FS_PROP_EXECUTABLE     ((kal_uintptr)1u << 7)  /* the volume records
                                                            * whether a node may
                                                            * be started, and
                                                            * kal_fs_set_executable_at
                                                            * is answered here. 0.13 */
#define KAL_FS_PROP_RENAME_NO_REPLACE ((kal_uintptr)1u << 8)  /* KAL_RENAME_NO_REPLACE
                                                            * is answered here. 0.17 */
#define KAL_FS_PROP_LOCAL_ENDPOINT ((kal_uintptr)1u << 9)  /* a name here may be a
                                                            * rendezvous of
                                                            * openkal.conn. 0.17 */
#define KAL_FS_PROP_REMOVE_OPEN    ((kal_uintptr)1u << 10) /* a name is removed at
                                                            * once although a file
                                                            * of that name is open.
                                                            * 0.17 */
#define KAL_FS_PROP_RESOLVED_NAME  ((kal_uintptr)1u << 11) /* kal_fs_resolved_name
                                                            * is answered here.
                                                            * 0.23 */
#define KAL_FS_PROP_ATTENUATE      ((kal_uintptr)1u << 12) /* kal_fs_dir_attenuate
                                                            * is answered here.
                                                            * 0.23 */
#define KAL_FS_PROP_READ_ONLY      ((kal_uintptr)1u << 13) /* THIS HANDLE was
                                                            * attenuated read-only
                                                            * (KAL_DIR_READ_ONLY).
                                                            * 0.23 */
#define KAL_FS_PROP_UNCHANGING     ((kal_uintptr)1u << 14) /* THIS HANDLE carries
                                                            * KAL_DIR_UNCHANGING.
                                                            * 0.23 */
#define KAL_FS_PROP_LIST_INFO      ((kal_uintptr)1u << 15) /* a listing gives an
                                                            * entry's size, time and
                                                            * identity without a
                                                            * further enquiry. 0.23 */
#define KAL_FS_PROP_HARD_LINKS     ((kal_uintptr)1u << 16) /* kal_fs_hard_link is
                                                            * answered here. 0.25 */

/* Positions in the flags word of kal_fs_open. */
#define KAL_OPEN_READ      ((kal_uintptr)1u << 0)
#define KAL_OPEN_WRITE     ((kal_uintptr)1u << 1)
#define KAL_OPEN_CREATE    ((kal_uintptr)1u << 2)
#define KAL_OPEN_EXCLUSIVE ((kal_uintptr)1u << 3)  /* fail if the name exists */
#define KAL_OPEN_TRUNCATE  ((kal_uintptr)1u << 4)
#define KAL_OPEN_APPEND    ((kal_uintptr)1u << 5)
/* A file with no name (version 0.27, clause 7.23): `base' and `name' are not consulted and `len' is
 * zero; the file is created empty, no other program reaches it until a handle to it is carried, and it
 * ends with its last handle and its last region. Memory one program hands another: kal_fs_truncate
 * gives it a length, once, and kal_map_file maps it shared. Where the environment's object for such
 * memory is reached by mapping only, reading and writing it fail, and a second length may fail. */
#define KAL_OPEN_ANONYMOUS ((kal_uintptr)1u << 6)

/* Positions in the whence argument of kal_fs_seek. */
#define KAL_SEEK_SET 0
#define KAL_SEEK_CURRENT 1
#define KAL_SEEK_END 2

#ifdef __cplusplus
extern "C" {
#endif

/* The directories the environment supplied at inception, and the only ones a
 * program can reach. A set rather than a single directory: a program that
 * starts another must reach the program it starts, and the two are commonly
 * not beneath one root.
 *
 * Each has a name, which is how the environment identifies it and how a C
 * library above openkal decides which one an absolute path belongs to. The
 * names are the environment's; this specification requires only that they be
 * distinct.
 *
 * A DIRECTORY MAY BE APPENDED WHILE THE PROGRAM RUNS, AND A POSITION ONCE
 * GIVEN KEEPS ITS DIRECTORY AND ITS NAME. Version 0.17. An environment that
 * gains a directory it would have supplied at inception --- a volume mounted
 * since --- appends it, so a program that asks again finds it, and a program
 * that holds a position is not moved. Before 0.17 the set was fixed at
 * inception, and a name on a volume mounted after the program started could
 * not be reached at all.
 *
 * THE NAME IS COPIED, AND `name_len' REPORTS THE LENGTH IT HAS. An operation
 * that produces a RESOURCE returns `int' and writes the resource; the length of
 * a name it also produces goes in an out-parameter, because the return is
 * already spoken for. Where an operation's whole result is a length, the length
 * is the return (`kal_env_arg', and the transfers). */
kal_uintptr kal_fs_preopen_count(void);
int         kal_fs_preopen(kal_uintptr index, struct kal_dir* out,
                           char* name_out, kal_uintptr name_cap,
                           kal_uintptr* name_len);

/* Properties of the volume a directory is on. See the positions above. */
kal_uintptr kal_fs_props(struct kal_dir);

/* Opening. A name is a single component or a sequence separated by a forward
 * slash; it shall not begin with a separator and shall not contain a component
 * that ascends. A name shall be at most `kal_fs_max_name()' bytes.
 *
 * One name is reserved: "." denotes the directory itself. Without it a program
 * holding a directory has no way to ask an operation about that directory ---
 * what it is, when it changed, whether it can be written --- and the operations
 * that answer those questions all take a name. It is one reserved word rather
 * than five more operations, every environment can express it, and it does not
 * introduce a way to ascend. Clause 7.12.
 *
 * OPENING RESOLVES. Where a component of the name, or the name itself, is a
 * node whose content is another name, these operations act upon what it finally
 * refers to. A caller that wants the node itself asks `kal_fs_info' with
 * KAL_FS_NO_RESOLVE and `kal_fs_link_read'; there is no form of opening that
 * declines to resolve, because a program that opens a link in order to read its
 * bytes is asking the question `kal_fs_link_read' answers. */
int kal_fs_open_dir(struct kal_dir base, const char* name, kal_uintptr len,
                    struct kal_dir* out);

/* Opening a file, stating the whole of the intent in one word.
 *
 * Truncation performed after opening leaves the tail of a shorter rewrite
 * behind if the program stops in between; exclusion tested before opening is
 * not exclusion; and appending performed by seeking is not appending when a
 * second writer exists. Clause 3.1 classifies each of those as a simulation, so
 * the specification states the intent instead.
 *
 * AND THE WORD DOES NOT CARRY A PERMISSION, WHICH IS STATED HERE BECAUSE
 * HERE IS WHERE IT IS LOOKED FOR. A caller creating a file and meaning "only I
 * may read this" finds no flag for it, and clause 11 entry 6 gives the reason: a
 * permission presupposes an identity, and the environments this specification
 * targets do not agree that one exists. That entry also gives the three answers
 * a program has instead, sorted by whom it is defending against --- another part
 * of the same program, which the capability already excludes, since a handle not
 * given cannot be reached; another user of the machine, which is the party that
 * STARTED the program, through the preopens it supplies and withholds; a
 * location the program does not trust, which is encryption.
 *
 * Read as a gap this reads as one. It is a position, and the position is
 * WASI's: `fs_rights_base' there attaches to a handle and not to a file, and the
 * analogue here is the word above. */
int kal_fs_open(struct kal_dir base, const char* name, kal_uintptr len,
                kal_uintptr flags, struct kal_file* out);

/* The greatest length, in bytes, of a name this implementation accepts.
 *
 * A BOUND A CALLER CANNOT LEARN PRODUCES A FAILURE THE CALLER CANNOT
 * ATTRIBUTE. Measured: an implementation held names in a fixed buffer and
 * refused a longer one as `kal_err_invalid', which is the same answer it gives
 * for a name that ascends --- so a program meeting the bound was told that its
 * name was malformed. An implementation that imposes no bound reports the
 * greatest value of the type. */
kal_uintptr kal_fs_max_name(void);

/* A directory and a file are released with kal_close (KAL_KIND_DIR, KAL_KIND_FILE). An implementation
 * shall not treat a released handle as valid. Version 0.27. */

/* A file is read and written through openkal.stream: kal_stream_of (KAL_KIND_FILE) gives its stream,
 * which remains valid while the file is open and is not separately released; the file owns it.
 * Version 0.27. */

/* Positioning. It appears here and not in openkal.stream because on a hosted
 * system whether a stream can be repositioned is a property of the individual
 * stream, and an interface offering it on every stream would contain an
 * operation some of its resources can never satisfy. */
int kal_fs_seek(struct kal_file, kal_i64 offset, int whence,
                kal_u64* result);

/* Sets the length of an open file, extending it with zero bytes or discarding
 * what lies beyond. */
int kal_fs_truncate(struct kal_file, kal_u64 size);

/* TRANSFERS AT AN OFFSET. Version 0.20, clause 11 entry 42.
 *
 * `kal_fs_read_at' reads at most `len' bytes of the file beginning at `offset'
 * and `kal_fs_write_at' writes the whole buffer there; the results are those of
 * `kal_stream_read' and `kal_stream_write' through `kal_stream_of' --- a count,
 * zero for the end of the file when reading, or the negated error value.
 *
 * NEITHER USES OR CHANGES THE FILE'S POSITION. The position a transfer through
 * the file's stream and `kal_fs_seek' observe is the same after the call as
 * before it, and transfers at offsets on one file from several contexts at once
 * do not disturb one another or a sequential transfer under way. That is the
 * whole reason the operations exist: composed from a seek, a transfer and a
 * seek back, they are three calls where one suffices, and they are wrong
 * whenever a second context moves the position between the first and the last.
 *
 * A write at an offset to a file opened with KAL_OPEN_APPEND is placed at the
 * offset or at the end of the file, whichever the environment places it; a
 * program that needs one of them opens the file without appending. A transfer
 * the file was not opened for is refused as it is through the file's stream. */
kal_intptr kal_fs_read_at(struct kal_file, void* buf, kal_uintptr len, kal_u64 offset);
kal_intptr kal_fs_write_at(struct kal_file, const void* buf, kal_uintptr len, kal_u64 offset);

/* Enquiry, creation and removal, all relative to a directory. Enquiry about a
 * name that does not exist succeeds and reports kal_node_absent rather than
 * failing: a caller that asks what a name refers to has been answered when told
 * that it refers to nothing. Clause 7.7.
 *
 * RESOLVES BY DEFAULT. Without KAL_FS_NO_RESOLVE this answers about what the
 * name finally refers to, so it agrees with what `kal_fs_open' would act upon;
 * with it, about the node the name is. A name that finally refers to nothing is
 * `kal_node_absent' in the first form and `kal_node_link' in the second, and
 * both are answers rather than failures.
 *
 * `out->self_size' shall be set by the caller before the call. `wanted' names
 * the fields the caller needs; the implementation reports in `out->present'
 * which of them it filled. */
int kal_fs_info(struct kal_dir base, const char* name, kal_uintptr len,
                kal_uintptr flags, kal_u32 wanted,
                struct kal_node_info* out);
/* Creating a directory, which takes no permission for the reason `kal_fs_open'
 * above states in full and clause 11 entry 6 gives: a directory meant to be
 * private is one whose PREOPEN was not handed to anybody else, and that is the
 * decision of the party that starts a program rather than of the program. */
int kal_fs_mkdir (struct kal_dir base, const char* name, kal_uintptr len);
/* Removing a name: a file, an empty directory, or a link, which is removed
 * itself and not what it leads to.
 *
 * AT ONCE, WHERE THE VOLUME CLAIMS KAL_FS_PROP_REMOVE_OPEN, although a file of
 * that name is open: the name is absent when the call returns, the open file
 * stays usable until it is closed, and the directory that held it may be
 * removed. Clause 7.14. On a volume that does not claim the position a held
 * file's name may remain until its last handle is closed. */
int kal_fs_remove(struct kal_dir base, const char* name, kal_uintptr len);
int kal_fs_rename(struct kal_dir from, const char* a, kal_uintptr alen,
                  struct kal_dir to,   const char* b, kal_uintptr blen);

/* Positions in the flags of kal_fs_rename_flags. */
#define KAL_RENAME_NO_REPLACE ((kal_uintptr)1u << 0)

/* kal_fs_rename with a flags word. Version 0.17.
 *
 * KAL_RENAME_NO_REPLACE: the rename fails with kal_err_exists, and changes
 * nothing, when `b' already names a node; the test and the rename are one act.
 * It cannot be composed above the interface: asking whether `b' exists and then
 * renaming leaves a moment in which another program creates `b' and loses it,
 * and opening `b' exclusively and then renaming over it replaces what was just
 * created. A program that publishes a file under a name only if nobody else has
 * --- an installer, a cache that several programs fill --- needs exactly this.
 *
 * Whether a volume can do it is a property of its format, so kal_fs_props
 * answers it with KAL_FS_PROP_RENAME_NO_REPLACE on the directory `to'; a
 * request upon a volume that does not claim it is kal_err_not_supported and
 * renames nothing. Every environment this specification targets has the
 * operation natively where the volume does (`renameat2(RENAME_NOREPLACE)',
 * `renamex_np(RENAME_EXCL)', a rename that does not replace). A flag this
 * version has not assigned is kal_err_invalid. A flags word of zero is
 * kal_fs_rename. Clause 11 entry 25. */
int kal_fs_rename_flags(struct kal_dir from, const char* a, kal_uintptr alen,
                        struct kal_dir to,   const char* b, kal_uintptr blen,
                        kal_uintptr flags);

/* Enquiry about an open file. It is not expressible through kal_fs_info: the
 * name a file was opened by may since have been removed or reused, and a C
 * library answering fstat from the name would answer about a different file.
 * There is no resolution to choose --- the file is already what it is. */
int kal_fs_file_info(struct kal_file, kal_u32 wanted,
                     struct kal_node_info* out);

/* Sets the time kal_fs_file_info reports for an open file.
 *
 * The inverse of an enquiry that already exists, and the interface is
 * incomplete without it: a program that copies a file and preserves its dates,
 * or that extracts an archive, or that marks a file as current, has no way to
 * say so.
 *
 * The file rather than the name, for the reason stated at kal_fs_file_info: the
 * name may since refer to something else, and setting the time of the wrong
 * file is worse than not setting it.
 *
 * The file shall have been opened with KAL_OPEN_WRITE. One environment decides
 * at the point of opening what may afterwards be done with the file, and cannot
 * be asked later; requiring the intent to be stated when the file is opened is
 * the same rule clause 7.8 states for the other three conditions.
 *
 * An implementation whose volume does not record a modification time does not
 * claim KAL_FS_PROP_MODIFIED_TIME for it and reports kal_err_not_supported
 * here. An implementation that claims the position shall be able to perform
 * this. */
int kal_fs_set_modified(struct kal_file, kal_u64 modified_ns);

/* Sets the time a NAME's node reports. Version 0.10.
 *
 * A SECOND DECLARATION BECAUSE THE FIRST CANNOT REACH A DIRECTORY, AND THE
 * GAP WAS FOUND BY A CONSUMER RATHER THAN HERE.
 *
 * The operation above is stated on an open FILE, for a reason that remains
 * good. But a directory is opened by `kal_fs_open_dir', which yields a
 * `kal_dir', and there is no form of the operation above that takes one --- so
 * this interface had no route at all to a directory's time, while `kal_fs_info'
 * reports one perfectly well.
 *
 * MEASURED THREE LAYERS UP. A consumer takes a lock by making a directory and
 * refreshes the lock by stamping it. Reading the stamp worked; writing it could
 * not be expressed, and openkal-musl reached it by opening the directory for
 * READING and setting the time on that --- which Linux and macOS perform and
 * which this interface does not sanction. That divergence exists because this
 * declaration did not.
 *
 * The name is resolved, as opening resolves. Where the name refers to a FILE the
 * effect is that of the operation above; the file-taking form remains for a
 * caller that holds one and does not want the name resolved again.
 *
 * An implementation that does not claim KAL_FS_PROP_MODIFIED_TIME for the volume
 * reports kal_err_not_supported. */
int kal_fs_set_modified_at(struct kal_dir base, const char* name, kal_uintptr len,
                           kal_u64 modified_ns);

/* Records whether a NAME's node may be started as a program. Version 0.13.
 *
 * THE INVERSE OF AN ENQUIRY, ADMITTED BY CLAUSE 7.11. `kal_fs_info' reports
 * KAL_INFO_EXECUTABLE, and a property the environment records rather than
 * derives is incomplete without a way to set it. The measurement that admitted
 * it: a program that unpacks another program, or assembles a tree containing
 * one, had no way to leave the result startable, and a C library above answered
 * `chmod' by refusing. An archive extracted above this interface lost the
 * property without an error.
 *
 * It is not a permission operation, for the reason given at KAL_INFO_EXECUTABLE.
 * A non-zero `executable' makes the node startable by every class of caller that
 * may read it; zero makes it startable by none. An environment that stores the
 * property per class performs exactly that, and nothing else about the node
 * changes. A caller that requires a distinction between classes of caller is
 * asking for a permission, which this interface does not express.
 *
 * The name is resolved, as opening resolves. A name that refers to a directory
 * is reported as kal_err_is_directory, because on the environments that store
 * the property for a directory it means something else.
 *
 * An implementation that does not claim KAL_FS_PROP_EXECUTABLE for the volume
 * reports kal_err_not_supported and changes nothing. An implementation that
 * claims the position shall be able to perform this. */
int kal_fs_set_executable_at(struct kal_dir base, const char* name, kal_uintptr len,
                             int executable);

/* Excluding other holders from a range of a file. Version 0.10.
 *
 * ADDED BECAUSE ITS ABSENCE WAS SILENTLY UNSAFE ONE LAYER UP, AND THE
 * ADMISSIBILITY ARGUMENT IS THE ONE THE LINK OPERATIONS BELOW ALREADY MAKE.
 *
 * A C library above this interface answers `fcntl(F_SETLK)'. With nothing here
 * to answer it with, openkal-musl returned success and took no lock: two
 * programs held one exclusive lock and neither could find out. Measured against
 * the host, and it is the shape this specification exists to exclude --- an
 * answer that is not true, given to a caller with no way to check it.
 *
 * AND IT IS NOT THE `chmod' CASE, WHICH IS WHY IT IS HERE AND THAT IS NOT.
 * A permission operation was declined because a FAT volume, a UEFI system
 * partition and a Windows access-control list do not share a model. Every
 * environment this specification targets locks a byte range and spells it
 * almost identically. What was missing was a word, not a capability.
 *
 * Whether a VOLUME can is a property of the format rather than of the
 * environment, exactly as it is for links --- a network volume may not, and a
 * read-only medium need not. So it is an operation of this interface answered by
 * `kal_fs_props' and not an interface of its own, which is what clause 6.2
 * requires and what makes it admissible: a caller asks first.
 *
 * `mode' is KAL_LOCK_SHARED or KAL_LOCK_EXCLUSIVE, optionally with KAL_LOCK_WAIT.
 * Without KAL_LOCK_WAIT an operation that would block reports kal_err_again,
 * which is the answer `fcntl' spells EAGAIN and the one a caller polls upon.
 *
 * A length of zero means "from `start' to the end, however far that comes to
 * be", which is the whole-file convention every environment beneath spells the
 * same way.
 *
 * A LOCK IS HELD BY THE FILE AND ENDS WITH IT, AND THAT IS REQUIRED RATHER
 * THAN OBSERVED. It is released by `kal_close' and by the end of the
 * program that holds it, however that program ends.
 *
 * That requirement is the whole reason this belongs here rather than above the
 * line: a caller CAN build exclusion for itself out of KAL_OPEN_EXCLUSIVE and a
 * name, and nothing then releases that name when its holder dies --- so a
 * program that ends abnormally while holding one locks itself out of its own
 * file for ever. Release upon death is what only the environment can supply.
 *
 * AND IT IS THE FILE AND NOT THE PROGRAM, WHICH IS NARROWER THAN ONE
 * ENVIRONMENT'S OLDEST FORM OF THIS. That form releases every lock a program
 * holds upon a node as soon as the program closes ANY descriptor for it, so a
 * library that opened the same file twice destroyed its own lock. An
 * implementation shall not expose that: the holder is this `kal_file'. The
 * environments that have the older form also have a newer one whose holder is
 * exactly the open file, and that is the one to build upon.
 *
 * Two locks upon one file: an implementation may replace the earlier with the
 * later where the ranges meet, which is what every environment beneath does.
 * A caller that requires them distinct opens the file twice. */
#define KAL_LOCK_SHARED    ((kal_uintptr)1u << 0)
#define KAL_LOCK_EXCLUSIVE ((kal_uintptr)1u << 1)
#define KAL_LOCK_WAIT      ((kal_uintptr)1u << 2)

int kal_fs_lock(struct kal_file, kal_u64 start, kal_u64 len, kal_uintptr mode);
int kal_fs_unlock(struct kal_file, kal_u64 start, kal_u64 len);

/* How much the volume a directory is on holds, and how much of that is free,
 * in bytes. Version 0.10.
 *
 * An implementation that does not claim KAL_FS_PROP_CAPACITY for the volume
 * reports kal_err_not_supported. One that claims it answers, and writes zero
 * into a position it cannot distinguish --- which is the same convention
 * `kal_task_parallelism' uses, and for the same reason: a caller must be able
 * to tell "nothing available" from "not answered", and only one of the two is
 * a number to act upon.
 *
 * Either pointer may be null, for a caller that wants one of the two. */
int kal_fs_capacity(struct kal_dir, kal_u64* total, kal_u64* available);

/* Nodes whose content is another name.
 *
 * THESE ARE OPERATIONS OF THIS INTERFACE AND NOT AN INTERFACE OF THEIR OWN,
 * AND CLAUSE 6.2 IS WHY. Whether a volume has such nodes is a property of the
 * format rather than of the environment: one implementation succeeds on one
 * volume and fails on another. A property that varies between the RESOURCES of
 * an interface can be neither an interface nor a word, and is answered by an
 * enquiry taking the resource --- which is `kal_fs_props', and which is what
 * makes these admissible: an operation that is present and cannot be performed
 * here is not clause 6.2's defect, because a caller is able to ask first.
 *
 * `kal_fs_link_read' copies the content of the node into the caller's buffer
 * and reports the length it has, in the shape every counting operation has.
 * `kal_fs_link_create' makes a node at `name' whose content is `target'; the
 * target is not resolved, is not required to exist, and is not required to be a
 * name this interface would accept.
 *
 * KAL_FS_LINK_DIRECTORY states that the target is a directory. One environment
 * requires that at creation and cannot infer it, and cannot make such a node
 * for a target that does not yet exist; another ignores it. A caller that knows
 * says so, and a caller that does not omits it and may be refused on the first
 * environment. */
#define KAL_FS_LINK_DIRECTORY ((kal_uintptr)1u << 0)

int        kal_fs_link_create(struct kal_dir base, const char* name, kal_uintptr len,
                              const char* target, kal_uintptr target_len,
                              kal_uintptr flags);
kal_intptr kal_fs_link_read  (struct kal_dir base, const char* name, kal_uintptr len,
                              char* out, kal_uintptr cap);

/* A second name for a file. Version 0.25.
 *
 * `kal_fs_hard_link' makes `b' in `to' name the node that `a' in `from' names,
 * so that both names reach one file: the same content, the same identity
 * (KAL_INFO_IDENTITY), and a file that remains while either name does. It is the
 * operation `link' and `linkat' perform, and the one `CreateHardLinkW' performs;
 * a C library's `link' and a C++ library's `create_hard_link' are written above
 * it. Clause 11 entry 59.
 *
 * IT IS AN OPERATION OF THIS INTERFACE FOR THE REASON THE OPERATIONS ON LINKS
 * ARE: whether a node may have several names is a property of the volume's
 * format, so kal_fs_props of `to' answers it with KAL_FS_PROP_HARD_LINKS, and a
 * request upon a volume that does not claim it is kal_err_not_supported and makes
 * nothing.
 *
 * `a' IS NOT RESOLVED: a name that is a link (kal_node_link) receives a second
 * name itself, as kal_fs_remove and kal_fs_rename act upon the name and not upon
 * what it leads to. The components before the last are resolved as everywhere.
 *
 * Refusals, each of which makes nothing: kal_err_not_found where `a' names
 * nothing; kal_err_is_directory where it names a directory, which no environment
 * this specification targets gives a second name; kal_err_exists where `b'
 * already names a node; kal_err_not_supported where `from' and `to' are on two
 * volumes, since a name is an entry of one volume's directory and cannot reach a
 * node of another. */
int kal_fs_hard_link(struct kal_dir from, const char* a, kal_uintptr alen,
                     struct kal_dir to,   const char* b, kal_uintptr blen);

/* The name `name' refers to with every link in it followed: absolute, in the
 * environment's spelling, as kal_env_image states a name. Writes min(cap,
 * length) bytes at `out' and returns the length, or the negated error:
 * kal_err_not_found where nothing is there. Version 0.23, where kal_fs_props of
 * `base' holds KAL_FS_PROP_RESOLVED_NAME; otherwise kal_err_not_supported,
 * negated.
 *
 * A C library needs it for `realpath', which resolved a name by asking about
 * each of its components in turn whether it is a link (kal_fs_info with
 * KAL_FS_NO_RESOLVE) --- measured in a language server's session, half a
 * million enquiries where the program of the environment asked the environment
 * once for each file it opened. Every environment that keeps links answers the
 * question for a name it has resolved, and only it can; the enquiries cannot
 * be composed into one by anything above it. */
kal_intptr kal_fs_resolved_name(struct kal_dir base, const char* name, kal_uintptr len,
                                char* out, kal_uintptr cap);

/* Enumeration. The iterator is owned and is released by reading past the end or
 * by closing the directory that produced it. The end is reported by the
 * iterator becoming zero, with kal_ok and a name of length zero (stated in
 * 0.23: one implementation reported kal_err_not_found there, and a caller that
 * treated every other answer as a failure failed at the end of every listing).
 *
 * AN ITERATOR IS PASSED WITH THE DIRECTORY THAT PRODUCED IT, and a closed
 * directory is a released handle (clause 6.7): kal_fs_list_next given one
 * reports kal_err_invalid and does not use the iterator, which closing the
 * directory has released. An enumeration abandoned before its end is therefore
 * ended by the close, and holds nothing afterwards --- measured before version
 * 0.16 stated it, one implementation kept a descriptor for every directory a C
 * library above it had stopped reading early, until the program ran out.
 *
 * The name is copied into the caller's buffer for the reason given at
 * kal_fs_preopen; `name_len' reports the length it has. `kind' describes the
 * node the entry IS --- enumeration does not resolve, because a directory
 * containing a node that refers to itself would otherwise not terminate. */
int kal_fs_list_begin(struct kal_dir, kal_uintptr* iter);
int kal_fs_list_next (struct kal_dir, kal_uintptr* iter,
                      char* name_out, kal_uintptr name_cap,
                      kal_uintptr* name_len, int* kind);

/* kal_fs_list_next, and what the listing told of the entry. Version 0.23.
 *
 * `info->self_size' is set by the caller, as for kal_fs_info. Of the fields
 * `wanted' names, those the environment gave with the entry are filled and
 * stated in `info->present'; `kind' always is, and is the entry's own kind, as
 * kal_fs_list_next reports it. A field it did not give is not filled, and a
 * caller that needs it asks kal_fs_info. Where the directory's volume states
 * KAL_FS_PROP_LIST_INFO, a listing gives size, modified time and identity:
 * one environment returns a batch of entries with all of their attributes in
 * one request, where asking of each entry is a request each.
 *
 * ONE CROSSING FOR A COMMON QUESTION. A program that lists a directory and asks
 * of each entry what it is --- a build tool that decides what is out of date, a
 * language server that scans a tree --- crossed this interface twice for each
 * entry. Where the interface is a call that costs nothing that is nothing; where
 * it is the boundary of a kernel that implements openkal, it is the cost the
 * environment's own batched listing exists to avoid. */
int kal_fs_list_next_info(struct kal_dir, kal_uintptr* iter,
                          char* name_out, kal_uintptr name_cap,
                          kal_uintptr* name_len, kal_u32 wanted,
                          struct kal_node_info* info);

/* ATTENUATION: a directory handle with less than another (version 0.23).
 *
 * A handle is a capability: what it names is what its holder reaches. A holder
 * may derive from it a handle that reaches the same directory with fewer
 * rights, or with a statement attached, and give that away --- to a program it
 * starts (kal_spawn.grants), to a library it calls --- while keeping its own.
 *
 *   KAL_DIR_READ_ONLY    nothing beneath is created, written, removed, renamed,
 *                        linked or marked: such an operation through the handle,
 *                        or through a directory opened beneath it, reports
 *                        kal_err_permission. Opening for reading, enquiring,
 *                        listing and starting a program found beneath are not
 *                        affected.
 *   KAL_DIR_UNCHANGING   the holder states that nothing beneath changes while a
 *                        handle derived from this one lives. An implementation
 *                        may answer an enquiry from what it has read before ---
 *                        that a name is absent from a directory it has listed,
 *                        what a node it has asked about is --- and does not ask
 *                        the environment again. A change made all the same is
 *                        not seen; nothing else is affected.
 *   KAL_DIR_RECORDED     each name reached beneath, and what was found, is
 *                        appended to `record' (below).
 *
 * The handle written to `out' is a new handle, released by kal_close,
 * whose rights are those of `d' less what `rights' withdraws and whose
 * statements are those of `d' and those `rights' adds: attenuation only takes
 * away. A directory opened beneath it has its rights and statements.
 * kal_fs_props of it states KAL_FS_PROP_READ_ONLY and KAL_FS_PROP_UNCHANGING
 * as they hold.
 *
 * THE RECORD. With KAL_DIR_RECORDED, `rights->record' is a file opened for
 * writing; the implementation appends to it, for each distinct name and kind
 * once in the program, `<kind><name>\0', the name relative to the attenuated
 * directory and the kind one byte:
 *
 *   r  opened for reading            w  written, created, removed or renamed
 *   s  asked about, and present      a  asked about or opened, and absent
 *   l  listed
 *
 * and, when the program ends, `e\0'. Entries are appended in batches, each in
 * one write, so that the programs that hold handles on one record --- a program
 * and those it starts with the handle granted --- interleave whole entries. A
 * batch is written when it fills, when the last handle derived from the
 * attenuated one is closed, and when the program ends. A record without an `e'
 * for each program that held a handle on it is of a program that did not end
 * normally, and is not complete. The file is the holder's; the implementation
 * does not close it.
 *
 * WHY A CAPABILITY AND NOT A RUNNER'S INTERCEPTION. Whether a tree may be
 * written, whether it changes, and what a program reached of it are questions
 * the environment answers --- an implementation in a program's process today,
 * a kernel that implements openkal tomorrow --- and the answer belongs to the
 * handle through which the program reaches the tree, whatever runs it.
 *
 * kal_err_invalid for an unknown position in `rights->flags', a `self_size'
 * smaller than the fields before `record', or KAL_DIR_RECORDED without a
 * writable `record'; kal_err_not_supported where the volume does not state
 * KAL_FS_PROP_ATTENUATE. In each, nothing is written to `out'. */
struct kal_dir_rights {
    kal_u32         self_size;   /* set by the caller (clause 5.3) */
    kal_u32         reserved;    /* zero */
    kal_uintptr     flags;       /* KAL_DIR_* */
    struct kal_file record;      /* KAL_DIR_RECORDED */
};

#define KAL_DIR_READ_ONLY  ((kal_uintptr)1u << 0)
#define KAL_DIR_UNCHANGING ((kal_uintptr)1u << 1)
#define KAL_DIR_RECORDED   ((kal_uintptr)1u << 2)

int kal_fs_dir_attenuate(struct kal_dir d, const struct kal_dir_rights* rights,
                         struct kal_dir* out);

#ifdef __cplusplus
}
#endif
#endif /* OPENKAL_FS_H */
