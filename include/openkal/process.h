/* openkal.process --- a program image that has been started. The operations
 * are to start one, to wait for it, and to request its termination.
 * Duplication of the calling image is not among them: duplicating an address
 * space and its execution state cannot be performed faithfully on every
 * environment this specification targets. */
#ifndef OPENKAL_PROCESS_H
#define OPENKAL_PROCESS_H
#include "types.h"
#include "fs.h"
/* For `kal_process_pipe', whose pair of streams is what a parent speaks to
 * a started program through. A sibling header, per the rule this specification
 * keeps for its own headers. */
#include "stream.h"

struct kal_process { kal_uintptr h; };

/* A program's full identity, copied from kal_process_info's id/started_ns.
 * Neither field is a native process identifier a caller may interpret. */
struct kal_program_identity { kal_u64 id; kal_u64 started_ns; };

/* How a started program's standard streams are supplied. A stream handle of
 * zero denotes that the program inherits the corresponding stream of its
 * parent, which is what an environment without a general mechanism for
 * passing handles can always provide.
 *
 * A STREAM PLACED HERE IS THE STARTED PROGRAM'S FOR AS LONG AS THAT PROGRAM
 * RUNS, AND THE CALLER MAY RELEASE ITS OWN REFERENCE AS SOON AS THE SPAWN HAS
 * RETURNED. `kal_process_pipe' below already requires this of a caller in as
 * many words --- a parent that does not release `theirs' after the spawn never
 * observes the end of input on `mine' --- so an implementation that did not
 * carry the stream across would make that instruction impossible to follow. It
 * is stated here for streams in general, because a caller that places the stream
 * of a file it opened for the purpose is in the same position and had nothing to
 * read.
 *
 * ZERO IS RESERVED HERE AND IS NOT RESERVED IN `openkal.stream', WHICH IS A
 * COLLISION AND IS RECORDED RATHER THAN REPAIRED.
 *
 * `kal_stream' has no distinguished value: an implementation whose streams are
 * its environment's own descriptors answers `kal_stdin()' with zero, and
 * openkal-linux does. The two readings agree at position `in' --- placing
 * standard input at standard input and inheriting it are the same act --- and
 * cannot be told apart anywhere else, so a caller that places its own standard
 * input at position `out' or `err' is asking for something this structure cannot
 * express.
 *
 * ⇒ A caller that cannot tolerate the ambiguity DOES NOT PASS THE VALUE: it
 * reports the request as unsupported, which is what a library above this
 * interface can act upon, rather than passing on a word that will be read as
 * inheritance. An implementation MAY remove the ambiguity for its own resources
 * by not answering any stream enquiry with zero, and one that does so removes it
 * for every caller.
 *
 * Repairing it in this structure would mean a second declaration --- clause 8
 * forbids altering this one --- and the case it would serve is a caller that
 * sends a program's output to its own standard input. Recorded here so that the
 * next implementation meets it in the specification rather than in a program
 * that wrote to the wrong stream. */
struct kal_spawn_streams {
    struct kal_stream in;
    struct kal_stream out;
    struct kal_stream err;
};

/* One directory a started program shall receive among its preopens. The layout
 * is frozen (clause 5.3). */
struct kal_preopen {
    struct kal_dir dir;
    const char*    name;
    kal_uintptr    len;
};

/* Positions in kal_props(KAL_IFACE_PROCESS) --- what an IMPLEMENTATION can do. What a
 * CALLER asks for is the KAL_SPAWN_ word below, and the two are deliberately
 * separate: one describes the environment, the other one start. */
#define KAL_PROCESS_PROP_TERMINATE      ((kal_uintptr)1u << 0)
#define KAL_PROCESS_PROP_STREAM_PASSING ((kal_uintptr)1u << 1)
#define KAL_PROCESS_PROP_EXIT_STATUS    ((kal_uintptr)1u << 2)
#define KAL_PROCESS_PROP_PIPE           ((kal_uintptr)1u << 3)
/* A non-empty `grants' is answered here. */
#define KAL_PROCESS_PROP_GRANT_DIR      ((kal_uintptr)1u << 4)
/* KAL_SPAWN_BOUND_LIFETIME is answered here. Version 0.10. */
#define KAL_PROCESS_PROP_BOUND_LIFETIME ((kal_uintptr)1u << 5)
/* A non-null `job' in kal_spawn is answered here. Version 0.11. */
#define KAL_PROCESS_PROP_JOB            ((kal_uintptr)1u << 6)
/* kal_process_stop_requested answers a word rather than null. Version 0.11. */
#define KAL_PROCESS_PROP_STOP_REQUESTED ((kal_uintptr)1u << 7)
/* kal_process_open_id finds a program by its identifier. Version 0.17. */
#define KAL_PROCESS_PROP_OPEN_ID        ((kal_uintptr)1u << 8)
/* KAL_SPAWN_ONE_STRING is answered here. Version 0.17.1. */
#define KAL_PROCESS_PROP_ONE_STRING     ((kal_uintptr)1u << 9)
/* kal_process_job_usage answers. Version 0.20. */
#define KAL_PROCESS_PROP_JOB_USAGE      ((kal_uintptr)1u << 10)
/* kal_process_job_limit is answered, and the ENVIRONMENT holds a unit to its
 * limit: the unit cannot exceed it. Version 0.20. */
#define KAL_PROCESS_PROP_JOB_LIMIT_HARD ((kal_uintptr)1u << 11)
/* kal_process_job_limit is answered, and the IMPLEMENTATION holds a unit to its
 * limit by watching what it uses: the unit may exceed it by what it allocates
 * between two observations before it is ended. Version 0.20. */
#define KAL_PROCESS_PROP_JOB_LIMIT_SUPERVISED ((kal_uintptr)1u << 12)
/* KAL_SPAWN_NULL_IN, KAL_SPAWN_NULL_OUT and KAL_SPAWN_NULL_ERR are answered
 * here. Version 0.22. */
#define KAL_PROCESS_PROP_NULL_STREAMS   ((kal_uintptr)1u << 13)
/* KAL_SPAWN_CONFINE is honoured: the environment holds a started program to
 * its grants. Version 0.23. */
#define KAL_PROCESS_PROP_CONFINE        ((kal_uintptr)1u << 14)
/* Declared units, portable references and retirement. Version 0.24. */
#define KAL_PROCESS_PROP_JOB_OBSERVE    ((kal_uintptr)1u << 15)
/* The environment has one task: kal_process_spawn returns after the started
 * program has ended, and kal_process_wait answers its status at once. Claimed
 * without TERMINATE and CHANNEL. Clause 7.19. Version 0.25.1. */
#define KAL_PROCESS_PROP_RUNS_TO_END    ((kal_uintptr)1u << 16)
/* KAL_SPAWN_FOREGROUND is honoured, and kal_process_job_foreground is answered.
 * Clause 7.20. Version 0.26.3. */
#define KAL_PROCESS_PROP_FOREGROUND     ((kal_uintptr)1u << 17)
/* KAL_SPAWN_NO_TERMINAL is honoured. Clause 7.21. Version 0.26.3. */
#define KAL_PROCESS_PROP_NO_TERMINAL    ((kal_uintptr)1u << 18)
/* A UNIT HOLDS ITS MEMBERS: a program in a unit, and every program it starts,
 * cannot leave it by any operation of its own. What a unit's reference says
 * about who a program runs for can then be relied upon. An environment whose
 * groups a member may leave does not claim it, and a consumer that needs the
 * guarantee obtains it from an environment that gives it (clause 7.22).
 * Version 0.26.3. */
#define KAL_PROCESS_PROP_UNIT_HELD      ((kal_uintptr)1u << 19)

/* HOW A PROGRAM IS STARTED, AND IT IS ONE OPERATION BECAUSE 0.11 STOPPED
 * MAKING IT A FAMILY.
 *
 * Until 0.11 there were three declarations --- `kal_process_spawn',
 * `..._with' and `..._bound' --- and they were never three operations. They were
 * ONE operation and three modifiers of it, spelled as separate declarations for
 * exactly one reason: clause 8 forbids adding an argument to a declaration that
 * exists, so each new modifier had to arrive as a new name.
 *
 * THE 0.10 COMMENT ON `..._bound' PREDICTED WHERE THAT ENDS, IN TERMS:
 * "Declaring every combination is how an interface acquires four spawns and then
 * eight, so the combination is declared when something needs it and not before."
 *
 * Something needed it, and the evidence was a single function signature in a
 * consumer --- `run_shell_stream(argv, cwd, …, timeout_ms)', whose child calls
 * `setpgid(0, 0)' and `chdir(cwd)' on ADJACENT LINES. Two more modifiers, wanted
 * together. Four orthogonal modifiers is sixteen declarations, each of which must
 * then be written in every implementation.
 *
 * ⇒ So the modifiers moved into a record and the family collapsed to its first
 * member. `..._with' and `..._bound' are GONE rather than kept beside it: openkal
 * has no users outside this ecosystem yet, so there is no one to keep a second
 * spelling for, and an interface that offers two ways to say one thing has to
 * explain the difference for ever. A caller written against the old shape fails
 * to COMPILE --- different arity, different types --- which is the loud failure and
 * not the quiet one.
 *
 * The layout is frozen (clause 5.3). */
struct kal_spawn {
    /* What `path' is resolved against. NAMING the program, and nothing else. */
    struct kal_dir base;

    /* THE DIRECTORY THE PROGRAM RUNS IN, AND IT IS REQUIRED.
     *
     * openkal deliberately has no ambient working directory --- "wherever I happen
     * to be" is not something this interface can name --- so there is no default
     * that would be true, and a caller that does not care passes `base'.
     *
     * NAMING A PROGRAM AND NAMING WHERE IT RUNS ARE TWO DIRECTORIES. Before
     * 0.11 there was one, and a C library above could not answer
     * `posix_spawn_file_actions_addchdir_np' at all: `chdir' moved what the
     * LIBRARY resolved names against and the started program still ran where its
     * caller had been. Measured against a host, which answers the directory the
     * caller entered.
     *
     * ⇒ This does not weaken the refusal openkal already makes. Declining to
     * CHANGE a running program's working directory is right --- that is shared
     * mutable state between execution contexts --- and that reason has never
     * applied to stating, once, at the moment of starting, where a program runs. */
    struct kal_dir work;

    /* THE UNIT THIS PROGRAM BELONGS TO, AND IT IS THE ONE FIELD HERE THAT IS
     * WRITTEN AS WELL AS READ.
     *
     *   null            this program belongs to no unit of the caller's making
     *   *job == 0       a new unit is formed, and its identity is written here
     *   *job != 0       this program joins the unit that word names
     *
     * IN AND OUT BECAUSE NEITHER KIND OF SYSTEM CAN DO IT THE OTHER WAY. This
     * system creates the unit first and puts members into it; that one has the
     * unit created BY its first member --- a process group's identity is a
     * process's --- so there is nothing to create beforehand. An operation that
     * opened an empty unit would be natural to one and impossible to the other,
     * and clause 7.1 says which of the two is then at fault. Establishing the
     * identity at the first start is the only shape both perform without keeping
     * a table.
     *
     * ⇒ Unchanged if the start fails. An implementation that does not claim
     * KAL_PROCESS_PROP_JOB reports kal_err_not_supported for a non-null `job'
     * rather than starting a program outside the unit that was asked for.
     *
     * ENTERING A UNIT HAS A COST ON SOME SYSTEMS AND THAT IS WHY IT IS PER
     * START. Where the unit is a process group, entering a new one LEAVES THE
     * TERMINAL'S FOREGROUND GROUP, so a program with an interface whose child
     * then reads the terminal stops on SIGTTIN. A caller that has given the
     * started program pipes for all three streams wants a unit; an interactive
     * caller must never be given one silently.
     *
     * AND THE TWO KINDS OF UNIT ARE NOT EQUALLY STRONG. A job is named by a
     * handle that is never reused; a process group is named by a process
     * identifier, which is reused once the leader has ended and the numbers have
     * wrapped. Terminating a unit whose leader is long gone can therefore reach a
     * different unit on such a system. This is what those systems do --- every
     * program that calls `killpg' lives with it --- and it is recorded rather than
     * hidden behind an interface that reads as though it were not so.
     *
     * AND THIS IS WHERE A UNIT IS ESTABLISHED --- AT THE START, BY WHOEVER
     * STARTS. A caller names the unit here and the implementation performs the
     * placement, so the unit and the program that can name it are on the same
     * side of the boundary. `kal_process_job_enter' is the other half and is not
     * a way around this: it places THE CALLER, for the sake of the spawns the
     * caller goes on to perform.
     *
     * IT FOLLOWS THAT A COPY'S UNIT CANNOT BE NAMED BY THE ORIGINAL, and a C
     * library composing job control meets this rather than reading it. Duplicate
     * the image, have the copy form a unit, then signal that unit from the
     * original: the copy's handle is the copy's --- clause 6.7 builds it from an
     * index into the copy's own table --- and clause 11 entry 9 conveys nothing
     * back. The composition has no closure, and the entry records what an
     * implementation did when it met the dead end rather than leaving the next
     * one to repeat it. */
    struct kal_job* job;

    /* The directories the started program receives, read back through
     * `kal_fs_preopen' in the order given and under the names given. A count
     * of zero starts a program with no preopens at all, which is a different
     * thing from not asking (a null `grants'), which leaves the directories an
     * implementation supplies by default.
     *
     * The first grant is the directory the started program regards as the one
     * it was started in, as the first preopen is for every program; a C
     * library above openkal resolves a relative name against it and an absolute
     * name against the grant whose name is the longest prefix, so names that
     * are absolute paths serve such a program best. A grant confines a program
     * that uses only its preopens; one that reaches beyond them through its
     * environment is confined by the environment or not at all. How a grant is
     * conveyed is the implementation's concern. Clause 7.13. */
    const struct kal_preopen* grants;
    kal_uintptr               grant_count;

    kal_uintptr flags;   /* KAL_SPAWN_* */
};

/* The started program does not outlive its caller: when the calling image ends,
 * however it ends, the started program ends too.
 *
 * ADDED IN 0.10 BECAUSE A CALLER WAS TOLD A FALSEHOOD. Clause 7.1 declines to
 * replace a running image, so a C library asked for `execve' composes it --- and
 * the composition leaves THREE images where a system with the operation has two:
 * the caller, a copy that waits, and the program. A signal reaches the middle
 * one. Measured with a host as control: identical status words, opposite
 * outcomes --- the caller is told the program died on the signal it sent while the
 * program runs to completion, unsupervised. openkal-linux#13. */
#define KAL_SPAWN_BOUND_LIFETIME ((kal_uintptr)1u << 0)

/* THE VECTOR JOINED AS IT IS, WHERE A PROGRAM RECEIVES ONE STRING. Version
 * 0.17.1, clause 7.6.
 *
 * An environment that gives a started program one string, which the program
 * splits by rules of its own, ordinarily quotes each element so that the
 * conventional splitting recovers the vector. A program whose rules are not the
 * convention cannot be given every argument through that quoting: the command
 * interpreter takes the rest of the string after `/c' as a command line of its
 * own grammar, and a quoted element arrives with the quoting's escapes in it.
 * With this flag the first element is quoted as usual and the others are joined
 * after it by single spaces, as they are. An environment that gives a program a
 * vector answers kal_err_not_supported: the request means nothing there. */
#define KAL_SPAWN_ONE_STRING ((kal_uintptr)1u << 1)

/* THE ENVIRONMENT'S NULL DEVICE AT A POSITION. Version 0.22, clause 7.15.
 *
 * A position of `kal_spawn_streams' is inherited (zero) or receives a stream the
 * caller placed. These give it a third answer: at that position the started
 * program reads the end of input, and what it writes there is accepted and
 * discarded. Every environment that starts programs has such a device and names
 * it in its own spelling --- `/dev/null' on Linux and macOS, `NUL' on Windows ---
 * and a program cannot reach it through this interface by a name, because the
 * interface names nothing outside the directories it supplies. A C library maps
 * its own spelling of the device onto these.
 *
 * A flag beside a non-zero stream at the same position is kal_err_invalid: the
 * two answers exclude each other. */
#define KAL_SPAWN_NULL_IN  ((kal_uintptr)1u << 2)
#define KAL_SPAWN_NULL_OUT ((kal_uintptr)1u << 3)
#define KAL_SPAWN_NULL_ERR ((kal_uintptr)1u << 4)

/* The environment holds the started program to its grants and their rights
 * (kal_fs_dir_attenuate), even where the program reaches files without this
 * interface. Version 0.23, where KAL_PROCESS_PROP_CONFINE is set; elsewhere
 * kal_err_not_supported, and nothing is started.
 *
 * A grant confines a program that uses only its preopens (clause 7.13); this
 * flag asks the environment to confine one that does not --- a program whose
 * C library reaches the file system directly, or one that has been made to.
 * It is the caller's request and not a consequence of granting, because a
 * program built for its environment needs directories it was not granted (the
 * environment's own libraries, for one dynamically linked), and only a caller
 * that knows what it starts can say that nothing else is needed. A language
 * server's caller asks it of the engine it starts: one subverted by a source
 * file it was given reaches the project, its toolchain and its caches, and
 * nothing else of the user's. */
#define KAL_SPAWN_CONFINE ((kal_uintptr)1u << 5)

/* THE RESOURCE PREFERENCE of the started program (version 0.23): balanced,
 * space spent for time (performance), or time spent for space (economy). None
 * of the three, and the started program has the one the environment it is
 * given carries --- the caller's, when the caller passes its own environment on;
 * the implementation writes none and removes none (version 0.26.1, clause 7.17).
 * More than one is kal_err_invalid. The program reads it with kal_env_resources (env.h), and
 * each layer acts on it within itself: a loader's caches, a C library's
 * allocator, an implementation's caches and the environment's memory policy.
 * A request about cost and not about meaning: no operation answers otherwise
 * for it. */
#define KAL_SPAWN_RESOURCES_BALANCED    ((kal_uintptr)1u << 6)
#define KAL_SPAWN_RESOURCES_PERFORMANCE ((kal_uintptr)1u << 7)
#define KAL_SPAWN_RESOURCES_ECONOMY     ((kal_uintptr)1u << 8)

/* THE STARTED PROGRAM'S UNIT HOLDS THE FOREGROUND OF ITS TERMINAL (version 0.26.3,
 * clause 7.20). Where the started program's input stream is a terminal and the
 * caller's unit holds that terminal's foreground, the started program's unit is
 * given it before the program runs its first instruction; otherwise the flag
 * changes nothing. The caller takes it back with kal_process_job_foreground.
 *
 * WHY A FLAG AND NOT ONLY THE OPERATION. Entering a unit leaves the terminal's
 * foreground where the unit is a process group (`kal_spawn.job'), and a program
 * that then reads the terminal, or changes its mode, is stopped by the
 * environment. A caller that gave the foreground after the start would race the
 * program it started: a program that touched the terminal first is already
 * stopped, and giving the foreground does not resume it. Every shell gives it on
 * both sides for this reason; the started side is the implementation's.
 *
 * It needs a unit: with a null `job' it is kal_err_invalid. An implementation
 * that does not claim KAL_PROCESS_PROP_FOREGROUND reports kal_err_not_supported
 * and starts nothing. */
#define KAL_SPAWN_FOREGROUND            ((kal_uintptr)1u << 9)

/* THE STARTED PROGRAM HAS NO CONTROLLING TERMINAL (version 0.26.3, clause 7.21).
 * It cannot reach a terminal its caller did not give it: a question it would ask
 * of one --- a password, a confirmation --- fails at once instead of waiting
 * where nobody answers. What clause 7.13 requires of handles, for the terminal
 * an environment otherwise lets a program reach by name.
 *
 * Refused, kal_err_invalid, where one of the three streams the program receives
 * is a terminal (it would be given one), with KAL_SPAWN_FOREGROUND (it would
 * hold one), and with a `job' that names an existing unit: where a unit is a
 * process group, a program without a controlling terminal leads a session of its
 * own, and a session cannot hold a group of another. Forming a new unit is
 * allowed; the started program is its first member. One rule on every system,
 * although the last refusal is needed on some only (clause 6.4). An
 * implementation that does not claim KAL_PROCESS_PROP_NO_TERMINAL reports
 * kal_err_not_supported and starts nothing. */
#define KAL_SPAWN_NO_TERMINAL           ((kal_uintptr)1u << 10)

/* A set of started programs that end together --- see `kal_spawn.job'. One
 * machine word, as every handle here is. */
struct kal_job { kal_uintptr h; };

#ifdef __cplusplus
extern "C" {
#endif

/* Starts a program. The argument vector is complete and is passed unaltered:
 * argv[0] is the name the started program observes as its own, and an
 * implementation neither derives it from path nor prepends anything to the
 * vector. Clause 7.6.
 *
 * Everything that varies between one start and another is in `kal_spawn', which
 * is why this is one declaration and not a family --- see the comment there.
 *
 * THE VECTOR AND THE ENVIRONMENT ARE BOUNDED BY THE ENVIRONMENT ALONE (version
 * 0.26, clause 7.6): an implementation keeps no bound of its own upon the
 * number of elements or their size, and a start the environment refuses for
 * the size of what it was given is kal_err_no_space.
 *
 * EACH ENVIRONMENT ENTRY IS `NAME=value', and an entry that holds no `=', or
 * whose name is empty, is kal_err_invalid and starts nothing. Version 0.17
 * states it: one implementation refused such an entry and another passed it to
 * the started program, so a caller could not know which program it was
 * starting. `kal_env_var_at' answers a NAME, so a caller copying its own
 * environment composes the entry from `kal_env_var_at' and `kal_env_var'.
 *
 * An implementation reports kal_err_not_supported, and starts nothing, when the
 * request names something it cannot do: a flag whose position it does not claim
 * in `kal_props(KAL_IFACE_PROCESS)', or a non-empty `grants' without
 * KAL_PROCESS_PROP_GRANT_DIR. STARTING THE PROGRAM WITHOUT THE THING ASKED FOR
 * IS NOT AN OPTION --- a caller that asked for a bound lifetime and got a program
 * without one has been given a program that outlives it, which is the failure the
 * flag exists to remove.
 *
 * A START THAT DID NOT HAPPEN IS REPORTED, AND IS REPORTED BY ITS REASON. An
 * implementation shall not report kal_ok, and shall not yield a process, for a
 * program that was not started; a caller that receives a handle for a start
 * that failed can discover the failure only as an exit status, which cannot be
 * told apart from a program that ran and returned that status. The reason is
 * the one the environment gave: a name that is not there is kal_err_not_found,
 * one that may not be started is kal_err_permission, a directory is
 * kal_err_is_directory, and a name that is there and may be started but is not
 * in a form this environment can start is kal_err_not_program (version 0.13).
 * The last is distinct from kal_err_io because no device reported a failure,
 * and a C library above maps it back to the condition its callers act upon. */
int kal_process_spawn(const struct kal_spawn* how,
                      const char*  path,  kal_uintptr path_len,
                      const char** argv,  const kal_uintptr* argv_lens, kal_uintptr argc,
                      const char** envp,  const kal_uintptr* envp_lens, kal_uintptr envc,
                      const struct kal_spawn_streams* streams,
                      struct kal_process* out);

/* A pipe: a pair of streams of which one end is intended to cross a spawn boundary. Named
 * `kal_process_channel' before 0.27, when "channel" came to mean a connection's message shape.
 *
 * The caller holds `mine'; `theirs' is what it places in a
 * `kal_spawn_streams'. Bytes written to one end are read from the other, and
 * the pair is the mechanism a parent uses to speak to a child it started ---
 * which openkal otherwise has no way to express, because the standard streams
 * are borrowed and cannot be manufactured.
 *
 * THE PAIR HAS ONE DIRECTION, AND IT IS STATED BECAUSE IT WAS NOT. Version
 * 0.17. `mine' is the end that READS and `theirs' the end that WRITES: placed
 * as a started program's `out' or `err', `theirs' carries what the program
 * writes to `mine'. A caller that writes to a started program's input asks for
 * a second pair and uses it the other way about --- places `mine' at `in' and
 * writes to `theirs'. Before 0.17 the text named no direction, both
 * implementations of the time made `mine' the reading end, and a caller that
 * guessed the other way wrote into an end that refused (measured: a consumer's
 * first program to feed a child's input read nothing).
 *
 * BOTH ENDS ARE OWNED. A parent that does not release `theirs' after the spawn
 * never observes the end of input on `mine' --- the classic deadlock of this
 * arrangement. Each end is released with kal_close as KAL_KIND_STREAM_OWNED, a kind of
 * its own because a stream in general has no owner (KAL_KIND_STREAM is never
 * released) and an end of a pipe has one. */
int  kal_process_pipe(struct kal_stream* mine, struct kal_stream* theirs);

/* Waits for a started program to end, and reports its status and whether it
 * was ended rather than ending itself: `terminated' is zero when the program
 * ended with `status', and non-zero when something ended it. Since 0.20 the
 * value says by what, where it was this interface's own doing:
 * KAL_TERMINATED_LIMIT when the program's unit exceeded the limit
 * kal_process_job_limit placed on it, and 1 for every other end the program
 * did not choose. A caller that only tests for non-zero is unaffected. */
#define KAL_TERMINATED_LIMIT 2
int kal_process_wait(struct kal_process, int* status, int* terminated);

/* Requests the termination of ONE started program, whatever unit it is in.
 *
 * ITS MEANING DOES NOT DEPEND ON HOW THAT PROGRAM WAS STARTED, and 0.11 is
 * where that became true. The shape this replaced was a flag on the spawn, after
 * which this operation reached one program or a whole tree according to a
 * property of the handle that no caller could see. An operation whose meaning
 * turns on invisible state is the thing this interface exists to avoid, so the
 * unit has an operation of its own and the caller says which it means. */
int kal_process_terminate(struct kal_process);
/* A program's handle is released with kal_close (KAL_KIND_PROCESS); releasing it does not end the
 * program. Version 0.27. */

/* A WORD THIS PROGRAM'S ENVIRONMENT SETS WHEN SOMEBODY HAS ASKED IT TO END.
 * Zero until then, non-zero afterwards, and never cleared. Null where an
 * implementation does not claim KAL_PROCESS_PROP_STOP_REQUESTED.
 *
 * IT COUNTS THE REQUESTS. Version 0.25. Each request that reaches the program
 * adds one to the word, and an addition that would make it zero makes it one,
 * so the word is never zero again once a request has arrived. A program that
 * survives a request and goes on --- an interactive program to which every
 * interrupt keystroke is a request to abandon the current command --- compares
 * the word with the value it last saw and learns of each request, and one that
 * waits with `kal_task_wait' upon the value it saw is woken by the next. Before
 * 0.25 the word was set to a non-zero value once, and a second request could
 * not be told from none. Clause 11 entry 60.
 *
 * THIS IS NOT A SIGNAL INTERFACE, AND THE DIFFERENCE IS WHY IT CAN EXIST AT
 * ALL. Signals are one environment's mechanism: a numbered set, a disposition per
 * program, a handler that interrupts whatever was running. This system has them;
 * that one has console control events, which arrive on a NEW EXECUTION CONTEXT
 * and cover a different set of causes; two of the environments this
 * specification targets have no processes to signal. An interface shaped like
 * signals would be the borrowed shape clause 7.1 names.
 *
 * WHAT WAS ACTUALLY MISSING WAS ONE SENTENCE, and it is the only one of the
 * uses of signals that this interface could not already express:
 *
 *     terminating a program            kal_process_terminate
 *     terminating a unit               kal_process_job_terminate
 *     the far end of a stream is gone  reported by kal_stream_write
 *     a started program ended          kal_process_wait
 *     a bound upon waiting             openkal.timeout
 *     waking another context           kal_task_wake
 *     THIS PROGRAM HAS BEEN ASKED TO END        --- nothing, until now
 *
 * ⇒ A WORD AND NOT A HANDLER. A handler is a call into arbitrary code at an
 * arbitrary point, which is the part of signals that does not travel: the other
 * system runs its notification on a context of its own, and reproducing an
 * interruption there would be a compatibility layer. A word is read when the
 * program chooses, or WAITED UPON with `kal_task_wait' --- which this
 * specification already has, and which `openkal.timeout' already bounds. No new
 * concept, and none of the re-entrancy rules a handler forces on every caller.
 *
 * IT IS A NOTICE AND NOT A VETO. The program is told; whether it ends is its
 * own affair, and it may still be ended afterwards by something it cannot
 * observe --- which is true on every system this targets and is why the word says
 * "requested" rather than "will happen".
 *
 * IT DOES NOT SAY WHO ASKED, OR HOW. One word, because a program that is
 * asked to end does the same thing whoever asked. An implementation that can
 * distinguish causes may add an enquiry later; this one does not need altering
 * for that.
 *
 * ONE OWNER FROM THE FIRST CALL. Version 0.17. From the first call of this
 * operation in a program, a request to end that reaches the program is
 * delivered through the word and through nothing else: the implementation
 * replaces whatever its environment would have done upon the request,
 * including an arrangement the program itself made earlier by means outside
 * this interface. A request that the party which STARTED the program arranged
 * not to be delivered at all --- an environment lets a starter say so, and a
 * program started in the background is commonly started that way --- remains
 * undelivered: taking it over would end a program its starter meant to be
 * immune, and the word would read zero for ever, which is true. Before 0.17
 * the text said neither, and two implementations restored delivery of a
 * request their starter had declined.
 *
 * AND IT SAYS NOTHING ABOUT AN END THAT CANNOT BE OBSERVED. Where a program is
 * ended outright --- the un-declinable signal here, the abrupt termination there,
 * `kal_process_job_terminate' through this interface --- nothing is set, because
 * nothing anywhere gets to notice. That symmetry is the reason this is
 * implementable on both kinds of system rather than on one. */
const kal_u32* kal_process_stop_requested(void);

/* ENDS THIS PROGRAM AS THE REQUEST TO END WOULD HAVE ENDED IT, had the program
 * not taken the request over. Version 0.17.
 *
 * A program that has been asked to end, and has finished what it does before
 * ending, should end in the way that tells its starter it was asked to: a
 * starter that waits observes `terminated' from `kal_process_wait', and a shell
 * running a loop stops the loop rather than starting the next program. Ending
 * through `kal_exit' with any status tells the starter something else ---
 * that the program chose to end --- and nothing above this interface can
 * produce the other report, because it is the environment's own report of an
 * end it caused.
 *
 * Returns only if the program has not been asked to end, with
 * kal_err_invalid: there is no request whose manner could be reproduced. Where
 * the program has been asked to end, it does not return. Every environment that
 * provides `kal_process_stop_requested' can do it --- restoring the request's
 * default treatment and delivering it again, or ending with the status the
 * environment records for such a request. Clause 11 entry 26. */
int kal_process_end_as_requested(void);

/* WHAT IS KNOWN OF A PROGRAM THAT HAS BEEN STARTED. Version 0.17.
 *
 * The shape is `kal_node_info's (clause 5.3): the caller sets `self_size' and
 * names in `wanted' the fields it needs; the implementation fills what it can
 * and reports in `present' which, and writes no more of the structure than
 * `self_size' states. Fields may be appended.
 *
 * `id' is the identifier the environment gives the program, an opaque value
 * that MAY BE GIVEN AGAIN to another program once this one has ended and been
 * waited for. `started_ns' is when the program started, on a clock of the
 * environment's choosing that does not repeat, so the pair (id, started_ns)
 * names one program for as long as the environment runs; a caller that keeps an
 * identifier keeps the pair, and compares both. `cpu_ns' is the processor time
 * the program has used, in every context it ran. `ended' is non-zero once the
 * program has ended.
 *
 * MEMORY, APPENDED IN 0.20. `memory_bytes' is the memory the environment
 * charges to the program now, and `memory_peak_bytes' the most it has charged
 * at once. After the program has ended, `memory_bytes' is zero and the peak
 * remains for as long as the caller holds the program's handle, waited for or
 * not --- which is what a C library's `wait4' reports, and why a caller asks
 * after the wait and before `kal_close'. Which memory is charged is the
 * environment's ---
 * what is resident in one, the program's own footprint in another, what it has
 * committed in a third --- and an implementation states which it reports. What
 * holds everywhere is the unit, a byte; that one implementation reports the
 * same measure each time; and that the peak never falls. It is a guard against
 * a program growing without bound, not an account of what it cost.
 *
 * PAGE FAULTS, APPENDED IN 0.23. `faults_minor' is how many times the program
 * touched a page the environment then made present without reading a device,
 * and `faults_major' how many it had to read; one environment counts only the
 * sum, which it reports in `faults_minor' with KAL_PINFO_MAJOR absent from
 * `present'. A loader and a measurement read them before and after a phase:
 * where page faults cost most --- a virtual machine, a first start --- they,
 * and not the processor time, are what a phase of starting a program spends.
 *
 * PROCESSOR TIME AFTER THE END, 0.21. Of a started program that has ended,
 * `cpu_ns' is the processor time it used, and remains, as the peak does, for as
 * long as the caller holds its handle; a C library's `wait4' reports it beside
 * the peak. Every environment keeps it in the record it keeps of the ended
 * program until that record is collected. */
struct kal_program_info {
    kal_u32 self_size;
    kal_u32 present;
    kal_u64 id;
    kal_u64 started_ns;
    kal_u64 cpu_ns;
    kal_u32 ended;
    kal_u32 reserved;
    kal_u64 memory_bytes;        /* 0.20 */
    kal_u64 memory_peak_bytes;   /* 0.20 */
    kal_u64 faults_minor;        /* 0.23 */
    kal_u64 faults_major;        /* 0.23 */
};

/* Positions in `wanted' and `present'. */
#define KAL_PINFO_ID      ((kal_u32)1u << 0)
#define KAL_PINFO_STARTED ((kal_u32)1u << 1)
#define KAL_PINFO_CPU     ((kal_u32)1u << 2)
#define KAL_PINFO_ENDED   ((kal_u32)1u << 3)
#define KAL_PINFO_MEMORY  ((kal_u32)1u << 4)   /* memory_bytes, memory_peak_bytes; 0.20 */
#define KAL_PINFO_FAULTS  ((kal_u32)1u << 5)   /* faults_minor; faults_major where stated; 0.23 */
#define KAL_PINFO_MAJOR   ((kal_u32)1u << 6)   /* faults_major is the environment's own count; 0.23 */
#define KAL_PINFO_ALL     (KAL_PINFO_ID | KAL_PINFO_STARTED | KAL_PINFO_CPU | KAL_PINFO_ENDED \
                           | KAL_PINFO_MEMORY | KAL_PINFO_FAULTS | KAL_PINFO_MAJOR)

/* A handle to THIS program, owned and released by kal_close. It may be
 * asked about with kal_process_info, and is refused by kal_process_wait and by
 * kal_process_terminate with kal_err_invalid: a program does not wait for
 * itself, and ending itself is kal_exit. Version 0.17. */
int kal_process_self(struct kal_process* out);

/* A handle to the program whose identifier is `id', owned and released by
 * kal_close. Version 0.17.
 *
 * A program learns another's identifier from outside this interface --- a
 * client states its own in a message, a file names the program that holds it
 * --- and wants to know whether that program is still there and what it has
 * used. The handle may be asked about with kal_process_info, and is refused by
 * kal_process_wait and kal_process_terminate with kal_err_not_supported: a
 * program the caller did not start is not the caller's to wait for or to end,
 * and on environments where it could be, the caller would be ending a program
 * by a number that may since name another (the reason `started_ns' exists).
 *
 * No such program is kal_err_not_found; one the caller may not ask about is
 * kal_err_permission. An implementation that does not claim
 * KAL_PROCESS_PROP_OPEN_ID reports kal_err_not_supported. Where the environment
 * can hold the program itself --- a handle that keeps its identifier from being
 * given again --- the handle does; where it cannot, the implementation records
 * `started_ns' at the open and reports `ended' set once the identifier names a
 * program that started at another time. */
int kal_process_open_id(kal_u64 id, struct kal_process* out);

/* Fills what is known of a program. Any handle this interface issued may be
 * asked about: one from kal_process_spawn, kal_process_self, or
 * kal_process_open_id. `out->self_size' shall be set by the caller; a size
 * smaller than the fields that precede `id' is kal_err_invalid. */
int kal_process_info(struct kal_process p, kal_u32 wanted, struct kal_program_info* out);

/* Puts THE CALLING program into a unit, on the same terms as `kal_spawn.job':
 * a word of zero forms a new unit and receives its identity, and a word that
 * names one joins it.
 *
 * THE CALLER AND NOT A PROGRAM IT STARTS, WHICH IS THE WHOLE DIFFERENCE, and
 * `kal_spawn.job' alone could not express it.
 *
 * A C library above this interface answers `fork'. The copy then wishes to be
 * the start of a unit BEFORE it replaces itself --- which is what
 * `setpgid(0, 0); exec…' means, and what every shell and every runner with a
 * timeout is written as. Expressed only through the spawn, the unit formed
 * belongs to the program the copy STARTS, whose identity the original never
 * learns, so the original's request to end that unit names one that does not
 * exist.
 *
 * THIS IS NOT THE MUTABLE AMBIENT STATE openkal DECLINES ELSEWHERE. A working
 * directory that can be changed is shared between execution contexts and is
 * refused for that reason. A unit is not shared and not read back: a program
 * states once which unit it belongs to, and the only thing that can be done with
 * the answer afterwards is to end the unit.
 *
 * An implementation that does not claim KAL_PROCESS_PROP_JOB reports
 * kal_err_not_supported and leaves the word as it was. */
int kal_process_job_enter(struct kal_job*);

/* Requests the termination of every program in a unit, including programs
 * started by its members that the caller never held a handle to. That last part
 * is the whole reason a unit exists: a program that starts work in the
 * background leaves nothing for a caller to terminate one at a time. */
int kal_process_job_terminate(struct kal_job);

/* A unit is released with kal_close (KAL_KIND_JOB). RELEASING IT DOES NOT END THE UNIT, and an
 * implementation must take care that it does not: this system's job objects can be asked to end their
 * members when the last handle closes, and one that asked for that would make the release mean
 * something different here from what it means where the unit is a process group and releasing is
 * releasing a number. Terminating is `kal_process_job_terminate' and nothing else is. Version 0.27. */

/* Gives the foreground of the terminal `terminal' to `unit', or, with a null
 * `unit', to the unit the caller belongs to (version 0.26.3, clause 7.20).
 *
 * WHAT A CALLER DOES WHEN THE PROGRAM IT GAVE THE FOREGROUND TO HAS ENDED: it
 * takes the foreground back. Stateless: the implementation keeps nothing between
 * the start and this call, so a caller that never calls it leaves the terminal as
 * a shell that never took it back would.
 *
 * NEVER FROM A PROGRAM THAT IS RUNNING. Given to a unit, it is passed on only
 * where the caller's unit holds it now; taken back (a null `unit'), only where the
 * unit that holds it has no member left --- the program it was given to has
 * ended --- and where the caller's unit holds it already nothing changes.
 * Otherwise this is kal_err_permission and nothing changes: a program in the
 * background of a terminal that took its foreground would take it from the
 * program the person is using. A caller whose unit still has members it wants
 * the foreground back from ends the unit first. A program that has ended counts
 * until the caller has released it (kal_close), where the environment
 * keeps an ended program until it is collected. Both conditions are read from
 * the terminal and the units as they are, so nothing is kept between a start and
 * this call.
 *
 * Where the environment has no foreground --- a terminal every program attached
 * to it may read and write --- the operation succeeds and changes nothing, which
 * is what it promises: the unit may use the terminal. kal_err_invalid where
 * `terminal' is not a terminal. An implementation that does not claim
 * KAL_PROCESS_PROP_FOREGROUND reports kal_err_not_supported. */
int kal_process_job_foreground(struct kal_stream terminal, const struct kal_job* unit);

/* AN OBSERVABLE UNIT (0.24). The unit is declared before any program is
 * started in it. `create' declares the caller's private unit and writes
 * an opaque reference into `reference'; `used' is its byte count. A buffer
 * smaller than the implementation requires is kal_err_no_space and leaves
 * the caller outside a new unit. No terminator is included in the count.
 *
 * The caller declares the unit before starting its external members. A
 * native unit already led by this caller may be adopted; existing members
 * are not excluded from observation.
 *
 * The reference is a value, not a handle: it can be retained and carried to
 * another invocation. Its bytes shall not be interpreted or manufactured by
 * a caller. `open' obtains an observation reference to the original unit;
 * closing it ends nothing. An environment that cannot retain a native unit
 * identity after its last observer is lost shall not report name absence as
 * emptiness: `open' refuses such a reference with kal_err_not_supported
 * (version 0.26), as it does any reference the caller can never observe.
 * Neither a dead leader nor a stale reference proves that the unit's other
 * programs have ended.
 *
 * A job obtained by `open' shall be passed only to `observe' and `close',
 * never to spawn, enter, terminate, limit or another control operation. This
 * is a caller precondition: an environment whose job is a numeric group does
 * not turn that number into a kernel-enforced read-only capability. The C++
 * library above this ABI can enforce the distinction through its observer type.
 * Such an observer conveys no right to control a replacement unit that reused
 * a native identifier. `observe' validates the supplied reference and
 * reports exactly one of the three states. Unsupported observation, identity
 * ambiguity, an inaccessible unit or an expired native reference is UNKNOWN,
 * never EMPTY. A positively empty unit has no remaining active member.
 *
 * WHAT A REFERENCE'S ORIGIN ESTABLISHES (version 0.26, clause 7.18). A
 * reference names the start of the system and the process space it was made
 * in, the space by something the environment gives to no later space. One
 * made under an earlier start is EMPTY: every program of that start has ended.
 * Where the environment withholds a unit's identifier while a member remains,
 * an identifier a program of another birth now holds is EMPTY. One made in
 * another space of this start, and one whose native identity was not kept
 * once its last holder was lost, cannot be observed from here, and waiting
 * does not change that: `open' reports kal_err_not_supported, to this caller
 * always, where UNKNOWN is a condition that may pass. JOB_OBSERVE is claimed
 * only where a reference can be made.
 *
 * The job returned by `create' is the job supplied to the EXISTING spawn:
 * one start, with the declared unit stated by its caller. Before `retire',
 * the caller shall cease all admission into that unit, including its own
 * concurrent spawns. `retire' establishes that no member except the caller
 * remains. `continuation' names the same still-live program that supplied
 * its id and birth through kal_process_info. Where membership can be left,
 * the caller joins that program's unit before observing its former unit. A
 * dead/reused continuation or one outside the native scope the caller can
 * join yields UNKNOWN; no former numeric unit is guessed as a fallback.
 * The continuation conveys no right to terminate or admit into its unit,
 * and moving there does not reopen admission to the retired unit. The caller
 * remains alive and may complete its own bookkeeping afterwards.
 * OCCUPIED and UNKNOWN can be retried. Retirement is idempotent, and after
 * asking to retire the caller shall not admit another program to the unit.
 * A library above this ABI enforces that rule through its owned unit object.
 *
 * These operations neither install a monitor nor reconstruct a registry.
 * The reference is sufficient to validate the environment's own native unit;
 * a retained job holds whatever native reference the environment supplies.
 * An implementation not claiming JOB_OBSERVE reports kal_err_not_supported.
 */
#define KAL_JOB_UNKNOWN  0u
#define KAL_JOB_OCCUPIED 1u
#define KAL_JOB_EMPTY    2u
int kal_process_job_create(struct kal_job* out, char* reference,
                           kal_uintptr capacity, kal_uintptr* used);
int kal_process_job_open(const char* reference, kal_uintptr length,
                         struct kal_job* out);
int kal_process_job_observe(struct kal_job, const char* reference,
                            kal_uintptr length, kal_u32* state);
int kal_process_job_retire(struct kal_job, const char* reference,
                           kal_uintptr length, const struct kal_program_identity* continuation,
                           kal_u32* state);

/* WHAT A UNIT USES. Version 0.20, clause 11 entry 43.
 *
 * The shape is `kal_program_info's: the caller sets `self_size', and the
 * implementation writes no more of the structure than it states. `members' is
 * how many programs the unit has, and `memory_bytes' their charges as
 * `kal_program_info' states them for one program, summed --- or the
 * environment's own count for the unit where it keeps one, which counts what
 * the programs share once rather than once per program. Every program in the
 * unit is counted, including those its members started, since that is what a
 * unit is.
 *
 * NO PEAK. One environment records the most a unit was charged and the others
 * do not, and an implementation that reported one there would have to remember
 * every unit it was asked about. A caller that wants the peak asks at the
 * moments it cares about and keeps the largest answer.
 *
 * An implementation that does not claim KAL_PROCESS_PROP_JOB_USAGE reports
 * kal_err_not_supported. A unit with no program left is kal_err_invalid. */
struct kal_job_usage {
    kal_u32 self_size;
    kal_u32 members;
    kal_u64 memory_bytes;
};
int kal_process_job_usage(struct kal_job, struct kal_job_usage* out);

/* Kinds of limit kal_process_job_limit places. */
#define KAL_JOB_LIMIT_MEMORY ((kal_uintptr)1)   /* `value' in bytes, as kal_job_usage counts */

/* PLACES A LIMIT ON A UNIT. Version 0.20, clause 11 entry 43.
 *
 * When the unit's memory, as `kal_process_job_usage' counts it, exceeds `value',
 * every program in the unit is ended, and `kal_process_wait' reports each with
 * `terminated' set to KAL_TERMINATED_LIMIT. THE WHOLE UNIT, NOT ONE OF ITS
 * PROGRAMS: a unit is a set of programs that end together, and an environment
 * that ended the largest alone would leave the others waiting on it. A `value'
 * of zero removes the limit; a later call replaces an earlier one.
 *
 * TWO WAYS OF HOLDING IT, AND WHICH IS STATED. Where the implementation claims
 * KAL_PROCESS_PROP_JOB_LIMIT_HARD, the environment holds the unit to the limit
 * and it is not exceeded. Where it claims KAL_PROCESS_PROP_JOB_LIMIT_SUPERVISED,
 * the implementation observes the unit's use and ends it when it sees the
 * limit exceeded; the excess is at most what the unit allocates between two
 * observations, and an implementation states the longest interval it observes
 * at. An implementation that claims neither reports kal_err_not_supported; a
 * kind this version does not assign is kal_err_invalid.
 *
 * A program that sets no limit pays nothing for this operation's existence:
 * whatever observes a unit begins with the first limit. */
int kal_process_job_limit(struct kal_job, kal_uintptr kind, kal_u64 value);

#ifdef __cplusplus
}
#endif
#endif /* OPENKAL_PROCESS_H */
