# Changes

What each version of the specification added or changed, newest first. A version that breaks
consumers has a migration note in [`migration/`](migration/).

## Version 0.27.0

The surface converges (entry 72): one release (`kal_close`, over `struct kal_handle` and its kind),
one interface-properties enquiry (`kal_props`), one stream view (`kal_stream_of`), one transport
(`openkal.conn`, its shape chosen when opened, replacing `openkal.net` and `openkal.channel`), and a
file with no name (`KAL_OPEN_ANONYMOUS`, clause 7.23). `openkal.datagram` stays its own interface;
`kal_process_channel` is renamed `kal_process_pipe` (and `KAL_PROCESS_PROP_CHANNEL`
`KAL_PROCESS_PROP_PIPE`), because "channel" came to mean a connection's message shape. A stream received on
a connection is `KAL_KIND_STREAM_OWNED`. 43 names are removed and 14 added (175 to 146). See
[`model.md`](model.md), [`migration/0.27.md`](migration/0.27.md) and the design
`.agents/docs/2026-12-13-openkal-0.27-convergence-design.md`.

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

## Version 0.26.1
A preference about cost that a start does not state is inherited through the
environment the caller gives: a caller that passes its own environment on passes
its preference with it, and one that composes an environment gives the program
that environment with no preference written beside it (clause 7.17, entry 66). Three implementations wrote
their own process's preference into every start and removed a variable of that
name the caller gave; they now leave the environment of such a start as it was
given. No declaration changes. The suite observes a start that composes its
environment.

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

## Version 0.24: observable process units
OpenKal 0.24 declares a private process unit before its external members start.
The existing spawn record admits members to it. An opaque observation reference
reports `occupied`, positively established `empty`, or `unknown`; a dead leader
or a missing native name does not establish emptiness. Retirement closes
admission and permits a helper to finish its bookkeeping after the unit's
external members have ended. The caller requirements are stated in
[SPEC clause 7.18](SPEC.md#718-observable-process-units) and `openkal/process.h`.
