# What a program built on openkal may assume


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
