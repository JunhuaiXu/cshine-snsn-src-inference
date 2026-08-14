# Documentation guide

Start with the repository [`README`](../README.md), then choose the document
that matches the task:

| Need | Document |
|---|---|
| Run a calculation or test | [`REPRODUCE.md`](../REPRODUCE.md) |
| Prepare external files and ROOT objects | [`data/README.md`](../data/README.md) |
| Prepare spectrum manifests | [`config/README.md`](../config/README.md) |
| Identify generated products | [`results/README.md`](../results/README.md) |
| Map every analysis stage to input, code, output, and status | [`ANALYSIS_IO_MAP.md`](ANALYSIS_IO_MAP.md) |
| Trace migrated code to historical sources | [`PROVENANCE.md`](PROVENANCE.md) |
| Verify the exact registered numerical inputs | [`REGISTERED_INPUTS.md`](REGISTERED_INPUTS.md) |
| Check what has and has not been reproduced | [`REPRODUCIBILITY_STATUS.md`](REPRODUCIBILITY_STATUS.md) |
| Check the validated software environments | [`TESTED_ENVIRONMENTS.md`](TESTED_ENVIRONMENTS.md) |
| Map Chapter 5 results to public programs | [`THESIS_RESULT_MAP.md`](THESIS_RESULT_MAP.md) |
| Use the cross-repository fast-coincidence spectrum | [`FAST_COINCIDENCE_INPUT_CONTRACT.md`](FAST_COINCIDENCE_INPUT_CONTRACT.md) |

Implementation-specific notes remain beside the code in the three
`analysis/*/README.md` files and in [`plotting/README.md`](../plotting/README.md).
Tests and focused diagnostic commands are documented in Step 13 of
[`REPRODUCE.md`](../REPRODUCE.md). This division keeps the landing page short
while preserving the complete numerical and provenance record.
