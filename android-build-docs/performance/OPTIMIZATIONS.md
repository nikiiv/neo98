# Decisions

Preserve the c03de55 binary for comparisons. Record rejected variants
and the conditions for retry here. Require combat measurements before
adopting changes.

## EXP-002 · PASSED build verification · Build type

Hypothesis: optimized code with assertions disabled might reduce CPU time.
[Generated command audit](research/BUILD.md) finds an already optimized
baseline. Measure the profile APK without timing scopes before interpreting
any costs on the timing variant. Deploy only the compatible local signature.

* EXP-005 · FAILED flight improvement at equal typical draw density. Archive.
* EXP-006 · DEFERRED. Less second-thread work but lower median throughput.
* EXP-007 · DEFERRED. Wide control dispersion and small median effect.
* EXP-008 · PASSED attribution in one flight. Preserve writable-lock readbacks.
* EXP-009 · PASSED matched-output diagnostic. Use writable and read-only pairs.

* EXP-010 · FAILED. Reverted the full-word restoration mask. Control faster on the light case.
