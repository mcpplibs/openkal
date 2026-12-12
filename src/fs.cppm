// openkal.fs --- directories and open files.
//
// Every operation is relative to a directory the program holds. There is no
// global namespace of paths.
//
// The reason is the admission criterion of clause 7.1. A global namespace is
// unavailable in a capability-based kernel, and an implementation upon one would
// have to construct it. Relative operations are natural everywhere considered:
// they are the primitive on capability systems, and on a hosted system they are
// the family of calls that take a directory, which a C library already uses to
// implement the global forms.
//
// The consequence is that resolving an absolute path is work performed by a C
// library against a root directory the environment supplies, once, rather than
// by each program or by this specification. It is also what allows a program to
// be confined without its cooperation.
module;
#include <openkal/fs.h>

export module openkal.fs;
export import openkal.types;

// A directory, or an open file. Both are owned: the program obtained them and
// releases them.
export using ::kal_dir;
export using ::kal_file;

// What a name refers to, and what is known about it.
export using ::kal_node_kind;
export using ::kal_node_absent;
export using ::kal_node_file;
export using ::kal_node_directory;
export using ::kal_node_link;
export using ::kal_node_other;
export using ::kal_node_info;

export using ::kal_fs_preopen_count;
export using ::kal_fs_preopen;
export using ::kal_fs_open_dir;
export using ::kal_fs_open;
export using ::kal_fs_seek;
export using ::kal_fs_truncate;
export using ::kal_fs_read_at;
export using ::kal_fs_write_at;
export using ::kal_fs_info;
export using ::kal_fs_file_info;
export using ::kal_fs_set_modified;
export using ::kal_fs_set_modified_at;
export using ::kal_fs_set_executable_at;
export using ::kal_fs_lock;
export using ::kal_fs_unlock;
export using ::kal_fs_capacity;
export using ::kal_fs_mkdir;
export using ::kal_fs_remove;
export using ::kal_fs_rename;
export using ::kal_fs_rename_flags;
export using ::kal_fs_list_begin;
export using ::kal_fs_list_next;
export using ::kal_fs_props;
export using ::kal_fs_max_name;
export using ::kal_fs_link_create;
export using ::kal_fs_link_read;
export using ::kal_fs_hard_link;
export using ::kal_fs_resolved_name;
export using ::kal_fs_list_next_info;
export using ::kal_fs_dir_attenuate;
export using ::kal_dir_rights;

static_assert(sizeof(kal_dir)  == sizeof(kal_uintptr), "clause 7.2");
static_assert(sizeof(kal_file) == sizeof(kal_uintptr), "clause 7.2");
// Clause 5.3: the layout is frozen. An implementation and a consumer built at
// different times must agree on where each field is, and nothing else reports
// a disagreement.
//
// EVERY OFFSET IS THE SAME ON A THIRTY-TWO AND A SIXTY-FOUR BIT TARGET, AND
// THAT IS A PROPERTY THAT HAD TO BE DESIGNED FOR RATHER THAN OBSERVED.
//
// Version 0.8 held the size in a `kal_uintptr` and relied on the compiler's
// padding to place the timestamp at the same offset on both widths. It worked,
// and it worked by coincidence: it stopped working the moment a second word of
// pointer width was added in front. Measured on `riscv32-none-elf` when the
// earlier form met a consumer that instantiates the 32-bit layout ---
// `mcpplibs/riscv-virt-rt`, whose rv32 leg is the only place it exists ---
// which is also where the earlier form's offset assertion first failed.
//
// So the fields are fixed widths, and the two words of positions are `kal_u32`.
// Forty-eight bytes on both widths, by construction rather than by arithmetic
// that happens to agree; fifty-six from version 0.13, for the same reason.
static_assert(__builtin_offsetof(kal_node_info, self_size)   ==  0);
static_assert(__builtin_offsetof(kal_node_info, present)     ==  4);
static_assert(__builtin_offsetof(kal_node_info, size)        ==  8);
static_assert(__builtin_offsetof(kal_node_info, modified_ns) == 16);
static_assert(__builtin_offsetof(kal_node_info, identity)    == 24);
static_assert(__builtin_offsetof(kal_node_info, kind)        == 40);
static_assert(__builtin_offsetof(kal_node_info, writable)    == 44);
// Version 0.13 appends a field, which clause 4.2 permits for this structure
// alone. The offsets above are unchanged; the size is the size of the structure
// a consumer built against this revision holds, and `self_size' is how an
// implementation learns which size a caller holds.
static_assert(__builtin_offsetof(kal_node_info, executable)  == 48);
static_assert(__builtin_offsetof(kal_node_info, reserved)    == 52);
static_assert(sizeof(kal_node_info) == 56);
// The rights of an attenuation (0.23): two words of size and reserve, the
// flags, and the record's handle --- one machine word each after the first.
static_assert(__builtin_offsetof(kal_dir_rights, flags) == 8, "clause 5.3");
static_assert(__builtin_offsetof(kal_dir_rights, record) == 8 + sizeof(kal_uintptr), "clause 5.3");
static_assert(sizeof(kal_dir_rights) == 8 + 2 * sizeof(kal_uintptr), "clause 5.3");

export namespace kal::fs {

using dir  = kal_dir;
using file = kal_file;

// A directory and a file are released, and a file read and written, through the operations every
// handle has (version 0.27).
inline void close(dir d) { kal_close(kal_handle{KAL_KIND_DIR, d.h}); }
inline void close(file f) { kal_close(kal_handle{KAL_KIND_FILE, f.h}); }
inline kal_stream stream_of(file f) { return kal_stream_of(kal_handle{KAL_KIND_FILE, f.h}); }
using info = kal_node_info;

struct props_tag;
using props = kal::props<props_tag>;

inline constexpr props case_sensitive{KAL_FS_PROP_CASE_SENSITIVE};
inline constexpr props links         {KAL_FS_PROP_LINKS};
inline constexpr props modified_time {KAL_FS_PROP_MODIFIED_TIME};
inline constexpr props atomic_rename {KAL_FS_PROP_ATOMIC_RENAME};
inline constexpr props make_links    {KAL_FS_PROP_MAKE_LINKS};
inline constexpr props locks         {KAL_FS_PROP_LOCKS};
inline constexpr props capacity      {KAL_FS_PROP_CAPACITY};
inline constexpr props executable    {KAL_FS_PROP_EXECUTABLE};
// A rename that fails rather than replaces (KAL_RENAME_NO_REPLACE) is answered
// on this volume. Version 0.17.
inline constexpr props rename_no_replace{KAL_FS_PROP_RENAME_NO_REPLACE};
// A name in this directory may be a rendezvous of openkal.conn
// (kal_conn_listen). Version 0.17.
inline constexpr props local_endpoint{KAL_FS_PROP_LOCAL_ENDPOINT};
// A name is removed at once although a file of that name is open (clause
// 7.14). Version 0.17.
inline constexpr props remove_open{KAL_FS_PROP_REMOVE_OPEN};
// kal_fs_resolved_name is answered on this volume. Version 0.23.
inline constexpr props resolved_name{KAL_FS_PROP_RESOLVED_NAME};
// Attenuation, and what a handle carries; a listing with attributes (0.23).
inline constexpr props attenuate{KAL_FS_PROP_ATTENUATE};
inline constexpr props read_only{KAL_FS_PROP_READ_ONLY};
inline constexpr props unchanging{KAL_FS_PROP_UNCHANGING};
inline constexpr props list_info{KAL_FS_PROP_LIST_INFO};
// A file may be given a second name (kal_fs_hard_link). Version 0.25.
inline constexpr props hard_links{KAL_FS_PROP_HARD_LINKS};

// What kal_fs_dir_attenuate takes away or states (0.23).
struct dir_right_tag;
using dir_rights = kal::props<dir_right_tag>;
inline constexpr dir_rights dir_read_only{KAL_DIR_READ_ONLY};
inline constexpr dir_rights dir_unchanging{KAL_DIR_UNCHANGING};
inline constexpr dir_rights dir_recorded{KAL_DIR_RECORDED};

struct rename_flag_tag;
using rename_flags = kal::props<rename_flag_tag>;
inline constexpr rename_flags no_replace{KAL_RENAME_NO_REPLACE};

enum : int { seek_set = KAL_SEEK_SET, seek_current = KAL_SEEK_CURRENT, seek_end = KAL_SEEK_END };

// The flags of kal_fs_open, composable and distinguishable from a capability
// word: an intent and a property are different kinds of thing, and a word that
// serves as both is a word a program can pass to the wrong operation.
struct open_tag;
using open_flags = kal::props<open_tag>;

namespace open {
inline constexpr open_flags read     {KAL_OPEN_READ};
inline constexpr open_flags write    {KAL_OPEN_WRITE};
inline constexpr open_flags create   {KAL_OPEN_CREATE};
inline constexpr open_flags exclusive{KAL_OPEN_EXCLUSIVE};
inline constexpr open_flags truncate {KAL_OPEN_TRUNCATE};
inline constexpr open_flags append   {KAL_OPEN_APPEND};
inline constexpr open_flags anonymous{KAL_OPEN_ANONYMOUS};
}

// The mode of kal_fs_lock, in its own kind for the reason `open_flags' is in
// one: an intent and a capability word are different things, and a word that
// serves as both can be passed to the wrong operation.
//
// AND IT IS HERE BECAUSE A `#define' DOES NOT CROSS A MODULE BOUNDARY.
// The header's macros are invisible to a consumer that writes `import
// openkal.fs', so a position added to the C header and not to this file is a
// position half the consumers cannot name. The specification's own conformance
// suite is such a consumer, and it is what reported the omission:
//
//     error: use of undeclared identifier 'KAL_LOCK_EXCLUSIVE'
struct lock_tag;
using lock_mode = kal::props<lock_tag>;

namespace lock {
inline constexpr lock_mode shared   {KAL_LOCK_SHARED};
inline constexpr lock_mode exclusive{KAL_LOCK_EXCLUSIVE};
inline constexpr lock_mode wait     {KAL_LOCK_WAIT};
}

inline int lock_range(file f, kal_u64 start, kal_u64 len, lock_mode mode) {
    return kal_fs_lock(f, start, len, mode.bits);
}

inline int open_file(dir base, const char* name, kal_uintptr len,
                     open_flags flags, file* out) {
    return kal_fs_open(base, name, len, flags.bits, out);
}

inline kal_uintptr preopen_count() { return kal_fs_preopen_count(); }

// The first entry, which denotes the directory the program was started in: the
// one an implementation supplies, or the first a starter granted (clause 7.13).
inline dir working() {
    dir d{}; kal_uintptr l = 0;
    kal_fs_preopen(0, &d, nullptr, 0, &l);
    return d;
}

// The properties of the volume a directory is on. An enquiry taking the
// resource, because every position is a property of the format rather than of
// the environment: one machine mounts a case-sensitive volume beside a
// case-insensitive one.
inline props properties(dir d) { return props{kal_fs_props(d)}; }
inline bool  has(dir d, props p) { return properties(d).has(p); }

inline kal_uintptr max_name() { return kal_fs_max_name(); }

// The fields an enquiry may ask for and may report. A macro is not exportable
// from a module, and a consumer that reaches for one has to include the header
// it came from --- which is the seam clause 4.2 exists to remove.
namespace field {
inline constexpr kal_u32 kind     = KAL_INFO_KIND;
inline constexpr kal_u32 size     = KAL_INFO_SIZE;
inline constexpr kal_u32 modified = KAL_INFO_MODIFIED;
inline constexpr kal_u32 writable = KAL_INFO_WRITABLE;
inline constexpr kal_u32 identity = KAL_INFO_IDENTITY;
inline constexpr kal_u32 executable = KAL_INFO_EXECUTABLE;
inline constexpr kal_u32 all      = KAL_INFO_ALL;
}

// Positions in the flags word of an enquiry.
inline constexpr kal_uintptr no_resolve = KAL_FS_NO_RESOLVE;
inline constexpr kal_uintptr link_directory = KAL_FS_LINK_DIRECTORY;

// An enquiry structure that states how much of itself exists on this side.
inline kal_node_info info_for_caller() {
    kal_node_info v{}; v.self_size = sizeof v; return v;
}

}
