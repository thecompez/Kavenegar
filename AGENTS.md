# Kavenegar engineering entry point

Use the approved authority at the exact revision recorded in [`policy.lock.json`](policy.lock.json). Do not fetch mutable latest
policy as a substitute for the pin. Read upstream AGENTS.md and complete routed
policies before changes. C++26 and native reflection are required. libcurl is
the sole direct external runtime library. Native named modules own all public declarations and implementations;
REST/codec remain private. Public headers are guarded import wrappers, not declaration owners. Qualified GCC/CMake consumers may include wrappers without a separate import; module scanning remains required. No independently textual mode is qualified.

Read [compatibility](docs/COMPATIBILITY.md), [policy migration](docs/POLICY_MIGRATION.md),
[roadmap](docs/ROADMAP.md) and [execution checkpoint](docs/EXECUTION_STATE.md).
Do not claim package or ABI support without independent installed consumers.

Apply SYN-024–032, BLD-021–026, MOD-015–030, API-001–002 and VER-020–021 to source/documentation and CMake changes.
Keep legal metadata grounded in LICENSE; report missing approval and tooling.
