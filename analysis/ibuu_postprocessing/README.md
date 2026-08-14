# IBUU-output post-processing

These ROOT macros read precomputed IBUU outputs; they do not implement the
transport calculation.

- `PlotHmtSpectra.C` preserves the nine-candidate role of historical
  `ReadBUUall.C` while taking the input and output roots as arguments.
- `PlotSpectrumSet.C` replaces several nearly duplicated comparison macros.
  Every scale factor is written explicitly in a tab-separated manifest.
- `PlotMomentumDistributions.C` preserves the four proton/neutron curves from
  the historical CSV reader and removes misleading `HMT20` variable names.
- `SpectrumIO.hh` centralizes input validation and output-directory creation.

The generic comparison macro deliberately does not infer a normalization
range. The published model-dependence tables are external collaborator inputs
whose theory-side preparation is outside this repository.
