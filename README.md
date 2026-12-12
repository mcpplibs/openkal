# openkal

openkal is a portable kernel application binary interface: what a program receives from a kernel --
streams, files, memory, processes, time, connections to other programs -- stated once, implemented on each
system. This repository holds the normative specification, the declarations in the two forms it
distributes them in, and the suite an implementation runs against itself.

| | |
| --- | --- |
| [`SPEC.md`](SPEC.md) | the specification (normative) |
| [`SURFACE.txt`](SURFACE.txt) | every name an implementation exports, by interface (normative) |
| [`include/`](include/), [`src/`](src/) | the declarations: C headers, and C++ modules over them |
| [`tests/cts/`](tests/cts/) | the conformance suite |
| [`docs/model.md`](docs/model.md) | **the model in one page**: resources, handles and kinds, the general operations, which transport for which need |
| [`docs/`](docs/) | [changes](docs/CHANGES.md), [migration notes](docs/migration/), [what a consumer may assume](docs/consumers.md), [conformance](docs/conformance.md), [the kit](docs/kit.md) |

## The interfaces

Declarations, and no definitions: every function is supplied by an implementation package.

| Module | Interface | Class |
| --- | --- | --- |
| `openkal.types` | machine word, error values, a handle of any kind, an endpoint | -- |
| `openkal.version` | what the implementation provides: version, interfaces, their properties | every |
| `openkal.abort` | termination | core |
| `openkal.stream` | byte streams, and the stream of any resource | core |
| `openkal.memory` | allocation, and the environment's granularity | core |
| `openkal.env` | the parameters a program receives at inception | optional |
| `openkal.time` | monotonic and wall time | optional |
| `openkal.fs` | directories and files, relative throughout; a file with no name | optional |
| `openkal.process` | starting a program, its unit, waiting for it | optional |
| `openkal.task` | execution contexts, and the primitive they are built upon | optional |
| `openkal.random` | unpredictable bytes | optional |
| `openkal.exec` | memory a program may execute | optional |
| `openkal.terminal` | an interactive stream's treatment of what is typed | optional |
| `openkal.conn` | a connection to another program -- bytes, messages, handles -- as a pair, at a name in a directory, at an address | optional |
| `openkal.datagram` | a message with a boundary, sent without a connection | optional |
| `openkal.space` | an address space, and a context executing in one | optional |
| `openkal.timeout` | a bound upon operations that would otherwise wait | optional |
| `openkal.map` | a part of a file in the address space | optional |
| `openkal.region` | a range reserved and backed as it is used | optional |
| `openkal.prof` | what a program states about its own work to a measurement | optional |
| `openkal.debug` | the name of an address in a program's own code | optional |
| `openkal.secret` | a secret the environment keeps for the user | optional |

An implementation provides an interface in whole or not at all (clause 3); a consumer learns which
from the linker, from `kal_interfaces`, or before building from the package's
`provides-interfaces`. A property that varies within an interface is answered by `kal_props`.

### The shape of the surface

The verbs are general and a resource's kind is a value, not another set of functions
([`docs/model.md`](docs/model.md) has every word and which call answers which need):

- **One handle form, one release.** `struct kal_handle { kind, h }` names a handle of any kind;
  `kal_close` releases any owned handle. Each interface keeps its own handle type in its signatures.
- **One transport.** A connection's shape is chosen when it is opened -- a stream (bytes as written, any
  peer), a stream with handles beside its bytes (a foreign protocol's convention), messages (openkal's
  own, with or without handles) -- and it reaches its peer as a pair, at a name in a
  directory, or at an address. Sending and receiving are the same operations for every shape.
- **One stream view.** `kal_stream_of` gives the stream of a file or a stream-shaped connection.
- **Memory to share is a file with no name** (`KAL_OPEN_ANONYMOUS`), mapped with `openkal.map`.

Only what means the same for every resource is merged (clause 3.4): a file is positioned and a
connection is half-closed, a datagram has no connection, so files, connections and datagrams remain three
interfaces; a pipe (`kal_process_pipe`), a pair of streams made to cross a start, is `openkal.process`'s.

### Two forms, one statement

The contract is a C ABI; its canonical consumer, a C library ported onto openkal, is a C translation
unit. The header is the statement and includes nothing, so that a freestanding target can use it. Each
module includes its header in the global module fragment and exports the names, adding what C++ can
check: frozen layouts asserted, capability words as types that do not mix. `SURFACE.txt` is compared
against both (`tools/check-declarations.sh`, and `tests/cts/src/declarations.c`).

## How a program uses openkal

A program depends on the contract and selects an implementation per target.

```toml
[dependencies]
openkal = "0.27.0"

[target.'cfg(os = "linux")'.dependencies]
openkal-linux = "0.28.0"

[target.'cfg(os = "macos")'.dependencies]
openkal-macos = "0.25.0"

[target.'cfg(windows)'.dependencies]
openkal-windows = "0.24.0"
```

```cpp
import openkal.stream;

int main() {
    const char greeting[] = "hello\n";
    kal::write(kal::out(), greeting, sizeof(greeting) - 1);
}
```

The source names no implementation; changing it is one line of the manifest. What a program built
this way may and may not assume -- the layers above (`openkal-musl`, the C++ runtime, the image
loader) and the four rules that bind packages -- is [`docs/consumers.md`](docs/consumers.md).

## How an implementation is written

An implementation provides definitions and no modules: the interface belongs to this package.

| | |
| --- | --- |
| [`openkal-linux`](https://github.com/mcpplibs/openkal-linux) | on the kernel's own system-call interface |
| [`openkal-macos`](https://github.com/mcpplibs/openkal-macos) | on the kernel's own calls |
| [`openkal-windows`](https://github.com/mcpplibs/openkal-windows) | on Win32 and the object manager, using no C runtime symbol |

Clause 4 states how the declarations are organised, clause 6 how an interface's absence is expressed,
clause 7 what an implementation must satisfy.

## Conformance

`tools/check-surface.sh` compares an implementation's exported names with `SURFACE.txt`, and derives the
`provides-interfaces` its manifest carries. `tests/cts/` is the program an implementation runs against
itself, one feature per interface, reporting what held, what did not, and what was not observed:

```bash
bash /path/to/openkal/tools/run-conformance.sh openkal-linux . full
```

Details: [`docs/conformance.md`](docs/conformance.md).

## Versions

Each interface is versioned independently and a revision only adds (clause 8). A version that breaks
consumers -- 0.27, which converged the surface -- comes with a design, a migration note and a
machine-readable table of what replaced what ([`docs/migration/`](docs/migration/)). The history is
[`docs/CHANGES.md`](docs/CHANGES.md).

## What is built, and by what

| | Linux | macOS | Windows |
| --- | --- | --- | --- |
| gcc | ✓ | -- | ✓ (PE, GNU CRT) |
| llvm | ✓ | ✓ | ✓ (MSVC ABI) |
| msvc | -- | -- | ✓ |

## openkal-kit

`kit/` (`mcpplibs/openkal-kit`) composes facilities from these interfaces in C++ modules under
`kal::kit`; it exports no `kal_` name and is not part of the specification, so it may evolve.
See [`docs/kit.md`](docs/kit.md).

## License

Apache-2.0.
