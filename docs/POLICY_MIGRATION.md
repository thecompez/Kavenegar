# Authority migration

Approved upstream by explicit user instruction:
https://github.com/thecompez/ai-for-modern-cpp/tree/6ba6dd966ea0a8f4032a5cf48766ccb03419c0de

Prior documented revision: 823bfd49e0f720629611b443ee8d555a21a0357a.
No previous machine-readable consumer lock existed. GitHub comparison shows
one forward commit, `Define public library and SDK compatibility interfaces`,
with zero commits behind. No published release tag was returned; the user
approved adoption of the current default-branch authority.

Scope: MOD-015–018, BLD-020, VER-019; applicable existing module ownership,
C++26, governance, verification, API and build rules remain in force.
The migration adds a justified textual boundary without lowering the standard,
duplicates no implementation, preserves annotation-based routing, public
operation signatures and error contracts, and adds relocatable package
metadata and independent installed-consumer verification.

No exceptions were approved. The formal [policy lock](../policy.lock.json) was
promoted after the applicable V4 acceptance gates passed (GOV-009). The upstream
commit is unsigned in GitHub's verification metadata; provenance is established by
the authenticated repository, exact main-branch SHA, one-commit ancestry and explicit
owner instruction, not a cryptographic signature. Lock structure was checked against
the pinned schema and the selected rule range was reviewed; native policy CLI execution
was not performed (no previous registry lock/checkouts and local GCC 14.2).

Accepted engineering evidence: [CI run 49366506457](https://github.com/thecompez/Kavenegar/actions/runs/49366506457),
source revision `69cb4e132fe8a5d3a3be4a93808cef4ba6162226`. All selected MOD-015–018,
BLD-020 and VER-019 findings are resolved for the explicitly qualified Linux static
package configuration; broader policy conformance is not asserted.
The previous C++23 green CI remains historical evidence only; the C++26
annotation probe passed at 33ada9e but its reflection test did not compile
because optional comparisons lacked direct standard-library includes.
No prior successful C++26 product gate is assumed.

## Accepted source and CMake hygiene migration

Previous accepted authority: 6ba6dd966ea0a8f4032a5cf48766ccb03419c0de.
Approved target: 18a1ad26374e67b23c104d8b88c95273bbc86c03 (three forward
commits, no divergence). Scope adds MOD-019–030, BLD-021–023, SYN-024–032,
API-001–002 and VER-020; retain prior selectors and exceptions. Upstream
commit is unsigned; authenticated owner repository and ancestry establish the
pin, not a signature. Prior accepted evidence is retained at 646dc00.
The final candidate e920f2bba75c87d724ccbefe9f003154330b7bd6 passed the
[clean V4 and source-layout CI gate](https://github.com/thecompez/Kavenegar/actions/runs/49382222159).
The lock was promoted only after that acceptance. Schema shape and all 33
expanded selector IDs were checked against the pinned canonical rules; the
native CLI migration script was not run locally. No exceptions approved.
The source audit executable was built from the pinned authority and its
self-test and layout gate passed. Scope is the selected rules and qualified
Linux package configuration, not blanket policy conformance.

## Native reconstruction

No new authority revision was found after 18a1ad2. The owner requested the
native-first design under MOD-025–030. A separate development branch preserves
the previously qualified textual/ABI contract; the new candidate moves the
public ownership rather than silently replacing the earlier package. The pin
remains unchanged and previous verification is historical for this branch.

## Dependency strategy migration (accepted)

18a1ad26374e67b23c104d8b88c95273bbc86c03 -> 21534aaec0063af4a8eb5efe502a98a7835a6dc3
(one forward commit). Add BLD-024–026 and VER-021; retain prior selections.
Installed upstream CURL::libcurl is the sole provider. A real executable link
probe and independently relocated consumers qualify its C API link closure.
CI 49470230016 at 50cf27c passed both configurations, source layout and Doxygen.
37 selected rule identifiers and schema shape checked. Native migration CLI
not executed locally; no exception. Upstream is unsigned; provenance is the
owner repository and ancestry. No cross-toolchain C++ binary claim.

## Layout clarification migration (accepted)

21534aaec0063af4a8eb5efe502a98a7835a6dc3 -> 2147df30c98d4d170524b4ddcbbf8a49505e03f2. Three forward commits, no divergence. Upstream PR 7 passed 9/9 on its candidate. The layout clarification under ARC-007 and MOD-028 preserves public names and ownership. EFF-011/012 and EXE-009/010 apply across C++ consumers; this change uses existing CMake/CTest gates, no Python tooling or unrelated support backlog. VER-007 distinguishes documentation-only verification from executable changes. No exception. SDK CI 49473853073 at 74ba019 passed all three jobs; authority lock promoted. The final metadata commit preserves all executable and documentation generator inputs.

## Declaration documentation convention

2147df30c98d4d170524b4ddcbbf8a49505e03f2 -> 6ef9d986dc1202b65e89af5bb1f1462e41bada4d. SYN-031/032 now require aligned declaration-only Doxygen documentation and prohibit repeated .cpp/SPDX boilerplate, while preserving required notices. Owner explicitly approved this migration. Kavenegar's LICENSE is unchanged and installed; no third-party notice is removed. Pending qualification against the revised authority before promotion.

Accepted: upstream CI 49475727073 (9/9, knowledge_contract passed); SDK CI 49476100180 (3/3 at a06b12e). Promote the lock. No policy exception.
