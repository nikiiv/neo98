# Decisions

Preserve the c03de55 binary for comparisons. Record rejected variants
and the conditions for retry here. Require combat measurements before
adopting changes.

## EXP-002 · IN PROGRESS · Build type

Hypothesis: optimized code with assertions disabled might reduce CPU time.
[Generated command audit](research/BUILD.md) finds an already optimized
baseline. Measure the profile APK without timing scopes before interpreting
any costs on the timing variant. Deploy only the compatible local signature.
