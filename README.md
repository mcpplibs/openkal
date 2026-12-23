> [!WARNING]
> This repository has moved to [openkal-org/openkal](https://github.com/openkal-org/openkal), where it is maintained; this one gets no new releases.

# openkal

openkal is a portable kernel application binary interface. This repository
contains the normative specification, the declarations in both of the forms it
distributes them in, and the suite an implementation runs against itself.

The specification is [`SPEC.md`](SPEC.md).

## What this package contains

Declarations, and no definitions. Every function declared here is supplied by an
implementation package; building this package alone produces a library with
undefined references, which is the intended outcome.

| Module | Header | Interface | Class |
| --- | --- | --- | --- |
| `openkal.types` | `openkal/types.h` | machine word, error values, endpoint | — |
| `openkal.version` | `openkal/version.h` | what the implementation says about itself | every |
| `openkal.abort` | `openkal/abort.h` | termination | core |
| `openkal.stream` | `openkal/stream.h` | byte streams | core |
| `openkal.memory` | `openkal/memory.h` | allocation, and the environment's granularity | core |
| `openkal.env` | `openkal/env.h` | the parameters a program receives at inception | optional |
| `openkal.time` | `openkal/time.h` | monotonic and wall time sources | optional |
| `openkal.fs` | `openkal/fs.h` | directories and open files, relative throughout | optional |
| `openkal.process` | `openkal/process.h` | starting a program and waiting for it | optional |
| `openkal.task` | `openkal/task.h` | execution contexts, and the primitive they are built upon | optional |
| `openkal.random` | `openkal/random.h` | a source of unpredictable bytes | optional |
| `openkal.exec` | `openkal/exec.h` | a region of the address space a program may execute | optional |
| `openkal.terminal` | `openkal/terminal.h` | an interactive stream's treatment of what is typed | optional |
| `openkal.net` | `openkal/net.h` | a connection, and a listener for connections | optional |
| `openkal.datagram` | `openkal/datagram.h` | a message with a boundary | optional |
| `openkal.space` | `openkal/space.h` | an address space, and a context executing in one | optional |
| `openkal.timeout` | `openkal/timeout.h` | a bound upon operations that would otherwise wait | optional |
| `openkal.map` | `openkal/map.h` | a part of a file's contents in the address space | optional |
| `openkal.region` | `openkal/region.h` | a range reserved and backed as it is used | optional |
| `openkal.prof` | `openkal/prof.h` | what a program states about its own work to a measurement | optional |
| `openkal.debug` | `openkal/debug.h` | the name of an address in a program's own code | optional |
| `openkal.secret` | `openkal/secret.h` | a secret the environment keeps for the user the program runs as | optional |
| `openkal.channel` | `openkal/channel.h` | a pair of endpoints that carries messages of bytes and handles | optional |

**There were three classes and there are two.** Version 0.8 named a middle
one — *standard*, "an interface an implementation hosting a C library provides"
— and it was false: an implementation for a machine with firmware and no
operating system provides none of `openkal.fs`, `openkal.process` or
`openkal.task`, and a C library is hosted above it. Clause 6.1 makes an
interface's absence a fact a consumer learns from the linker; no class was
needed to predict it, and the prediction was wrong.

`openkal.version` is in the table and is not an interface: it provides no
resource, and every conforming implementation exports its two operations so that
a consumer with no linker to ask can ask before it calls.

### One statement of the declarations, two ways to reach it

The contract is a C application binary interface, and a C translation unit has
no `import`. The canonical consumer of this contract — a C library ported onto
openkal — *is* a C translation unit, so the declarations are distributed in both
forms.

The header is the statement. The module includes it in its global module
fragment and exports the names, so a consumer that imports and a consumer that
includes obtain the same entities rather than two declarations that agree today.
What the module adds is not a second declaration: it is what C++ can check and C
cannot — the layouts clause 5.3 freezes are asserted there, and the capability
words become types that cannot be mixed.

`SURFACE.txt` is normative, and both forms are compared against it:

| | |
| --- | --- |
| `tools/check-declarations.sh` | compiles a translation unit naming every entity, with `-nostdinc` — because the consumer the header exists for is compiled that way |
| a test in each implementation | the same list, reached through `import openkal.*` |
| `tests/cts/src/declarations.c` | the same list again, compiled by every toolchain that builds the suite |

The header includes nothing. openkal must be usable on a freestanding target,
and a consumer compiled with `-nostdinc` has nothing to include.

## Observable process units

OpenKal 0.24 declares a private process unit before its external members start.
The existing spawn record admits members to it. An opaque observation reference
reports `occupied`, positively established `empty`, or `unknown`; a dead leader
or a missing native name does not establish emptiness. Retirement closes
admission and permits a helper to finish its bookkeeping after the unit's
external members have ended. The caller requirements are stated in
[SPEC clause 7.18](SPEC.md#718-observable-process-units) and `openkal/process.h`.

## Version 0.25

A file may be given a second name with `kal_fs_hard_link`, answered per volume by
`KAL_FS_PROP_HARD_LINKS` (clause 11 entry 59). The word `kal_process_stop_requested`
returns counts the requests to end that reach the program, so that each one is
observed (entry 60). The conformance suite reports to a test runner by the mtest
protocol, and checks that an implementation's manifest, `kal_interfaces()` and its
exported names state the same interfaces.

0.25.2 changes no clause. The suite reaches every name of the surface without
requiring it, so a link that discards unreached definitions keeps the surface
it compares (entry 63), and reports each interface's measured cost as a `bench`
case beside its `cts` case. The tests of this repository are written with mtest
0.8.5 in its layout (`mtest.toml`): `tests/unit` and `tests/e2e` hold the
version, the headers through the tools, the 32-bit layout and substitution
(`mtest run --set full`), `tests/cts` is the suite, and openkal-kit's tests use
the mtest library; each CI run reports them together.

0.25.3 changes no clause. The suite is an mtest project of its own
(`tests/cts/mtest.toml`): an engine that runs it keeps the run in
`tests/cts/.mtest` and starts its program from there, as under 0.25.1. Under
0.25.2 the engine took the repository's project above it, so the run was kept
in the repository's store, and a program handed to a runner (`node` on the Web)
was named relative to the wrong directory.

## Version 0.26

A start is bounded by the environment alone: an implementation keeps no bound of
its own upon the number or size of the arguments and variables it is given, and
the environment's refusal for size is `kal_err_no_space` (clause 7.6, entry 64).
A unit's reference names the start of the system and the process space it was
made in. A reference from an earlier start, and an identifier since given to a
program of another birth, are `empty`; a reference from another space is refused
by `kal_process_job_open` with `kal_err_not_supported`, an answer that does not
change by waiting; and `KAL_PROCESS_PROP_JOB_OBSERVE` is claimed only where a
reference can be made (clause 7.18, entry 65). No declaration changes. Both are
requirements upon every implementation, so the minor version advances (clause
8), and the suite observes each.

## Version 0.26.1

A preference about cost that a start does not state is inherited through the
environment the caller gives: a caller that passes its own environment on passes
its preference with it, and one that composes an environment gives the program
that environment with no preference written beside it (clause 7.17, entry 66). Three implementations wrote
their own process's preference into every start and removed a variable of that
name the caller gave; they now leave the environment of such a start as it was
given. No declaration changes. The suite observes a start that composes its
environment.

## Version 0.26.2

A program may keep a secret --- a token, a password, a key --- in the store the
environment keeps for its user: `openkal.secret` opens the store, puts, gets and
removes a secret under a name of two parts (a service and an account), and never
waits for a person: a store that is locked, has nowhere yet to keep a secret, or
would ask the user is `kal_err_again`, and one the session does not have is
`kal_err_not_found` (clause 11, entry 67). A secret is the user's, not the
program's: a later build of the program, and an image under a newer loader, read
it. The interface is optional and a patch addition: an implementation of 0.26.1
that does not provide it conforms unchanged, and an image that imports it weakly
runs under a loader without it. openkal-linux (the Secret Service),
openkal-macos (the keychain, through the system's own tool) and openkal-windows
(Credential Manager) provide it; the suite's `secret` feature examines it, and
writes into a store only when `OPENKAL_CONFORMANCE_SECRET=1`.

## Version 0.26.4

A mode position of the stream a program writes, `KAL_TERM_PASS_OUTPUT`: set, what is
written reaches the display as it was written --- a line feed is not made a carriage
return and a line feed (entry 71). A program that relays another terminal, as a
session relays the terminal its command runs on, cannot be written without it: a
program drawing the whole screen moves the cursor down with a lone line feed. A
position is what clause 8 lets a patch add: zero is the weaker claim, so an
implementation of 0.26.3 reads it as clear and conforms unchanged. openkal-linux and
openkal-macos answer it (output processing off); openkal-windows answers it where the
console interprets sequences (`DISABLE_NEWLINE_AUTO_RETURN`).

## Version 0.26.3

Two things a runner, a shell and a supervisor need of a started program and its
unit. `KAL_SPAWN_FOREGROUND` gives the started program's unit the foreground of
its terminal before it runs, and `kal_process_job_foreground` takes it back: a
program run in a unit of its own --- to be ended whole after a deadline --- is no
longer stopped the first time it reads the terminal (clause 7.20, entry 68).
`KAL_SPAWN_NO_TERMINAL` starts a program without a controlling terminal, so a
question it would ask a person fails at once instead of waiting where nobody
answers (clause 7.21, entry 69). Both are optional properties of
`openkal.process` (`KAL_PROCESS_PROP_FOREGROUND`, `KAL_PROCESS_PROP_NO_TERMINAL`);
an implementation that does not claim them refuses the flags and starts nothing, so
this is a patch release (clause 8): an implementation of 0.26.2 conforms unchanged.

A third addition is the optional interface `openkal.channel` and the property
`KAL_PROCESS_PROP_UNIT_HELD` (clause 7.22, entry 70, which settles entry 9). A
channel is a pair of endpoints that carries messages, each of bytes and of the
handles sent with them --- a stream, a directory, a file, another channel ---
received whole or not at all. It reaches a started program where a stream goes
(`kal_channel_stream`), and the started program takes it back (`kal_channel_adopt`);
every further grant is a message on it, so the start does not grow. A program
that started neither reaches the other at a name in a directory both hold
(`kal_channel_listen_at`, `kal_channel_accept`, `kal_channel_connect_at`, the
rendezvous of entry 27 for a channel), so a service is reached by whoever holds
its directory. The property
says whether a unit holds its members, so that whoever runs programs on another's
behalf knows whether a unit's reference can be relied upon. An interface and a
property an implementation may decline are what clause 8 lets a patch add.
The suite observes the operation under its `foreground` feature, named for an
implementation that provides it.
openkal-linux, openkal-macos and openkal-windows claim both; on Windows, whose
console has no foreground, the first holds without an act.

## How a program uses openkal

A program declares two dependencies. The first fixes the version of the contract
it is written against; the second selects an implementation and is ordinarily
conditional on the target.

```toml
[dependencies]
openkal = "0.26.4"

[target.'cfg(os = "linux")'.dependencies]
openkal-linux = "0.27.6"

[target.'cfg(os = "macos")'.dependencies]
openkal-macos = "0.24.5"

[target.'cfg(windows)'.dependencies]
openkal-windows = "0.23.6"
```

The program imports the interface and names no implementation.

```cpp
import openkal.stream;

int main() {
    const char greeting[] = "hello\n";
    kal::write(kal::out(), greeting, sizeof(greeting) - 1);
    return 0;
}
```

Changing the implementation is a change to one line of the manifest. The source
does not change, and this property is the reason the specification exists.

## What a program built on openkal may assume

A build that selects openkal resolves several layers, and each guarantees only
its own. The layer names are those of the build tool (`mcpp`, *The Target Side*).

| Layer | Supplied by | Guarantees | Does not guarantee |
| --- | --- | --- | --- |
| `kernel-abi = openkal` | this specification and one implementation per target | the behaviour of every `kal_*` operation is independent of the platform; a missing interface is a link failure; a varying property is answered by an enquiry | which C library is present; whether a platform SDK is available; that the rest of the program is portable |
| `c-abi = musl` | `openkal-musl` | a POSIX-shaped C environment built on `kal_*`; what it cannot provide it refuses and lists | the platform's own C runtime headers (`io.h`, `TargetConditionals.h`); facilities openkal does not define (`epoll`, signal handlers) |
| `c++-abi = libc++` | `openkal-llvm-runtime` | a C++ runtime configured for that C library | |
| build tool | `mcpp` | a layer supplied by the dependency graph is supplied wholly by it: the host's headers and libraries are not searched | whether a package's source compiles against that C library |
| image (`<arch>-openkal`, clause 12) | `openkal-image`'s loader, holding one implementation | the same bytes run in every environment of the architecture that has a loader; a required interface the implementation lacks is refused at load and named | a platform format, signature or installer (a program carrying the image as a native executable provides those) |

Four rules follow, and they bind packages rather than this specification.

1. **openkal is not openkal-musl.** The headers of this package include nothing
   and conflict with no platform header. A package that fails to find
   `winsock2.h` or `TargetConditionals.h` has met the C library layer, and
   adapts on `cfg(c-abi = "musl")`, not on `kernel-abi`.
2. **A platform dependency is permitted and is the package's own.** A package
   may call a platform's system interfaces, provided the headers and libraries
   it needs come from the dependency graph (a feature-scoped dependency) and are
   not visible to its consumers. openkal is responsible only for what crosses
   `kal_*`.
3. **One C runtime and one C++ runtime per image.** A platform dependency means
   the platform's system interfaces, across which only handles and values pass.
   It does not include a static library compiled against the platform's C
   runtime, nor passing an object that runtime owns (`FILE*`, memory released by
   the other runtime, `errno`) across the boundary. A context created by a
   platform library rather than by `kal_task_start` has no C library state, and
   code reached from such a context shall not rely on it.
4. **Each macro answers one question, and source does not identify the
   implementation.** Three families state three different facts. The kernel
   interface is stated by `__openkal__`, defined wherever the resolved
   `kernel-abi` is openkal; it says that `kal_*` may be called and says nothing
   about which implementation supplies it, because every implementation supplies
   the same operations. The C environment is stated by the C library layer
   (`__unix__`, `_WIN32`); the system is stated by the target triple
   (`__linux__`, `__APPLE__`).

   `__openkal__` may gate a call to a `kal_*` operation. It shall not be used to
   select a header, to infer whether `_WIN32` is true, or to tell one target from
   another: a difference in headers is adapted to on `c-abi`, and a difference in
   facilities (for example, the absence of `epoll`) by a feature of the package
   or, where a manifest must select it, on
   `cfg(all(kernel-abi = "openkal", c-abi = "musl"))`. Both are decided when
   dependencies are resolved, not when the source is compiled.

   A package that must work with and without openkal reaches the same decision
   with `__has_include(<openkal/version.h>)`: this package declares and does not
   define, so the header is present exactly when the declarations are.

## How an implementation is written

An implementation provides definitions and no modules. It reaches the
declarations it is defining and exports nothing: the interface belongs to this
package.

| | |
| --- | --- |
| [`openkal-linux`](https://github.com/mcpplibs/openkal-linux) | on the kernel's own system-call interface |
| [`openkal-macos`](https://github.com/mcpplibs/openkal-macos) | on the kernel's own calls, and two names no C library defines |
| [`openkal-windows`](https://github.com/mcpplibs/openkal-windows) | on Win32 and the object manager beneath it, using no C runtime symbol |

Clause 4 states how the declarations are organised, clause 6 states how the
absence of an interface is expressed, and clause 7 states the requirements an
implementation must satisfy.

## Conformance

Clause 9 has two halves, and both are here.

**The artefact.** `tools/check-surface.sh` compares an implementation's exported
names against `SURFACE.txt`. It detects the one freedom an implementation retains
after the language has removed the others: the addition of names.

**Which interfaces an implementation provides, derived rather than declared.**
`tools/check-surface.sh --interfaces` prints the interfaces the artefact exports
whole; `--toml` prints them as the array a package manifest carries:

```bash
bash tools/check-surface.sh --toml SURFACE.txt $(find target -name '*.o')
```

```toml
provides-interfaces = [
    "openkal.abort",
    "openkal.stream",
    "openkal.memory",
]
```

It is a mode of the surface comparison rather than a second script because it is
that comparison stopped one step earlier: clause 9 already walks `SURFACE.txt`
group by group and decides, for each, whether the artefact exports it whole, in
part, or not at all. A second derivation of the same walk would go stale the
first time a group was added.

A package's `provides-interfaces` is therefore generated from the artefact and
not written by hand. A declaration derived from the thing it describes cannot
disagree with it, and an implementation that gains an interface cannot forget to
say so. A group exported in part is not listed: an interface is provided in whole
or not at all (clause 3), so half of one is not a smaller claim but a different
and false one.

A build tool reads that array at dependency resolution, against the
`requires-interfaces` a consumer states in its own package, and refuses a
combination before anything is compiled. That is the first of the three times
clause 6.2 tabulates, and the earliest at which the question can be answered —
source that asks the same question with `#ifdef` asks it during preprocessing,
which is earlier than any answer exists.

**The behaviour.** [`tests/cts/`](tests/cts/) is a program an implementation
runs against itself — 193 observations across fifteen interfaces, in four kinds:
behaviour, ABI, stability and cost.

```bash
# from an implementation's working tree
bash /path/to/openkal/tools/run-conformance.sh openkal-linux . full
```

It is composable, because openkal is: an implementation provides an interface in
whole or not at all, so each interface is a feature and a run reports on what was
selected. It reports three counts, and the third is the one to read —
`190 held, 0 did not hold, 3 not observed` — because a suite that reported only
the first two cannot distinguish an interface that behaved from one it never
examined.

It depends on openkal and the language. There is no `import std`: the suite must
run against an implementation in a program that carries no other runtime, and a
suite resting on facilities that implementation may be the only supplier of would
be reporting on itself.

## What is built, and by what

Three compiler families across three systems, because a contract that holds only
under the compiler its author used is a description of that compiler.

| | Linux | macOS | Windows |
| --- | --- | --- | --- |
| gcc | ✓ | — | ✓ (PE, GNU CRT) |
| llvm | ✓ | ✓ | ✓ (MSVC ABI) |
| msvc | — | — | ✓ |

## License

Apache-2.0.

## openkal-kit

`kit/` holds facilities composed from the interfaces this specification defines.
It is a separate package, `mcpplibs/openkal-kit`, and it is **not** part of the
specification.

The specification admits an interface only when it is a minimal capability every
kernel has and cannot be composed from the interfaces already present. That rule
is what keeps openkal implementable on a machine with firmware and nothing else,
and it leaves a gap: a program that wants to carry bytes between two of its own
contexts, or to turn `"127.0.0.1:8080"` into an endpoint, has an answer in POSIX
and no answer here — because both are composed rather than primitive.

That gap was being filled by the port layer. There is one port layer today and
what it composes is POSIX, so a native openkal program either wrote the
composition again or took a whole C library. The kit is where the composition is
written once.

**The contract form is what makes the two unmistakable.** Clause 10 states that
openkal's contract is a C application binary interface. The kit deliberately is
not one: it is C++ modules in `namespace kal::kit`, and it exports no name
beginning with `kal_`. Measured on its objects: the defined names are C++ mangled
module initialisers such as `_ZGIW7openkalW3kitW7channel`, and the operations are
inline and emitted into consumers rather than exported at all. So
`tools/check-surface.sh --complete` does not read a program that links the kit as
an implementation which has added names — the rule that checker enforces is about
the C surface, and the kit has none.

So "is this normative" is answered by the shape of what is exported rather than
by a sentence saying it is not. A sentence can be overlooked; a mangled name
cannot become a C symbol.

The consequence is the one that matters. Clause 8 forbids the specification from
altering a declaration it has published, which is what makes openkal safe to
depend upon and what makes it the wrong place for a facility still finding its
shape. **The kit may evolve.**
