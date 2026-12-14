# Library compatibility migration roadmap

Scope: three non-overlapping acceptance packages. Prior unrelated SDK work
and historical evidence are retained; this migration does not reopen feature
scope or promise a release. Required gate: V3 plus clean full toolchain
qualification at V4 for the new consumer matrix.

| ID | Depends on | Scope / acceptance | State / evidence |
|---|---|---|---|
| LIB-01 | — | Authority provenance, migration review, ownership and API parity | Implemented / unverified; pending lock, compatibility review, 6ba6dd9 |
| LIB-02 | LIB-01 | Global canonical declarations, modules, ODR, reflection and existing SDK regression tests | Implemented / unverified; 3cb9412 CI 49365990646: both builds and 5/5 producer tests pass; final ABI check and docs gate pending |
| LIB-03 | LIB-02 | Relocatable static package, headers/modules/mixed consumers, negative checks | Implemented / unverified; 3cb9412 CI: 18/18 consumer tests per configuration; final ABI/component negatives pending |

Verified coverage: **0/3 (0%)** `░░░░░░░░░░`.

```mermaid
flowchart TD
    A["LIB-01 Authority and contract"] --> B["LIB-02 Ownership and regression"]
    B --> C["LIB-03 Independent package verification"]
```

Text fallback: LIB-01 → LIB-02 → LIB-03. Release gate not verified.
Active checkpoint: [execution state](EXECUTION_STATE.md).
