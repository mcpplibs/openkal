# The model in one page

What every name of openkal 0.27 belongs to, and which call answers which need. Normative text is
[`SPEC.md`](../SPEC.md); the names are [`SURFACE.txt`](../SURFACE.txt). Read this first, then the clause it
points at.

## Resources, handles, kinds

A program holds **resources** through **handles**: one machine word, opaque, meaningful only to the
implementation that issued it (clause 7.2). Each interface has its own handle type (`struct kal_file`,
`struct kal_conn`, ...) and its signatures use it, so a file cannot be passed where a connection is meant.

Where a handle's type is not known in advance -- a release, a handle carried on a connection, a stream asked
of it -- it is a **`struct kal_handle { kind, h }`**: the word with its **kind**, a value.

| kind | the resource | owned? | released by |
| --- | --- | --- | --- |
| `KAL_KIND_STREAM` | a stream the program was given (standard streams, a file's or a connection's stream) | borrowed | nothing |
| `KAL_KIND_STREAM_OWNED` | a stream the program owns: an end of a pipe, a stream received on a connection | owned | `kal_close` |
| `KAL_KIND_DIR`, `KAL_KIND_FILE` | a directory, an open file (`openkal.fs`) | owned | `kal_close` |
| `KAL_KIND_CONN`, `KAL_KIND_LISTENER` | a connection and a listener for connections (`openkal.conn`) | owned | `kal_close` |
| `KAL_KIND_PROCESS`, `KAL_KIND_JOB` | a started program and a unit (`openkal.process`) | owned | `kal_close` |
| `KAL_KIND_SECRET` | the store of secrets (`openkal.secret`) | owned | `kal_close` |
| `KAL_KIND_DATAGRAM` | a datagram endpoint (`openkal.datagram`) | owned | `kal_close` |

In C++, each interface's module releases its own type (`kal::fs::close(f)`, `kal::conn::close(c)`,
`kal::process::close(p)`, `kal::process::close_pipe(s)`), and `kal::kind::*` names the kinds.

## The general operations

Four operations apply to every interface or every resource. There is no per-interface copy of any of them.

| operation | what it does | instead of (before 0.27) |
| --- | --- | --- |
| `kal_close(handle)` | releases the caller's reference; never ends the resource | `kal_<iface>_close` |
| `kal_stream_of(handle)` | the stream a file or a stream-shaped connection is read and written through | `kal_fs_stream`, `kal_net_stream`, `kal_channel_stream` |
| `kal_props(KAL_IFACE_X)` | how the implementation behaves within interface X; zero if X is not provided | `kal_<iface>_props()` |
| `kal_interfaces()` | which interfaces the implementation provides | -- |

A property of one *resource* (not of the implementation) is asked of the resource: `kal_stream_props(s)`,
`kal_terminal_props(s)`, `kal_fs_props(dir)`.

## Moving bytes between programs

Four transports, each for one need. They are not interchangeable, and the words are not synonyms.

| word | what it is | interface | when |
| --- | --- | --- | --- |
| **stream** | bytes in order; read and write | `openkal.stream` | any resource that is read and written: a file, a connection, a pipe's end, the standard streams |
| **pipe** | a pair of streams made to cross a start (`kal_process_pipe`) | `openkal.process` | the input or output of a program this one starts |
| **connection** (`conn`) | two connected ends, between programs or within one; its **shape** chosen when it is opened | `openkal.conn` | talking to another program, or between two parts of this one |
| **datagram** | one message with a boundary, sent without a connection | `openkal.datagram` | an address and a port, no connection |

A connection's shape decides what one send delivers:

| shape | one send delivers | the peer | reached |
| --- | --- | --- | --- |
| `0` | bytes; boundaries are the protocol's | any program | at an address and a port, at a name in a directory, as a pair |
| `KAL_CONN_HANDLES` | bytes, with handles beside them | a program speaking a protocol the environment's programs define (a display server's, a service's) | at a name in a directory |
| `KAL_CONN_MESSAGE` | one message, received whole | an openkal program | as a pair, at a name, by a started program given one end |
| `KAL_CONN_MESSAGE \| KAL_CONN_HANDLES` | one message with handles | an openkal program | as above |

**Where** a connection reaches is a `struct kal_place`: a name in a directory (`dir`, `name`, `len`) or an
endpoint (an address and a port), exactly one of them. A **pair** (`kal_conn_pair`) reaches nothing
outside: both ends are the caller's, and one may be given to a program it starts (`kal_stream_of` of the
end in `kal_spawn_streams`; the started program calls `kal_conn_adopt`).

| to do this | call |
| --- | --- |
| open a TCP connection | `kal_conn_open(0, &place_with_endpoint, &c)` |
| serve on a local name | `kal_conn_listen(shape, &place_with_name, &lis)`, then `kal_conn_accept` |
| talk to a program you start, with handles | `kal_conn_pair(KAL_CONN_MESSAGE \| KAL_CONN_HANDLES, &a, &b)`; give `b` |
| speak a foreign protocol that passes descriptors (Wayland) | `kal_conn_open(KAL_CONN_HANDLES, &place_with_name, &c)` |
| read or write a stream-shaped connection | `kal_stream_read(kal_stream_of(h), ...)`, or `kal_conn_send` / `kal_conn_recv` |
| bound a wait | `openkal.timeout` on the stream, `kal_timeout_accept` on a listener |
| end one direction | `kal_conn_shutdown` (where `KAL_CONN_PROP_HALFCLOSE`) |

A message carries streams, directories, files and message-shaped connections (a stream-shaped connection travels as
its stream, taken back with `kal_conn_adopt`). A handle carried keeps its kind on a message connection, except a
stream, which arrives as `KAL_KIND_STREAM_OWNED` (the receiver owns it). On a stream with handles the environment conveys no kind,
so a handle arrives as `KAL_KIND_FILE`. Every handle received is the receiver's to release.

## Memory one program hands another

A **file with no name**: `kal_fs_open(base, NULL, 0, KAL_OPEN_ANONYMOUS | KAL_OPEN_READ | KAL_OPEN_WRITE, &f)`,
`kal_fs_truncate(f, size)` once, `kal_map_file(f, 0, size, KAL_MAP_SHARED | KAL_MAP_WRITE, &p)`, and carry
`f` on a connection with handles. Its use is mapping; where the environment's object is reached by mapping only,
reading and writing it fail, and its length is given once (clause 7.23).

## What varies

| question | answered by | when |
| --- | --- | --- |
| may this program be built against this implementation? | the package's `provides-interfaces` | dependency resolution |
| is an interface provided? | an undefined symbol; `kal_interfaces()` | link time; run time |
| how does a provided interface behave? | `kal_props(KAL_IFACE_X)` | run |
| how does this resource behave? | `kal_stream_props`, `kal_terminal_props`, `kal_fs_props` | run |

A shape or place the implementation does not provide is `kal_err_not_supported`, and its property is
clear; a position that reads zero is always the weaker claim (clause 6.2).

## Words that are not used

| word | what it meant | now |
| --- | --- | --- |
| channel | `openkal.channel`, 0.26.3 to 0.26.4; `kal_process_channel` before 0.27 | a message-shaped connection; a pipe |
| link | in openkal, only a file-system link (`kal_fs_link_create`, `kal_fs_hard_link`) | a connection is `conn` |
| carried (`kal_carried`, `KAL_CARRY_*`) | a handle on a channel | `struct kal_handle`, `KAL_KIND_*` |

What replaced every removed name: [`migration/0.27.md`](migration/0.27.md),
[`migration/0.27.toml`](migration/0.27.toml).
