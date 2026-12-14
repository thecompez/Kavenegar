# Native consumer contract (MOD-015–030)

This separate 2.0.0 development candidate preserves the previous 1.0.0
independently textual branch `modernize/cpp26-sdk`. It does not replace that
contract or claim compatibility with its binaries.

| Mode | Entry point | Target |
|---|---|---|
| Native import | `import kavenegar.sdk;` | `Kavenegar::Sdk` |
| Import-based wrapper | direct import, then `#include <kavenegar/client.hpp>` | `Kavenegar::Headers` |
| Multi-TU mixing | native imports and explicit-import wrappers | `Kavenegar::Sdk` |

All candidate modes require C++26, matching compiler, CMake 4.4+ and Ninja
module scanning. GCC 16.2/CMake 4.4 did not discover a nested header import in
CI 49383633171. That failure is preserved as evidence. The four wrappers are
restored at the owner's request with an explicit direct-import prerequisite
in each consuming TU. This prerequisite is not module-free header support.
The direct import exposes the same entities as the wrapper; repeated includes
are guarded. Independent installed consumers verify the supported forms;
include-only discovery remains unqualified. Independently textual C++26
consumers may use the previous 1.0.0 branch.

The four public named modules own declarations; JSON, transport and Client
definitions reside in their owning implementation units. REST and codec
remain private native modules. No compatibility bridge or duplicated public
declaration is used. One static archive owns implementation and the Headers
interface target only links Sdk. The public module closure and four guarded
headers are installed. Private modules are not installed.

Package version 2.0.0 distinguishes the changed declaration attachment and
ABI from 1.0.0. Rebuild consumers; never mix binaries from the two variants.
Use matching compiler, platform, architecture and default libstdc++ ABI.
Other compilers/platforms, shared SDK, static curl, package managers and live
REST are not qualified. See [execution checkpoint](EXECUTION_STATE.md).
