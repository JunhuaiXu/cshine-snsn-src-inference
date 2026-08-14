# Detector-response folding

This stage maps collaborator-provided IBUU source spectra to the detector
observation level used by the CSHINE Sn+Sn analysis.

## Physics contract

- `matrix_total` is read as a `TMatrixT<double>`.
- Matrix rows index reconstructed-energy bins and columns index incident-energy
  bins; both grids use 1 MeV steps beginning at 1 MeV.
- Folding is evaluated as
  `folded[row] = sum_column D(row,column) * source_lab[column]`.
- The source spectra are supplied in the center-of-mass frame.  For the
  published geometry, `E_cm = L E_lab` with `L = 1.04631`.  Density values are
  transformed with the corresponding bin-width Jacobian.
- The first 100 reconstructed-energy bins are retained by default, matching the
  historical forward-comparison range.  The full response matrix remains an
  external input.

The response matrix is not renormalized by this code.  Its column sums are
therefore part of the input contract and must be inspected before numerical
use.

## Programs

- `InspectResponseMatrix.C` records dimensions, value range, negative entries,
  and every row and column sum in a TSV report.
- `FoldHmtSpectra.C` folds all nine HMT candidates and writes a structured ROOT
  tree with explicit source-, laboratory-, and center-of-mass-frame branches.
- `CompareHistoricalFoldedSpectra.C` matches the nine migrated spectra to the
  registered historical `BUUcurves.root` entries and compares unit-area shapes
  over an explicit energy interval.  It also records whether the historical
  `counts_lab` and `counts_cm` branches are byte-for-byte numerically identical.
- `ResponseFolding.hh` contains file ownership checks, interpolation, reference
  frame transformations, and matrix multiplication.

See the repository-level `REPRODUCE.md` for commands and output schemas.

## Historical difference retained in provenance

The early `LorentzTrans/MDI_HMT20.C` used the integral-preserving inverse
transformation when mapping the center-of-mass source spectrum to the
laboratory frame.  The later `BUUCal/ReadBUUSave.C` divided by `L` at that same
step.  The two implementations differ only by the constant factor `L^2`, which
cancels in the normalized shape likelihood, but changes an unnormalized
amplitude.  The migrated code uses the integral-preserving convention and does
not silently reproduce the later amplitude discrepancy.
