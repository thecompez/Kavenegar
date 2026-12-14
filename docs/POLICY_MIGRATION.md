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

No exceptions were approved. The formal lock is staged as
`policy.lock.pending.json` until applicable verification is complete (GOV-009).
The previous C++23 green CI remains historical evidence only; the C++26
annotation probe passed at 33ada9e but its reflection test did not compile
because optional comparisons lacked direct standard-library includes.
No prior successful C++26 product gate is assumed.
