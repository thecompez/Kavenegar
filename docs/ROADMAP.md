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
| HYG-01 | LIB-03 | Authority diff, source metadata and public documentation | Implemented / unverified |
| HYG-02 | HYG-01 | Private bridge, real header sets, one curl target, codemodel and relocated consumers | Implemented / unverified |
| HYG-03 | HYG-02 | Formatting and documentation verification, final lock | Implemented / unverified |

Baseline LIB coverage remains 3/3 at the previous accepted revision; new scope
0/3, combined 3/6 (50%) historical package coverage pending requalification.
No other approved roadmap package is ready until this migration is accepted.
