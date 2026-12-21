# Validation and fidelity

Use $emulators-system-test-builder and [validation-matrix.yaml](../assets/validation-matrix.yaml). Define each expectation independently from manuals, known vectors, hardware traces or justified calculations. Record revision, stimulus, initial state, seed, fixed input, time base, sampling points, expected and actual output, tolerance and evidence. Keep raw failure evidence. Prefer the cheapest reliable test and add an integration scenario for interactions.

Cover reset and first accesses, mapping boundaries, interrupt edges, simultaneous bus users, input and media, relevant pixel or sound output, unsupported options and failures. Include a diagnostic or real program when available and a regression for each reproducible defect. Test relevant model differences and shared consumers. Use tests/TestVICIGraphics for an example of independent pixel and timing checks.

Record three independent dimensions.

- Product maturity M0 through M6 follows the workflow checkpoints. Require the previous applicable evidence before advancing.
- Coverage per model and subsystem is implemented, partial, pending, not_applicable or excluded. Explain gaps and exclusions.
- Fidelity is scoped to a named behavior and model. Report only levels supported by evidence, with limitations. Do not extrapolate cycle accuracy across a device or family.

| Level | Evidence |
|---|---|
| F0 | Unevaluated |
| F1 | Functional approximation with identified assumptions |
| F2 | Functional behavior checked against an independent expectation |
| F3 | Verified instruction timing where relevant |
| F4 | Verified cycle-level interactions |
| F5 | Verified named signals and phases |

Distinguish a passing test of approximate behavior from a verified fidelity target. Mark unsupported claims pending or blocked. For non-CPU devices use relevant timing observations without inventing an instruction boundary.
