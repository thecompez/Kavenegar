# Execution checkpoint

Execution Level: HIGH. Authorized mission: latest authority migration and public
SDK compatibility/packaging audit; preserve existing C++26 and REST functionality.

Base SDK revision: 33ada9e9981631e939fb3a24270970497563e138.
Authority target: 6ba6dd966ea0a8f4032a5cf48766ccb03419c0de.
Required acceptance: V3/V4, including clean Debug/Release and relocated consumer
builds. The prior run 49363210542 passed the annotation probe but failed compiling
reflection_tests.cpp. Historical evidence is retained, not accepted for this revision.

Observed candidate d8e778cf18541d577ef40d80e8787957837b8ea3, run 49365663620:
GCC 16.2.0 Debug/Release configure and full build passed; SDK, REST, JSON and
reflection suites passed (4/5 tests, architecture script failed). The script
incorrectly matched an escaped semicolon in CMake list representation.
First causal retry: parse the list element and capture the module name directly.
Next action: verify the corrected architecture gate, relocated package consumers
and Doxygen. Promote the pending lock only after applicable verification.
Do not merge or release unverified work. No real API key or live service calls.

Evidence for 3cb9412dfda88ba82767c0b52dda6b1adf89e432, run 49365990646:
GCC 16.2.0 / CMake 4.4.5 / libcurl 8.24.0, both Debug and Release.
Producer tests 5/5 each; relocated headers 8/8, modules 8/8, mixed 2/2 each;
negative package version rejected. Debug job succeeded. Release documentation
failed only because Doxygen's Graphviz dot executable was absent. The SDK
behavior and package evidence is retained. Correct the declared docs tool
dependency, enforce default libstdc++ ABI at producer/consumer configure,
add ABI/component negatives and regenerate the final evidence before lock promotion.

## Accepted migration

At 69cb4e132fe8a5d3a3be4a93808cef4ba6162226, GitHub Actions run
[49366506457](https://github.com/thecompez/Kavenegar/actions/runs/49366506457)
completed successfully in both jobs (Debug 151927524982, Release 151927525417).
Exact toolchain: GCC 16.2.0 (Debian 16.2.0-8), CMake 4.4.5, libstdc++ default
C++11 ABI, Linux x86-64, libcurl 8.24.0, Doxygen 1.17.0 with Graphviz dot.

For each configuration, the clean runner executed:

```sh
cmake -S . -B out/ci -G Ninja -DCMAKE_CXX_COMPILER=g++-16 -DCMAKE_BUILD_TYPE=<Debug-or-Release> -DKAVENEGAR_BUILD_DOCS=ON
cmake --build out/ci --parallel 2
ctest --test-dir out/ci --output-on-failure --no-tests=error
cmake -DROOT="$PWD" -DBUILD="$PWD/out/ci" -DCOMPILER=/usr/bin/g++-16 -DCONFIG=<Debug-or-Release> -P tests/consumers/verify.cmake
```

Results: configure PASS (native reflection/annotation and default ABI probes),
full build PASS, producer CTest 5/5, relocated installed header consumer 8/8,
module consumer 8/8, mixed consumer 2/2, negative version/ABI/component discovery
3/3 (expected rejection), for each configuration. Release documentation:
`cmake --build out/ci --target kavenegar_docs`, nonempty HTML/XML and public
Client index checks PASS. Total 46/46 CTest cases and six negative package
checks. No live API request was made. Independent consumer source/build directories
were separate and the installed prefix was moved before package discovery.

The source ownership review verified the four moved declaration bodies against
33ada9e9 exactly after removal of module grammar. The module facades contain
only using re-exports and namespace aliases, and public definitions attach to
the global module. Private named modules are not installed. This is source
contract preservation, not binary compatibility with the pre-release module-owned
archive. Consumers must rebuild. The final metadata-only lock promotion leaves
all build, source, test and Doxygen input files unchanged.

Mission state: selected migration acceptance complete (LIB-01–03).
Next action: no remaining eligible work in this scope. Do not merge/tag/release
without explicit authorization. Unsupported configurations and unrelated product
work remain outside the qualified scope. No policy exception is approved.

## Active HIGH mission: source and build hygiene

Base 646dc00ca6f7fe30bda24e3a3a8aa2e5432d5201; previous CI 49366990495
succeeded. Authority target 18a1ad26374e67b23c104d8b88c95273bbc86c03.
Keep C++26, qualified public attachment, internal named-module ownership and
existing API. Legal notice is sourced from the repository LICENSE (MIT,
Copyright (c) 2019 Kambiz Asadzadeh); no invented authors or current-year claim.
Current task HYG-01–03: candidate implemented. Next: inspect V4 producer,
relocated consumer, CMake codemodel, Doxygen and formatting results; correct
causal failures, then promote pending lock. IDE rendering and alternative
compiler/platform/package-manager combinations remain not qualified.

Observed hygiene evidence:
- 1e3bfa2 / run 49381112663: both GCC Debug/Release jobs passed, including
  codemodel, 46 CTest cases, six expected-failure package checks, and Doxygen.
  The formatter job stopped before formatting because of container Git ownership.
- aa20db5 / run 49381459554: both producer/package jobs passed. Ubuntu
  clang-format 18.1.3 and the pinned source audit self-test ran; formatting
  and independent-declaration spacing findings were recorded and corrected.
- c0a3cbf / run 49382042139: formatter and git diff --check passed, with one
  residual source-audit diagnostic at the JSON Value constructor. Its lexical
  scanner interpreted the braced shared_ptr member initializer as a completed
  declaration. Equivalent direct initialization preserves the move construction
  and avoids the false positive. Verify the next exact revision before lock promotion.

## Accepted source and CMake hygiene migration

Verified executable-input revision: e920f2bba75c87d724ccbefe9f003154330b7bd6.
[CI 49382222159](https://github.com/thecompez/Kavenegar/actions/runs/49382222159)
completed successfully: Debug 151983673802, Release 151983674564 and source-layout
151983674554. GCC 16.2.0, CMake 4.4.5, Linux x86-64, default libstdc++ C++11 ABI,
libcurl 8.24.0 (system shared), Doxygen 1.17.0 with dot. Ubuntu clang-format 18.1.3.

Producer commands, repeated in Debug and Release:

```sh
mkdir -p out/ci/.cmake/api/v1/query
touch out/ci/.cmake/api/v1/query/codemodel-v2
cmake -S . -B out/ci -G Ninja -DCMAKE_CXX_COMPILER=g++-16 -DCMAKE_BUILD_TYPE=<Debug-or-Release> -DKAVENEGAR_BUILD_DOCS=ON
cmake -DROOT="$PWD" -DBUILD="$PWD/out/ci" -P tests/build_graph.cmake
cmake --build out/ci --parallel 2
ctest --test-dir out/ci --output-on-failure --no-tests=error
cmake -DROOT="$PWD" -DBUILD="$PWD/out/ci" -DCOMPILER=/usr/bin/g++-16 -DCONFIG=<Debug-or-Release> -P tests/consumers/verify.cmake
```

Both configure, codemodel and full builds PASS. Per configuration: producer
5/5, installed headers 8/8, modules 8/8, mixed 2/2, expected-failure package
version/ABI/component checks 3/3; installed header/module counts 4/4 with no
private bridge/codec/rest interface installed. Total 46/46 SDK CTest cases and
six negative package checks. Release `cmake --build out/ci --target kavenegar_docs`
passed with warnings fatal; HTML/XML nonempty and public Client, decodeAccount,
send and kavenegar.sdk index entries checked.

Source-layout runner checked out the exact authority SHA, configured and built
`tools/source_audit` in `out/source-audit`; its CTest self-test passed 1/1.
The runner executed `git ls-files -z '*.cpp' '*.cppm' '*.hpp' | xargs -0 -r clang-format-18 -i`,
`git diff --check`, and `git diff --exit-code -- src include tests` with exit 0.
It restored the committed source and ran the pinned `aimcpp_source_audit layout`
against all 23 tracked C++ files; exit 0. Two constructor initializer forms were
made equivalent direct initializations to address lexical false positives.
The source declaration attachment and public API were preserved; source groups
and actual codemodel were checked, not an interactive IDE display. No synthetic
module target was modified.

The active lock now pins 18a1ad26374e67b23c104d8b88c95273bbc86c03; schema shape and all 33 expanded rule IDs
were validated against the fetched authority. Native policy CLI migration plan
was not run locally; no complete local authority checkout or GCC 16 was available.
The upstream pin is unsigned. No additional copyright dates or authors were
inferred beyond the existing LICENSE notice; independent legal/release clearance
is not claimed. No new policy exceptions. No performance speedup claimed.

State: HYG-01–03 verified, prior LIB-01–03 evidence retained and requalified.
Next action: no additional approved tracked package remains; stop at this
mission boundary rather than invent features or expand compatibility promises.
No merge, tag, release, or live service operation authorized or performed.

## Active native reconstruction

Execution Level: HIGH (continuation). Authority unchanged at 18a1ad26374e67b23c104d8b88c95273bbc86c03.
Base 16e2dc67924e854cc2d1614afc71edd96436fcc5. Owner requested rebuilding according to current rules.
Separate branch modernize/native-cpp26-sdk; prior qualified branch retained.
2.0.0 development package differentiates the changed ABI; no release authorized.
Native module ownership, import-only header convenience, C++26 and libcurl only.
No independent textual support on this candidate. Current state: implemented,
verification pending. Next action: inspect exact CI and correct causal failures.

First native candidate 68bf233 / CI 49383633171: GCC 16.2 Debug and Release full builds and five producer tests each passed; layout passed. Independent relocated header consumers failed with unknown compiled module interface. The optional import-only mode is therefore removed (not qualified). The old branch retains textual headers. Re-run native imports and cross-TU identity plus explicit Headers rejection, Doxygen and source layout. Do not claim header support.

Owner follow-up: restore include/kavenegar/{client,model,transport,json}.hpp
as guarded imports. Prior 68f63a5 / run 49384136610 passed both GCC jobs
including native installed consumers and Doxygen; source layout reported one
missing blank line in sdk_tests.cpp. Correct that line. Header wrappers now
require an explicit import before the include on GCC/CMake; test all four
installed wrappers, double inclusion, regression parity and mixed TUs.
Do not claim include-only or independently textual support for 2.0.0.
The old 1.0.0 branch and policy lock remain unchanged. Fresh CI required.

## Finalization checkpoint

b15a239 / CI 49385227000: producer builds/tests and native installed consumers
passed; wrapper consumers failed because no module BMI provider was scheduled
through the intermediate Headers INTERFACE target. Replace it with a direct
alias of the installed Sdk target and rerun all consumer modes. Include-only
consumption is not claimed. New examples execute only mock calls in CI; live
operations require explicit operator confirmation. Latest authority 21534aa adds
BLD-024–026 and VER-021; libcurl is a compatible installed C package via
CURL::libcurl with a representative executable link probe, not a C++ ABI guarantee.
No dependency source integration or new package manager. Pending lock until CI passes.

## Accepted finalization evidence

Executable-input revision: 50cf27c893f6b4de9540b7fe2c0703ec9a39154b. [CI 49470230016](https://github.com/thecompez/Kavenegar/actions/runs/49470230016)
completed successfully in Debug (152288429613), Release (152288429988) and
source-layout (152288430169). Both builds: producer 6/6, native installed 8/8,
explicit import plus wrappers 8/8, include-only 8/8, multi-TU 2/2, independent
published examples 1/1 = 33/33 per configuration, 66/66 total; three negative
package checks per configuration. Producer and each consumer configure linked
real libcurl symbols. Release Doxygen HTML/XML and source layout with the new
pinned authority passed. Offline examples ran without a key or network; live
example built but no live calls executed. The Headers alias fixed module
scheduling; all four include-only wrappers passed. The old branch and master
are unchanged. Package 2.0.0 is not a published release. All 37 selected rule
IDs and lock schema shape checked; upstream 21534aaec0063af4a8eb5efe502a98a7835a6dc3 is unsigned, a
direct descendant of 18a1ad2. Native policy CLI migration not run locally.
No policy exceptions. Final documentation clarifies header discovery and records
the verified provider; rerun CI for corrected Doxygen inputs and include-only
peer TU before claiming exact final-tree success.

### Final acceptance

Exact final executable/documentation input revision fabae2115f12c1044e88988cf7d8ba391b04eb24 was requalified by
[CI 49470639151](https://github.com/thecompez/Kavenegar/actions/runs/49470639151):
Debug, Release and source-layout all succeeded. The mixed consumer's peer TU
now uses only #include; both producer configurations and all 66 CTest cases,
six negative package checks, Doxygen, formatter and pinned source audit passed.
Authority lock active at 21534aaec0063af4a8eb5efe502a98a7835a6dc3.
NAT-01–03 and FIN-01–03 are verified; no remaining eligible package in this
scope. Final checkpoint update changes only Markdown records. No merge,
tag, release or live service call performed. The qualified matrix is not
universal ABI/platform, live API, or full unrelated policy qualification.

## Layout and consolidation checkpoint

Base ffc8c998dea867b57092bbe5f6d446a8e11da04f; target authority 2147df30c98d4d170524b4ddcbbf8a49505e03f2 (merged upstream PR 7, CI 49471778281 passed 9/9). The source layout change is user-approved. The preceding authority update adds EFF-011/012, EXE-009/010 and clarification of VER-007. Reuse the existing native/CMake test gates, introduce no new tooling runtime, and retain existing accepted roadmap scope. Pending authority lock until changed-input verification. Root facade, installed closure, source graph, existing regressions and examples require verification. Preserve all prior module and header names. Main branch consolidation authorized; no release publication requested.

### Accepted layout and root entry point

Exact source revision 74ba01929a88adaf15032256f1da91c86a5a71cf, [CI 49473853073](https://github.com/thecompez/Kavenegar/actions/runs/49473853073), Debug 152300552169, Release 152300552535, source-layout 152300552473: all passed. Per configuration: producer 6/6, native installed 9/9 (root facade plus existing modules), explicit-import wrappers 8/8, include-only 8/8, mixed 2/2, standalone examples 1/1. Total 68/68 CTest cases and six negative package checks. CMake codemodel, actual curl link probe, reflection, Release Doxygen and pinned formatter/source audit passed. The 11 renamed units differ only in Doxygen file paths. The authority merge tree matches the successful upstream 9-job candidate. Lock promoted to 2147df30c98d4d170524b4ddcbbf8a49505e03f2. Final metadata changes do not alter the verified executable, workflow or Doxygen inputs. All preceding Kavenegar branch tips are ancestors of this revision; their history is retained without force push. Main is the intended consolidated branch. Default-branch administration and deletion require repository controls outside the current connector. Live service, additional platforms and cross-toolchain ABI remain unverified. No tag or release requested.

## Documentation convention and bilingual guides

Owner-approved migration to declaration-only aligned Doxygen blocks, no standalone SPDX comment and no .cpp file header. LICENSE is unchanged. Public API documentation is retained; .hpp/.cppm metadata and actual Doxygen alias are verified by existing architecture, formatting and documentation gates. English and Persian user guides describe the same SDK contracts. Pending verification at the new source revision; no new product feature claimed.

### Accepted documentation update

Exact input a06b12e15af4d0be15d3cd9691d43f3d18229359, CI [49476100180](https://github.com/thecompez/Kavenegar/actions/runs/49476100180): all three jobs passed, including 68 CTest cases, six negative package checks, Doxygen and source layout. Authority 6ef9d986dc1202b65e89af5bb1f1462e41bada4d CI 49475727073 passed all nine jobs and knowledge_contract. 11 declaration files use the aligned convention; 14 .cpp file headers removed. Original MIT LICENSE unchanged. All 32 REST route/method pairs match between the English and Persian guides, local links checked, no trailing whitespace in the diff. Snippets are explanatory; existing executable examples are tested, live requests are not. Promote the authority lock after these gates. Final metadata-only commit changes no executable or Doxygen inputs. Repository default-branch administration remains outside the current connector.
