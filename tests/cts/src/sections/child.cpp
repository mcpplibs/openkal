module okc.child;

// Every openkal module is imported unconditionally, in this and in every other
// section. An import creates no link-time dependency of its own --- what
// creates one is a call --- so the conditionals that select what is examined
// guard the calls and never the imports. They could not guard the imports in
// any case: an import inside a conditional block is refused by the build, and
// refused for a good reason, since a module graph that depends on the
// preprocessor is a module graph that cannot be scanned.
import openkal.types;
import openkal.abort;
import openkal.env;
import openkal.stream;
import openkal.time;
import openkal.fs;
import openkal.process;
import openkal.map;
import openkal.memory;

namespace okc {
namespace {

bool same(const char* a, kal_uintptr alen, const char* b) {
    kal_uintptr n = 0; while (b[n]) ++n;
    if (n != alen) return false;
    for (kal_uintptr i = 0; i < n; ++i) if (a[i] != b[i]) return false;
    return true;
}

}  // namespace

const char* argument_for(errand e) {
    switch (e) {
        case errand::exit_with_33:       return "--child-exit";
        case errand::exit_after_writing: return "--child-exit-after-writing";
        case errand::abort_with_message: return "--child-abort";
        case errand::wait_to_be_terminated: return "--child-wait";
        case errand::report_grants:      return "--child-grants";
        case errand::report_no_preopens: return "--child-no-preopens";
        case errand::end_as_requested:   return "--child-end-as-requested";
        case errand::count_requests:     return "--child-count-requests";
        case errand::map_beyond_shortened: return "--child-map-beyond-shortened";
        case errand::hold_memory:        return "--child-hold-memory";
        case errand::grow_memory:        return "--child-grow-memory";
        case errand::read_and_write_null: return "--child-read-and-write-null";
        case errand::report_resources:   return "--child-report-resources";
        case errand::fault:              return "--child-fault";
        case errand::write_in_first_grant: return "--child-write-in-first-grant";
        case errand::count_vectors:      return "--child-count-vectors";
        case errand::declare_unit:       return "--child-declare-unit";
        case errand::report_given:       return "--child-report-given";
        case errand::relay_composed:     return "--child-relay-composed";
        case errand::relay_own:          return "--child-relay-own";
        case errand::none:               break;
    }
    return "";
}

errand child_errand() {
#ifdef MCPP_FEATURE_ENV
    for (kal_uintptr i = 1; i < kal_env_arg_count(); ++i) {
        char abuf[1024];
        const kal_intptr alen = kal_env_arg(i, abuf, sizeof abuf);
        if (alen < 0 || static_cast<kal_uintptr>(alen) >= sizeof abuf) continue;
        const kal_uintptr len = static_cast<kal_uintptr>(alen);
        const char* a = abuf;
        if (same(a, len, argument_for(errand::exit_with_33)))       return errand::exit_with_33;
        if (same(a, len, argument_for(errand::exit_after_writing))) return errand::exit_after_writing;
        if (same(a, len, argument_for(errand::abort_with_message))) return errand::abort_with_message;
        if (same(a, len, argument_for(errand::wait_to_be_terminated))) return errand::wait_to_be_terminated;
        if (same(a, len, argument_for(errand::report_grants)))      return errand::report_grants;
        if (same(a, len, argument_for(errand::report_no_preopens))) return errand::report_no_preopens;
        if (same(a, len, argument_for(errand::end_as_requested)))   return errand::end_as_requested;
        if (same(a, len, argument_for(errand::count_requests)))     return errand::count_requests;
        if (same(a, len, argument_for(errand::map_beyond_shortened))) return errand::map_beyond_shortened;
        if (same(a, len, argument_for(errand::hold_memory)))  return errand::hold_memory;
        if (same(a, len, argument_for(errand::grow_memory)))  return errand::grow_memory;
        if (same(a, len, argument_for(errand::read_and_write_null))) return errand::read_and_write_null;
        if (same(a, len, argument_for(errand::report_resources))) return errand::report_resources;
        if (same(a, len, argument_for(errand::fault)))            return errand::fault;
        if (same(a, len, argument_for(errand::write_in_first_grant))) return errand::write_in_first_grant;
        if (same(a, len, argument_for(errand::count_vectors)))    return errand::count_vectors;
        if (same(a, len, argument_for(errand::declare_unit)))     return errand::declare_unit;
        if (same(a, len, argument_for(errand::report_given)))     return errand::report_given;
        if (same(a, len, argument_for(errand::relay_composed)))   return errand::relay_composed;
        if (same(a, len, argument_for(errand::relay_own)))        return errand::relay_own;
        // The errand is the second element; what follows it under
        // `count_vectors' is two thousand elements that name none.
        break;
    }
#endif
    return errand::none;
}

namespace {
// Something the specification requires shall NOT run after kal_exit. A static
// object whose destructor writes is the shortest thing that would betray an
// implementation calling a C library's exit instead of terminating.
//
// GUARDED ON `openkal.process`, WHICH IS THE INTERFACE THAT MAKES THE
// OBSERVATION RATHER THAN THE ONE THE OBJECT USES.
//
// The object is armed only by a copy this program starts, and only
// `okc.abort`'s section starts one. Where `openkal.process` is absent no copy
// is ever started, the object can never be armed, and its destructor is
// unreachable — while still costing the program a `__cxa_atexit`, which is a
// facility of the C++ ABI rather than of openkal.
//
// Measured 2026-08-23, building this suite for `riscv64-none-elf` against
// `openkal-opensbi` — the only thing standing between the suite and a machine
// with no operating system:
//
//     ld.lld: error: undefined symbol: __cxa_atexit
//     >>> referenced by child.cpp:36 … obj/child.o:(__cxx_global_var_init)
//
// ⇒ The observation is not lost by this guard. It is already conditional on a
// copy being startable, and `okc.abort` reports it as not observed when one
// cannot be — which is the same answer, arrived at by the interface inventory
// rather than by a link failure.
#ifdef MCPP_FEATURE_PROCESS
struct after {
    bool armed = false;
    ~after() {
#ifdef MCPP_FEATURE_CORE
        if (armed) kal_stream_write(kal_stdout(), "DESTRUCTOR RAN\n", 15);
#endif
    }
};
after g_after;
#endif
}  // namespace

[[noreturn]] void perform(errand e) {
    switch (e) {
        case errand::exit_with_33:
            // Clause 7.6: the first element of the vector is the name the
            // started program observes as its own, passed unaltered. The copy
            // reports which one it saw through its status, because that is the
            // only channel openkal.process defines --- and reporting it is what
            // makes the parent's observation an observation rather than an
            // assumption.
#ifdef MCPP_FEATURE_ENV
            {
                kal_uintptr len = 0;
                char sbuf[1024];
                const kal_intptr slen = kal_env_arg(0, sbuf, sizeof sbuf);
                const char* self = (slen >= 0 && static_cast<kal_uintptr>(slen) < sizeof sbuf)
                                 ? (len = static_cast<kal_uintptr>(slen), sbuf) : nullptr;
                if (!self || !same(self, len, "openkal-conformance-child")) kal_exit(36);
            }
#endif
            kal_exit(33);
        case errand::exit_after_writing:
            // The status is 34, and the parent additionally requires that this
            // program's output contain the written bytes and not the
            // destructor's: an implementation that terminated by way of a C
            // library's exit would run the destructor, and clause 7.8 says it
            // shall not.
#ifdef MCPP_FEATURE_PROCESS
            g_after.armed = true;
#endif
#ifdef MCPP_FEATURE_CORE
            kal_stream_write(kal_stdout(), "BEFORE EXIT\n", 12);
#endif
            kal_exit(34);
        case errand::abort_with_message:
            kal_abort("openkal-conformance: the message kal_abort was given\n", 52);
        case errand::end_as_requested:
            // The word is taken over, awaited for two seconds, and the copy then
            // ends as the request would have. 98: no request arrived as one ---
            // the environment ended this copy outright, or never asked. 99: the
            // operation returned although a request had arrived.
#if defined(MCPP_FEATURE_PROCESS) && defined(MCPP_FEATURE_TIME)
            if (const kal_u32* word = kal_process_stop_requested()) {
                kal_stream_write(kal_stdout(), "ARMED\n", 6);
                for (int i = 0; i < 400 && *word == 0; ++i) kal_time_sleep(5u * 1000u * 1000u);
                if (*word == 0) kal_exit(98);
                kal_process_end_as_requested();
                kal_exit(99);
            }
#endif
            kal_exit(98);
        case errand::count_requests:
            // The word is taken over and two requests are awaited, five seconds
            // in all. 40: each request changed the word and it is non-zero. 41:
            // the second request left the word as the first had (0.24's word).
            // 98: no request arrived as one.
#if defined(MCPP_FEATURE_PROCESS) && defined(MCPP_FEATURE_TIME)
            if (const kal_u32* word = kal_process_stop_requested()) {
                kal_stream_write(kal_stdout(), "ARMED\n", 6);
                for (int i = 0; i < 1000 && *word == 0; ++i) kal_time_sleep(5u * 1000u * 1000u);
                const kal_u32 first = *word;
                if (first == 0) kal_exit(98);
                for (int i = 0; i < 400 && *word == first; ++i) kal_time_sleep(5u * 1000u * 1000u);
                const kal_u32 second = *word;
                kal_exit(second != first && second != 0 ? 40 : 41);
            }
#endif
            kal_exit(98);
        case errand::wait_to_be_terminated:
#ifdef MCPP_FEATURE_TIME
            for (;;) kal_time_sleep(5u * 1000u * 1000u);
#else
            for (;;) { }
#endif
        case errand::report_grants:
            // The copy reports through its status which part disagreed: the
            // number of preopens, a name, or the directory behind a name.
#ifdef MCPP_FEATURE_FS
            {
                if (kal_fs_preopen_count() != 2) kal_exit(40);
                for (kal_uintptr i = 0; i < 2; ++i) {
                    kal_dir d{}; char name[64]; kal_uintptr nlen = 0;
                    if (kal_fs_preopen(i, &d, name, sizeof name, &nlen) != kal_ok) kal_exit(41);
                    if (!same(name, nlen, grant_names[i])) kal_exit(42);
                    kal_file f{}; char buf[8];
                    if (kal_fs_open(d, grant_marker_file, sizeof grant_marker_file - 1,
                                    kal::fs::open::read.bits, &f) != kal_ok) kal_exit(43);
                    const kal_intptr r = kal_stream_read(kal::fs::stream_of(f), buf, sizeof buf);
                    kal::fs::close(f);
                    if (r < 0 || !same(buf, static_cast<kal_uintptr>(r), grant_markers[i])) kal_exit(44);
                }
                kal_exit(0);
            }
#endif
            kal_exit(45);
        case errand::map_beyond_shortened:
            // A file of three alignments, every byte 0xA5, is mapped whole as a
            // SHARED region and shortened to 100 bytes (a private region may keep
            // what it showed, as it may for any change to its file). 50: the
            // shortening was refused. Otherwise the bytes after the new end in its
            // page are read (51 if one is not zero) and then a page wholly beyond
            // it: the copy ends with a fault, or reads zero (52), or reads what was
            // removed (55, which the specification forbids). 100 + the error: the
            // file could not be made (56: written; 57: mapped).
#if defined(MCPP_FEATURE_MAP) && defined(MCPP_FEATURE_FS)
            {
                const char name[] = "okc-conformance-map-short.tmp";
                kal_file f{};
                const auto flags = kal::fs::open::read | kal::fs::open::write
                                 | kal::fs::open::create | kal::fs::open::truncate;
                if (const int oe = kal_fs_open(kal::fs::working(), name, sizeof name - 1, flags.bits, &f); oe != kal_ok) kal_exit(100 + oe);
                const kal_uintptr size = 3 * static_cast<kal_uintptr>(kal::map::alignment);
                unsigned char block[4096];
                for (unsigned char& b : block) b = 0xA5;
                for (kal_uintptr at = 0; at < size; at += sizeof block)
                    if (kal_stream_write(kal::fs::stream_of(f), block, sizeof block) != static_cast<kal_intptr>(sizeof block)) kal_exit(56);
                void* region = nullptr;
                if (kal_map_file(f, 0, size, kal::map::shared.bits, &region) != kal_ok) kal_exit(57);
                // The region is released and the file closed before the copy
                // ends, so that the file the suite removes afterwards is held
                // by nothing.
                const auto finish = [&](int status) {
                    kal_map_release(region, size);
                    kal::fs::close(f);
                    kal_exit(status);
                };
                const int e = kal_fs_truncate(f, 100);
                if (e != kal_ok) finish(e == kal_err_permission ? 50 : 54);
                volatile const unsigned char* bytes = static_cast<const unsigned char*>(region);
                for (kal_uintptr i = 100; i < 4096; ++i) if (bytes[i] != 0) finish(51);
                const unsigned char beyond = bytes[2 * static_cast<kal_uintptr>(kal::map::alignment)];
                finish(beyond == 0 ? 52 : 55);
            }
#endif
            kal_exit(45);
        case errand::read_and_write_null:
            // The three positions hold the null device. 61: a read did not
            // report the end of input. 62, 63: a write to standard output or
            // standard error was not accepted in full. 60: all three held.
#ifdef MCPP_FEATURE_CORE
            {
                char buf[16];
                if (kal_stream_read(kal_stdin(), buf, sizeof buf) != 0) kal_exit(61);
                if (kal_stream_write(kal_stdout(), "discarded\n", 10) != 10) kal_exit(62);
                if (kal_stream_write(kal_stderr(), "discarded\n", 10) != 10) kal_exit(63);
                kal_exit(60);
            }
#endif
            kal_exit(64);
        case errand::report_resources:
#ifdef MCPP_FEATURE_ENV
            kal_exit(40 + kal_env_resources());
#endif
            kal_exit(49);
        case errand::fault: {
            // Through a pointer the compiler cannot see is null, so that the
            // write is made and not reasoned away.
            int* volatile nowhere = nullptr;
            *nowhere = 1;
            kal_exit(50);
        }
        case errand::write_in_first_grant:
#ifdef MCPP_FEATURE_FS
            {
                kal_dir d{}; kal_uintptr l = 0;
                if (kal_fs_preopen(0, &d, nullptr, 0, &l) != kal_ok) kal_exit(72);
                kal_file f{};
                static const char name[] = "okc-conformance-confined.tmp";
                const int e2 = kal::fs::open_file(d, name, sizeof name - 1,
                                                  kal::fs::open::write | kal::fs::open::create, &f);
                if (e2 == kal_err_permission) kal_exit(70);
                if (e2 == kal_ok) { kal::fs::close(f); kal_fs_remove(d, name, sizeof name - 1); kal_exit(71); }
                kal_exit(72);
            }
#endif
            kal_exit(72);
        case errand::report_given:
#ifdef MCPP_FEATURE_ENV
            {
                // What this copy was given is one variable. An environment may
                // add variables of its own to every program it starts (wine
                // adds its configuration and SystemRoot), so what is observed is
                // that the given one arrived and that no preference was written.
                char value[16];
                const kal_intptr v = kal_env_var("OKC_E", 5, value, sizeof value);
                const bool given = v == 1 && value[0] == '1';
                kal_exit(110 + kal_env_resources() + (given ? 0 : 10));
            }
#endif
            kal_exit(129);
        case errand::relay_composed:
#if defined(MCPP_FEATURE_ENV) && defined(MCPP_FEATURE_PROCESS)
            {
                const char* argv[2] = { "openkal-conformance-child", argument_for(errand::report_given) };
                kal_uintptr lens[2] = { 25, 0 };
                while (argv[1][lens[1]]) ++lens[1];
                const char* env[1] = { "OKC_E=1" };
                const kal_uintptr env_lens[1] = { 7 };
                int spawned = -1, status = -1, terminated = -1;
                if (start_copy_given(argv, lens, 2, env, env_lens, 1, spawned, status, terminated)
                    && spawned == kal_ok && terminated == 0)
                    kal_exit(status);
            }
#endif
            kal_exit(129);
        case errand::relay_own:
#if defined(MCPP_FEATURE_ENV) && defined(MCPP_FEATURE_PROCESS)
            {
                // Its own environment, composed entry by entry as a caller that
                // passes its environment on composes it (process.h).
                static char storage[65536];
                static const char* env[512];
                static kal_uintptr env_lens[512];
                kal_uintptr count = 0, used = 0;
                for (kal_uintptr i = 0; i < kal_env_var_count() && count < 512; ++i) {
                    char name[256];
                    const kal_intptr n = kal_env_var_at(i, name, sizeof name);
                    if (n <= 0 || static_cast<kal_uintptr>(n) >= sizeof name) continue;
                    const kal_intptr v = kal_env_var(name, static_cast<kal_uintptr>(n), nullptr, 0);
                    if (v < 0 || used + static_cast<kal_uintptr>(n + 1 + v) > sizeof storage) continue;
                    char* entry = storage + used;
                    for (kal_intptr k = 0; k < n; ++k) entry[k] = name[k];
                    entry[n] = '=';
                    kal_env_var(name, static_cast<kal_uintptr>(n), entry + n + 1, static_cast<kal_uintptr>(v));
                    env[count] = entry;
                    env_lens[count] = static_cast<kal_uintptr>(n + 1 + v);
                    used += env_lens[count];
                    ++count;
                }
                const char* argv[2] = { "openkal-conformance-child", argument_for(errand::report_resources) };
                kal_uintptr lens[2] = { 25, 0 };
                while (argv[1][lens[1]]) ++lens[1];
                int spawned = -1, status = -1, terminated = -1;
                if (start_copy_given(argv, lens, 2, env, env_lens, count, spawned, status, terminated)
                    && spawned == kal_ok && terminated == 0)
                    kal_exit(status);
            }
#endif
            kal_exit(139);
        case errand::count_vectors:
#ifdef MCPP_FEATURE_ENV
            {
                // The lengths are asked with no buffer, so the copy holds
                // neither vector: what it reports is what it was given.
                int status = 100;
                const kal_uintptr args = kal_env_arg_count();
                if (args == 2 + vector_count) status += 1;
                kal_uintptr named = 0;
                const kal_uintptr prefix = sizeof vector_name - 1;
                for (kal_uintptr i = 0; i < kal_env_var_count(); ++i) {
                    char name[64];
                    const kal_intptr n = kal_env_var_at(i, name, sizeof name);
                    if (n < static_cast<kal_intptr>(prefix) || static_cast<kal_uintptr>(n) >= sizeof name) continue;
                    if (!same(name, prefix, vector_name)) continue;
                    if (kal_env_var(name, static_cast<kal_uintptr>(n), nullptr, 0)
                            == static_cast<kal_intptr>(vector_value)) ++named;
                }
                if (named == vector_count) status += 2;
                for (kal_uintptr i = 2; i < args; ++i)
                    if (kal_env_arg(i, nullptr, 0) == static_cast<kal_intptr>(vector_long)) { status += 4; break; }
                kal_exit(status);
            }
#endif
            kal_exit(99);
        case errand::declare_unit:
#ifdef MCPP_FEATURE_PROCESS
            {
                kal_job unit{}; char reference[512]; kal_uintptr used = 0;
                const int e = kal_process_job_create(&unit, reference, sizeof reference, &used);
                if (e == kal_ok) kal_exit(used != 0 ? 80 : 82);
                kal_exit(e == kal_err_not_supported ? 81 : 82);
            }
#endif
            kal_exit(82);
        case errand::hold_memory:
        case errand::grow_memory:
            // Memory written through, so that every environment charges it ---
            // one that charges what is resident sees it as one that charges
            // what is committed does. 47: the memory could not be obtained.
#ifdef MCPP_FEATURE_TIME
            {
                constexpr kal_uintptr step = kal_uintptr{8} << 20;
                const int steps = e == errand::hold_memory ? 4 : 64;
                for (int i = 0; i < steps; ++i) {
                    auto* p = static_cast<volatile unsigned char*>(kal_alloc(step, 4096));
                    // Refused: an environment that holds a limit by refusing
                    // allocations ends the unit next, and the copy waits for it.
                    if (!p && e == errand::grow_memory) break;
                    if (!p) kal_exit(47);
                    for (kal_uintptr at = 0; at < step; at += 4096) p[at] = static_cast<unsigned char>(at >> 12 | 1);
                    if (e == errand::grow_memory) kal_time_sleep(20u * 1000u * 1000u);
                }
                for (int i = 0; i < 4000; ++i) kal_time_sleep(5u * 1000u * 1000u);
                kal_exit(77);
            }
#endif
            kal_exit(45);
        case errand::report_no_preopens:
#ifdef MCPP_FEATURE_FS
            kal_exit(kal_fs_preopen_count() == 0 ? 0 : 46);
#endif
            kal_exit(45);
        case errand::none:
            break;
    }
    kal_exit(35);
}

// --- where this program is ---------------------------------------------------

#if defined(MCPP_FEATURE_ENV) && defined(MCPP_FEATURE_FS)

namespace {

bool is_separator(char c) { return c == '/' || c == '\\'; }

// Whether `name' is a prefix of `whole' that ends at a component boundary.
// A supplied directory whose own name ends in a separator --- a volume, on an
// environment that names volumes --- matches without requiring another.
bool prefix_at_boundary(const char* name, kal_uintptr nlen,
                        const char* whole, kal_uintptr wlen) {
    if (nlen == 0 || nlen > wlen) return false;
    for (kal_uintptr i = 0; i < nlen; ++i) if (name[i] != whole[i]) return false;
    if (is_separator(name[nlen - 1])) return true;
    return nlen == wlen || is_separator(whole[nlen]);
}

}  // namespace

bool locate_self(kal_dir& base, const char*& relative, kal_uintptr& relative_len) {
    kal_uintptr len = 0;
    static char a0[1024];
    const kal_intptr a0len = kal_env_arg(0, a0, sizeof a0);
    const char* argv0 = (a0len >= 0 && static_cast<kal_uintptr>(a0len) < sizeof a0)
                      ? (len = static_cast<kal_uintptr>(a0len), a0) : nullptr;
    if (!argv0 || len == 0) return false;

    // A copy is started with a bare name as its first element, which locates
    // nothing; the image's name, as the environment resolved it, locates the
    // copy that starts another copy (0.26.1, `relay_composed', `relay_own').
    bool bare = true;
    for (kal_uintptr i = 0; i < len; ++i) if (is_separator(argv0[i])) { bare = false; break; }
    if (bare) {
        static char image[1024];
        const kal_intptr ilen = kal_env_image(image, sizeof image);
        if (ilen > 0 && static_cast<kal_uintptr>(ilen) < sizeof image) {
            argv0 = image;
            len = static_cast<kal_uintptr>(ilen);
        }
    }

    kal_uintptr best = 0, best_len = 0;
    bool found = false;
    for (kal_uintptr i = 0; i < kal_fs_preopen_count(); ++i) {
        kal_dir d{}; char name[1024]; kal_uintptr nlen = 0;
        if (kal_fs_preopen(i, &d, name, sizeof name, &nlen) != kal_ok) continue;
        if (nlen >= sizeof name) continue;
        if (!prefix_at_boundary(name, nlen, argv0, len)) continue;
        if (!found || nlen > best_len) { found = true; best = i; best_len = nlen; }
    }

    if (!found) {
        // No supplied directory names it, so the name is already relative to
        // the directory the program was started in --- which is the first
        // directory the environment supplied.
        base = kal::fs::working();
        relative = argv0; relative_len = len;
        return relative_len > 0;
    }

    kal_dir d{}; kal_uintptr nlen = 0;
    kal_fs_preopen(best, &d, nullptr, 0, &nlen);
    base = d;
    kal_uintptr at = best_len;
    while (at < len && is_separator(argv0[at])) ++at;
    relative = argv0 + at;
    relative_len = len - at;
    return relative_len > 0;
}

#else

bool locate_self(kal_dir&, const char*&, kal_uintptr&) { return false; }

#endif

// --- starting a copy ---------------------------------------------------------

#if defined(MCPP_FEATURE_ENV) && defined(MCPP_FEATURE_FS) && defined(MCPP_FEATURE_PROCESS)

bool start_copy_running(const char* first_element, const char* errand_argument,
                        kal_process& out) {
    kal_dir base{}; const char* rel = nullptr; kal_uintptr rel_len = 0;
    if (!locate_self(base, rel, rel_len)) return false;

    const char* argv[2] = { first_element, errand_argument };
    kal_uintptr lens[2];
    for (int i = 0; i < 2; ++i) { kal_uintptr n = 0; while (argv[i][n]) ++n; lens[i] = n; }

    // The copy runs where the suite runs, not where the suite's program is: a
    // copy that writes a file writes it beside the suite's own, and the
    // directory a name resolves against may be a volume's root, which the
    // suite's user need not be able to write (a program named by its full path
    // resolves against the volume that holds it).
    const kal_spawn_streams streams{ 0, 0, 0 };
    const kal_spawn         how{ base, kal::fs::working(), nullptr, nullptr, 0, 0 };
    return kal_process_spawn(&how, rel, rel_len, argv, lens, 2, nullptr, nullptr, 0,
                             &streams, &out) == kal_ok;
}

bool start_copy(const char* first_element, const char* errand_argument,
                int& status, int& terminated) {
    kal_process child{};
    if (!start_copy_running(first_element, errand_argument, child)) return false;
    const int e = kal_process_wait(child, &status, &terminated);
    kal::process::close(child);
    return e == kal_ok;
}

bool start_copy_in_unit(const char* errand_argument, kal_job& unit, kal_process& out) {
    kal_dir base{}; const char* rel = nullptr; kal_uintptr rel_len = 0;
    if (!locate_self(base, rel, rel_len)) return false;
    const char* argv[2] = { "openkal-conformance-child", errand_argument };
    kal_uintptr lens[2];
    for (int i = 0; i < 2; ++i) { kal_uintptr n = 0; while (argv[i][n]) ++n; lens[i] = n; }
    const kal_spawn_streams streams{ 0, 0, 0 };
    const kal_spawn         how{ base, kal::fs::working(), &unit, nullptr, 0, 0 };
    return kal_process_spawn(&how, rel, rel_len, argv, lens, 2, nullptr, nullptr, 0,
                             &streams, &out) == kal_ok;
}

bool start_copy_granting(const char* errand_argument, const kal_preopen* grants,
                         kal_uintptr count, int& status, int& terminated) {
    kal_dir base{}; const char* rel = nullptr; kal_uintptr rel_len = 0;
    if (!locate_self(base, rel, rel_len)) return false;

    const char* argv[2] = { "openkal-conformance-child", errand_argument };
    kal_uintptr lens[2];
    for (int i = 0; i < 2; ++i) { kal_uintptr n = 0; while (argv[i][n]) ++n; lens[i] = n; }

    const kal_spawn_streams streams{ 0, 0, 0 };
    const kal_spawn         how{ base, base, nullptr, grants, count, 0 };
    kal_process child{};
    if (kal_process_spawn(&how, rel, rel_len, argv, lens, 2, nullptr, nullptr, 0,
                          &streams, &child) != kal_ok)
        return false;
    const int e = kal_process_wait(child, &status, &terminated);
    kal::process::close(child);
    return e == kal_ok;
}

bool start_copy_granting_with(const char* errand_argument, const kal_preopen* grants,
                              kal_uintptr count, kal_uintptr flags, const kal_spawn_streams& streams,
                              int& spawned, int& status, int& terminated) {
    kal_dir base{}; const char* rel = nullptr; kal_uintptr rel_len = 0;
    if (!locate_self(base, rel, rel_len)) return false;
    const char* argv[2] = { "openkal-conformance-child", errand_argument };
    kal_uintptr lens[2];
    for (int i = 0; i < 2; ++i) { kal_uintptr n = 0; while (argv[i][n]) ++n; lens[i] = n; }
    const kal_spawn how{ base, base, nullptr, grants, count, flags };
    kal_process child{};
    spawned = kal_process_spawn(&how, rel, rel_len, argv, lens, 2, nullptr, nullptr, 0,
                                &streams, &child);
    if (spawned != kal_ok) return true;
    const int e = kal_process_wait(child, &status, &terminated);
    kal::process::close(child);
    return e == kal_ok;
}

bool start_copy_given(const char** argv, const kal_uintptr* lens, kal_uintptr count,
                      const char** env, const kal_uintptr* env_lens, kal_uintptr env_count,
                      int& spawned, int& status, int& terminated) {
    kal_dir base{}; const char* rel = nullptr; kal_uintptr rel_len = 0;
    if (!locate_self(base, rel, rel_len)) return false;
    const kal_spawn_streams streams{ 0, 0, 0 };
    const kal_spawn         how{ base, kal::fs::working(), nullptr, nullptr, 0, 0 };
    kal_process child{};
    spawned = kal_process_spawn(&how, rel, rel_len, argv, lens, count, env, env_lens, env_count,
                                &streams, &child);
    if (spawned != kal_ok) return true;
    const int e = kal_process_wait(child, &status, &terminated);
    kal::process::close(child);
    return e == kal_ok;
}

bool start_copy_with(const char* errand_argument, kal_uintptr flags,
                     const kal_spawn_streams& streams, int& spawned,
                     int& status, int& terminated) {
    kal_dir base{}; const char* rel = nullptr; kal_uintptr rel_len = 0;
    if (!locate_self(base, rel, rel_len)) return false;
    const char* argv[2] = { "openkal-conformance-child", errand_argument };
    kal_uintptr lens[2];
    for (int i = 0; i < 2; ++i) { kal_uintptr n = 0; while (argv[i][n]) ++n; lens[i] = n; }
    const kal_spawn how{ base, kal::fs::working(), nullptr, nullptr, 0, flags };
    kal_process child{};
    spawned = kal_process_spawn(&how, rel, rel_len, argv, lens, 2, nullptr, nullptr, 0,
                                &streams, &child);
    if (spawned != kal_ok) return true;
    const int e = kal_process_wait(child, &status, &terminated);
    kal::process::close(child);
    return e == kal_ok;
}

bool start_copy_in_unit_with(const char* errand_argument, kal_job& unit, kal_uintptr flags,
                             const kal_spawn_streams& streams, int& spawned,
                             int& status, int& terminated) {
    kal_dir base{}; const char* rel = nullptr; kal_uintptr rel_len = 0;
    if (!locate_self(base, rel, rel_len)) return false;
    const char* argv[2] = { "openkal-conformance-child", errand_argument };
    kal_uintptr lens[2];
    for (int i = 0; i < 2; ++i) { kal_uintptr n = 0; while (argv[i][n]) ++n; lens[i] = n; }
    const kal_spawn how{ base, kal::fs::working(), &unit, nullptr, 0, flags };
    kal_process child{};
    spawned = kal_process_spawn(&how, rel, rel_len, argv, lens, 2, nullptr, nullptr, 0,
                                &streams, &child);
    if (spawned != kal_ok) return true;
    const int e = kal_process_wait(child, &status, &terminated);
    kal::process::close(child);
    return e == kal_ok;
}

#else

bool start_copy_in_unit_with(const char*, kal_job&, kal_uintptr, const kal_spawn_streams&,
                             int&, int&, int&) { return false; }
bool start_copy(const char*, const char*, int&, int&) { return false; }
bool start_copy_running(const char*, const char*, kal_process&) { return false; }
bool start_copy_in_unit(const char*, kal_job&, kal_process&) { return false; }
bool start_copy_granting(const char*, const kal_preopen*, kal_uintptr, int&, int&) { return false; }
bool start_copy_with(const char*, kal_uintptr, const kal_spawn_streams&, int&, int&, int&) { return false; }
bool start_copy_given(const char**, const kal_uintptr*, kal_uintptr, const char**,
                      const kal_uintptr*, kal_uintptr, int&, int&, int&) { return false; }
bool start_copy_granting_with(const char*, const kal_preopen*, kal_uintptr, kal_uintptr,
                              const kal_spawn_streams&, int&, int&, int&) { return false; }

#endif

}  // namespace okc
