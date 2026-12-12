/* openkal --- what an implementation says about itself before it is used.
 *
 * THIS IS NOT AN INTERFACE. It provides no resource, and clause 3.2 closes
 * the set of core interfaces rather than the set of things every implementation
 * must export. What is here is the specification's own self-description: two
 * operations every conforming implementation exports, belonging to none of the
 * interfaces, so that a consumer can ask before it calls.
 *
 * WHY IT CANNOT BE A NOTE IN THE ARTIFACT. The earlier answer to version skew
 * was a record placed in the object file. Object files are of three kinds here
 * --- ELF, Mach-O and PE --- and a boundary crossed by a trap has no object file
 * at all. An operation is the one form every boundary already has.
 *
 * WHY IT ANSWERS TWO QUESTIONS AND NOT ONE. A consumer that is linked learns
 * an interface's absence from the linker (clause 6.1). A consumer that is bound
 * at load or crosses a boundary has no linker to learn it from, and asking each
 * interface in turn requires calling into it, which is the thing that must not
 * happen first. One word of interface positions answers it for all of them
 * before anything else is called.
 *
 * AND NEITHER ANSWER IS A CAPABILITY. `kal_interfaces' says which interfaces
 * exist, not how they behave; how an implementation behaves within an interface
 * it provides is a property word, which is clause 6.2's own division and is not
 * restated here.
 */
#ifndef OPENKAL_VERSION_H
#define OPENKAL_VERSION_H
#include "types.h"

/* The version of the specification this consumer was compiled against. A
 * consumer compares it with what `kal_version' answers and refuses to proceed
 * against an implementation older than the declarations it holds --- because an
 * older implementation reports conditions this consumer distinguishes as
 * conditions it does not, which is a wrong answer rather than a refusal.
 *
 * THE NUMBER IS CHECKED AGAINST THE PACKAGE, BECAUSE IT HAD DRIFTED. Every
 * implementation answers `kal_version' with this constant, so a number left
 * behind here is a number the whole ecosystem states: releases 0.12 and 0.13
 * each went out with 11 written above, and the comparison a consumer makes was
 * therefore between two equal numbers on every implementation there is.
 * tools/check-version.sh compares these three with the package's own manifest,
 * for the reason tools/check-readme-versions.sh exists --- the one fact a
 * consumer actually asks for was checked by nobody. */
#define KAL_VERSION_MAJOR 0u
#define KAL_VERSION_MINOR 27u
#define KAL_VERSION_PATCH 0u

#define KAL_VERSION_MAKE(major, minor, patch)             \
    (((kal_u64)(major) << 32) | ((kal_u64)(minor) << 16) | \
     ((kal_u64)(patch)))

#define KAL_VERSION \
    KAL_VERSION_MAKE(KAL_VERSION_MAJOR, KAL_VERSION_MINOR, KAL_VERSION_PATCH)

/* Positions in the result of kal_interfaces.
 *
 * A position, once assigned, retains its meaning; a position that has not been
 * assigned reads as zero, so a consumer compiled against a later specification
 * behaves correctly against an earlier implementation. This is clause 6.2's
 * rule for a property word, applied to the presence of interfaces.
 *
 * The three core interfaces have positions of their own even though every
 * implementation provides them. A word in which the answer for some interfaces
 * could not be expressed would be a word a reader has to know the exceptions
 * to. */
#define KAL_IFACE_ABORT    ((kal_u64)1u << 0)
#define KAL_IFACE_STREAM   ((kal_u64)1u << 1)
#define KAL_IFACE_MEMORY   ((kal_u64)1u << 2)
#define KAL_IFACE_ENV      ((kal_u64)1u << 3)
#define KAL_IFACE_TIME     ((kal_u64)1u << 4)
#define KAL_IFACE_RANDOM   ((kal_u64)1u << 5)
#define KAL_IFACE_FS       ((kal_u64)1u << 6)
#define KAL_IFACE_PROCESS  ((kal_u64)1u << 7)
#define KAL_IFACE_TASK     ((kal_u64)1u << 8)
#define KAL_IFACE_EXEC     ((kal_u64)1u << 9)
#define KAL_IFACE_TERMINAL ((kal_u64)1u << 10)
#define KAL_IFACE_CONN     ((kal_u64)1u << 11)   /* version 0.27: was openkal.net's */
#define KAL_IFACE_DATAGRAM ((kal_u64)1u << 12)
#define KAL_IFACE_SPACE    ((kal_u64)1u << 13)
#define KAL_IFACE_TIMEOUT  ((kal_u64)1u << 14)
#define KAL_IFACE_MAP      ((kal_u64)1u << 15)   /* version 0.18 */
#define KAL_IFACE_REGION   ((kal_u64)1u << 16)   /* version 0.20 */
#define KAL_IFACE_PROF     ((kal_u64)1u << 17)   /* version 0.20 */
#define KAL_IFACE_DEBUG    ((kal_u64)1u << 18)   /* version 0.20 */
#define KAL_IFACE_SECRET   ((kal_u64)1u << 19)   /* version 0.26.2 */
/* Position 20 (openkal.channel, 0.26.3 to 0.26.4) is not assigned from 0.27: a channel is a connection. */

#ifdef __cplusplus
extern "C" {
#endif

/* The version of the specification this implementation was written against,
 * encoded by KAL_VERSION_MAKE. */
kal_u64 kal_version(void);

/* The interfaces this implementation provides, as positions above. */
kal_u64 kal_interfaces(void);

/* The properties of one interface this implementation provides, as that interface's positions
 * (`KAL_CONN_PROP_*', `KAL_TASK_PROP_*', ...). `iface' is one KAL_IFACE_* position; zero for an
 * interface not provided, one with no properties, or a word that is not one position. Here, so that
 * asking links nothing of the interface asked about. Version 0.27: replaces each interface's own
 * enquiry. The enquiries about one resource remain where the resource is (`kal_stream_props',
 * `kal_terminal_props', `kal_fs_props'). */
kal_uintptr kal_props(kal_u64 iface);

#ifdef __cplusplus
}
#endif
#endif /* OPENKAL_VERSION_H */
