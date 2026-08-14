# HMT shape-likelihood inference

This stage migrates the published spectral-shape likelihood without changing
its physics definition. `RunShapeLikelihood.C` consumes one explicit
nine-spectrum runtime manifest and the registered `BUUcurves.root` theory
tree. It replaces nine nearly identical historical `EnergyRange.C` macros and
the likelihood-aggregation part of `SystemError/LikeAll.cpp`.

The frozen calculation is:

- rebin each 0--200 MeV, 1 MeV/bin `TH1D histDiff` by two;
- retain the first 100 MeV before the frame transformation;
- use `E_cm = 1.04631 E_lab` and `n_cm = n_lab / 1.04631`;
- evaluate the nine HMT theory curves at the experimental bin centers;
- normalize each theory curve over every bin in 35--100 MeV;
- add `n_i log(p_i)` only for experimental bins with `n_i > 0`;
- reference every spectrum to its own 0% HMT point;
- take the sample standard deviation of the eight variations at each HMT
  point, with denominator seven.

Use `scripts/run_hmt_likelihood.py` as the public entry. The Python layer
validates the fixed order, resolves paths, computes SHA-256 digests, and writes
the runtime manifest. ROOT/C++ performs all spectrum transformations and
likelihood calculations.

Outputs include the nine historical-schema `SpectrumAndLikeFunc.root` files,
a consolidated `likelihood_summary.root`, the historical two-column
`flikeDATA.txt`, a long-form likelihood table, and an explicit report of every
nonpositive experimental bin excluded from the logarithmic sum. Generated
files belong under `results/` and are not distributed.

The synthetic test checks the full ROOT I/O and aggregation path. Passing that
test establishes code migration, not numerical agreement with the published
result. Real-data closure requires the registered nine spectra and theory
file.

`CompareHistoricalLikelihood.C` compares the consolidated migrated output
with an explicit manifest of historical `treeSysErr` files. It checks both the
50-point experimental vector and the nine absolute likelihood values. The
manifest can label a file `known_overwritten`; this is used for the surviving
center output whose later `RebinNum=1` test state is not the publication
configuration. Every row labelled `expected_match` must satisfy the requested
tolerance or the comparison fails.

`fit_hmt_likelihood.py` consumes the generated `flikeDATA.txt` and applies the
published final fit without notebook state:

- select the seven HMT points from 5% through 35%;
- fit `a R_HMT^2 + b R_HMT + c` with NumPy weights `1 / sigma_sys` and
  `cov=True`;
- take the quadratic vertex as the best-fit HMT percentage;
- propagate the fitted `a`--`b` covariance to the vertex;
- solve the likelihood drops 0.5, 4.5, and 12.5 for the 1-, 3-, and 5-sigma
  interval boundaries;
- evaluate the same fitted curve at the physical boundary `R_HMT = 0%`, then
  calculate `q0 = 2 [ell(R_hat) - ell(0)]` and `Z = sqrt(q0)`.

It writes a complete JSON record and a machine-readable interval table under
`results/`. The JSON distinguishes the scanned 0% relative-likelihood
reference from the fitted value at the physical boundary. With the registered
full-precision likelihood, the latter gives `q0 = 92.0460`, `Z = 9.5941`, and
a publication-level conclusion greater than five sigma.

## Four-MeV display tables

`GenerateDisplayTables.C` is a separate downstream calculation for the
theory--experiment spectrum figure. It reads the fixed source identities from
the consolidated likelihood summary, then reopens the registered nine
`histDiff` objects. It rebins the first 100 laboratory-frame bins by four,
transforms the experimental spectrum to the center-of-mass frame, takes the
denominator-seven sample standard deviation of the eight variations, and
selects the 0, 10, 20, 30, and 40 percent folded theory curves by `HMT_rate`.
The historical display scale `2.5e9 * 4` is explicit and does not enter the
likelihood.

Use `scripts/run_display_tables.py`. It writes 25-by-4 `ExpDATA.txt`, 99-by-6
`BUUDATA.txt`, and `display_table_metadata.json`. The default applies the
center-of-mass Jacobian to the statistical error. The optional
`--historical-statistical-errors` mode preserves the historical omission only
for exact publication-table comparison. The two modes must differ in no other
quantity.

`TestDisplayTables.cpp` checks the numerical contract without ROOT. The ROOT
I/O test in `TestShapeLikelihoodRootIO.C` exercises both compatibility modes
after generating a synthetic nine-spectrum summary. The formal ROOT 6.28/04
run agrees with the historical printed tables at better than `4.3e-6` relative
precision and gives an exact historical-to-corrected statistical-error ratio
of 1.04631 in all 25 bins.

## Fast-coincidence direct downstream calculation

`RunFastBackgroundInference.C` consumes the versioned M11 `histDiff` handoff
through `scripts/run_fast_background_inference.py`. It reuses the same
`ShapeLikelihood.hh` and `DisplayTables.hh` numerical definitions rather than
copying the historical calculations.

One validated 200-bin laboratory-frame spectrum produces two independent
views:

- the first 100 MeV are rebinned by four for a 25-row display table; energy,
  counts, and statistical errors all receive the explicit `1.04631`
  center-of-mass transformation, and the five theory curves use the historical
  `1.7e9 * 4` display scale;
- the same original bins are independently rebinned by two for the
  35--100 MeV shape likelihood at HMT 0, 5, ..., 40%; only positive
  experimental counts enter the logarithmic sum.

Outputs are `ExpDATA.txt`, `BUUDATA.txt`, `likelihood_values.tsv`,
`nonpositive_bins.tsv`, and `run_metadata.json`. The historical
`SpectrumAndLikeFunc.root` is no longer required by the direct path, although
the plotting code can still read it for validation. `TestFastBackgroundInference.cpp`
checks both products from one synthetic spectrum without ROOT. A real M11
handoff has also been processed under ROOT 6.28/04: the generated display
tables agree with the registered historical products within `4.4e-6` relative
precision, and the nine absolute log-likelihood values agree within
`1.37e-12` absolute precision.
