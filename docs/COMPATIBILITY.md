# Native consumer contract (MOD-015–030)

**English** | [فارسی](COMPATIBILITY.fa.md)

Version 2.0.0 retains the native module-owned API. The previous independently textual 1.0.0 implementation is retained in Git history at
[`16e2dc6`](https://github.com/thecompez/Kavenegar/tree/16e2dc67924e854cc2d1614afc71edd96436fcc5); no cross-version binary compatibility is promised.

| Mode | Entry point | Target |
|---|---|---|
| Native import | `import kavenegar;` or `import kavenegar.sdk;` | `Kavenegar::Sdk` |
| Include-only wrapper | `#include <kavenegar/client.hpp>` | `Kavenegar::Headers` |
| Import and include | direct import followed by guarded include | either target |
| Multi-TU | native imports and wrapper consumers | `Kavenegar::Sdk` |

All modes use the same entities owned by the four public named modules.
The fifth public module, `kavenegar`, is a re-export-only facade. No existing
entity attachment or include path changes.
The header set contains four guarded imports and no duplicate declarations.
Both targets name the same installed module provider; module scanning is
mandatory. The failure in CI 49383633171 and 49385227000 was resolved by
eliminating the intermediate INTERFACE target, not by disabling scanning.
A separate explicit import is not required on the verified configuration.
These are import-based headers, not independently textual or module-free API.

JSON, transport and Client definitions reside in their owning implementation
units. REST and codec remain private named modules. One static archive owns
implementation. The public module closure and four headers are installed;
private modules are excluded. CURL::libcurl is the sole direct runtime dependency.

Qualified configuration: GCC 16.2.0, CMake 4.4.5, Ninja, Linux x86-64,
default libstdc++ ABI, system shared libcurl 8.24.0; Debug and Release.
Independent relocated consumers exercise native imports, explicit import plus
headers, include-only wrappers including repeated includes, multi-TU calls,
and unsupported version/ABI/textual component rejection. Evidence: CI
49470230016 at 50cf27c. Rebuild consumers; never mix 1.0.0 and 2.0.0 binaries.

Other compilers/platforms, shared SDK, static curl, other package managers,
live REST and universal ABI compatibility are not qualified.
