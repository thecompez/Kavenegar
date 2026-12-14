# Native consumer contract (MOD-015–030)

This separate 2.0.0 development candidate implements the native-first design
requested by the owner. The previously accepted 1.0.0 branch
`modernize/cpp26-sdk` remains unchanged. This branch does not replace that
consumer contract or claim compatibility with its binaries.

| Mode | Entry point | Target |
|---|---|---|
| Native import | `import kavenegar.sdk;` | `Kavenegar::Sdk` |
| Multi-TU native imports | same-module types across translation units | `Kavenegar::Sdk` |

Both supported candidate modes require C++26 native reflection, matching producer toolchain,
CMake 4.4+ and Ninja module scanning. Import-only headers were tested in run 49383633171: GCC/CMake failed to discover the imported BMI through the header. They were removed rather than advertising a broken interface. Independently textual C++26 consumers remain on the old branch. Native installed consumers require fresh verification. No cross-version type identity or binary
compatibility is promised. Never link both package variants into one program.

The four public named modules own declarations at their original namespaces;
JSON, transport and Client nontrivial definitions reside in their owning
module implementation units. REST and codec own private contracts and import
transport/model/JSON through their actual owners. No compatibility bridge or
duplicate public declaration is used. Public interfaces do not export private
modules. One static archive owns all implementation. The package resolves
CURL::libcurl and exports the full public module source closure ; private module interfaces and unqualified headers are excluded.

Package version is 2.0.0 to distinguish the changed ownership/ABI from 1.0.0.
The version is a development candidate, not a release. Use matching compiler,
platform, architecture and default libstdc++ ABI. Windows, macOS, shared SDK,
static curl, other compilers, package managers and live REST are not qualified.
See [execution checkpoint](EXECUTION_STATE.md) for exact evidence.
