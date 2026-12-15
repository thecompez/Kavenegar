# Library compatibility migration roadmap

Scope: three non-overlapping acceptance packages. Prior unrelated SDK work
and historical evidence are retained; this migration does not reopen feature
scope or promise a release. Required gate: V3 plus clean full toolchain
qualification at V4 for the new consumer matrix.

| ID | Depends on | Scope / acceptance | State / evidence |
|---|---|---|---|
| LIB-01 | — | Authority provenance, migration review, ownership and API parity | Verified; pinned 6ba6dd9, canonical declaration bodies match baseline, policy lock promoted |
| LIB-02 | LIB-01 | Global canonical declarations, modules, ODR, reflection and existing SDK regression tests | Verified; 69cb4e1, run 49366506457, Debug/Release 5/5 producer tests each |
| LIB-03 | LIB-02 | Relocatable static package, headers/modules/mixed consumers, negative checks | Verified; 69cb4e1, run 49366506457, Debug/Release 18/18 independent consumer tests plus three expected-failure checks each |

Verified acceptance-package coverage: **3/3 (100%)** `██████████`.
This is coverage of the selected migration packages, not total SDK completeness
or release readiness.

```mermaid
flowchart TD
    A["LIB-01 Authority and contract: verified"] --> B["LIB-02 Ownership and regression: verified"]
    B --> C["LIB-03 Independent package verification: verified"]
```

Text fallback: LIB-01 (verified) → LIB-02 (verified) → LIB-03 (verified).
Qualified scope: GCC 16.2.0, CMake 4.4.5, Linux x86-64, default libstdc++
ABI, static libraries, Debug and Release. Release publishing, other toolchains,
live service, parser fuzzing, and full unrelated policy conformance are not verified.
Last accepted executable-input revision: [69cb4e1](https://github.com/thecompez/Kavenegar/commit/69cb4e132fe8a5d3a3be4a93808cef4ba6162226).
Evidence: [CI 49366506457](https://github.com/thecompez/Kavenegar/actions/runs/49366506457).
Recovery / execution record: [execution state](EXECUTION_STATE.md).

## Added scope: source and CMake hygiene

| ID | Depends on | Acceptance | State |
|---|---|---|---|
| HYG-01 | LIB-03 | Authority diff, source metadata and public documentation | Verified; authority 18a1ad2, 23 file metadata review, Doxygen gate 49382222159 |
| HYG-02 | HYG-01 | Private bridge, real header sets, one curl target, codemodel and relocated consumers | Verified; e920f2b, both clean producer and independent consumer jobs passed |
| HYG-03 | HYG-02 | Formatting and documentation verification, final lock | Verified; clang-format 18.1.3, native layout checker and Doxygen passed; lock promoted |

Baseline LIB coverage 3/3 (100%) `██████████`, requalified by the new V4 gate.
Added HYG coverage 3/3 (100%) `██████████`. Combined verified acceptance-package
coverage **6/6 (100%)** `██████████`; this is not overall feature or release readiness.

```mermaid
flowchart TD
    A["LIB-03: verified"] --> B["HYG-01: verified"]
    B --> C["HYG-02: verified"]
    C --> D["HYG-03: verified"]
```

Text fallback: LIB-03 → HYG-01 → HYG-02 → HYG-03, all verified.
Latest accepted executable-input revision: [e920f2b](https://github.com/thecompez/Kavenegar/commit/e920f2bba75c87d724ccbefe9f003154330b7bd6).
[CI 49382222159](https://github.com/thecompez/Kavenegar/actions/runs/49382222159).
No additional approved tracked package is dependency-ready. Unqualified platform,
live-service, parser-fuzzing and specialized DTO work remain outside this
migration; do not convert them into accepted scope or release claims.

## Native ownership reconstruction (separate 2.0.0 candidate)

| ID | Depends on | Acceptance | State |
|---|---|---|---|
| NAT-01 | HYG-03 | Move declarations and definitions to native owners; preserve source API and reflection | Verified |
| NAT-02 | NAT-01 | Single archive, import-based headers, actual graph and independent consumers | Verified |
| NAT-03 | NAT-02 | V4 builds, documentation, layout, ABI/version negatives | Verified |

Historical LIB/HYG evidence remains on 16e2dc6; it does not qualify the native
candidate. Native acceptance 3/3 verified at 50cf27c, CI 49470230016. No release or merge implied.

## Finalization

| ID | Scope | State |
|---|---|---|
| FIN-01 | Direct module-provider alias; header and native installed consumer verification | Verified |
| FIN-02 | Offline and opt-in live examples; independent example build | Verified (live calls not executed) |
| FIN-03 | Dependency link probe and new authority 21534aa | Verified |

Current branch acceptance: NAT-01–03 and FIN-01–03, **6/6 (100%)**
`██████████` for the selected native/finalization packages. Historical LIB/HYG
acceptance remains separate. [V4 CI](https://github.com/thecompez/Kavenegar/actions/runs/49470230016)
passed 66/66 CTest cases and six expected-failure package checks. No further
approved tracked package remains; platform qualification, live service, fuzzing,
additional dedicated DTOs and release publication are not claimed complete.

Final exact-input requalification: [fabae21](https://github.com/thecompez/Kavenegar/commit/fabae2115f12c1044e88988cf7d8ba391b04eb24)
/ [CI 49470639151](https://github.com/thecompez/Kavenegar/actions/runs/49470639151),
all three jobs successful. The mixed peer uses the include-only public wrapper.
Final checkpoint is metadata-only; acceptance remains 6/6.

Source layout correction and root facade: verified at 74ba019, CI 49473853073 (68/68 CTest cases, six negative package checks and three successful jobs). Prior acceptance evidence retained; no new product package or percentage claimed.
