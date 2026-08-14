# Provenance

The migrated code was reconstructed from the read-only historical tree under
`gamma2024/BUUCal`, `gamma2024/DetFilter`, and `gamma2024/LorentzTrans`. The
historical snapshot itself is kept outside this public-facing project.

| Migrated file | Historical source | Role |
|---|---|---|
| `analysis/ibuu_postprocessing/PlotHmtSpectra.C` | `BUUCal/ReadBUUall.C` and `ReadBUU.C` | candidate-HMT source spectra |
| `analysis/ibuu_postprocessing/PlotSpectrumSet.C` | collision-, symmetry-, and momentum-model `ReadBUU.C` macros | explicit comparison of two-column spectra |
| `analysis/ibuu_postprocessing/PlotMomentumDistributions.C` | `BUUCal/MomentumDistDependence/READcsv.C` | proton/neutron momentum distributions |
| `plotting/plot_ibuu_model_dependence.py` | `BUUCal/TheoreticalFigs/Drawing.ipynb` | final horizontal three-panel layout |
| `analysis/response_folding/InspectResponseMatrix.C` | `DetFilter/ReadMatrix.C` | safe matrix loading and normalization diagnostics |
| `analysis/response_folding/FoldHmtSpectra.C` | `BUUCal/ReadBUUSave.C`, with reference-frame evidence from `LorentzTrans/Cal.C`, `MDI_HMT20.C`, and `fhigh.hh` | response-folded HMT spectra |
| `analysis/response_folding/ResponseFolding.hh` | same response and reference-frame sources | explicit physics contract and reusable operations |
| `analysis/response_folding/CompareHistoricalFoldedSpectra.C` | registered historical `BUUcurves.root` | normalized-shape closure and historical branch audit |
| `plotting/plot_filtered_theory_experiment.py` | `SystemError/TheoreticalExpDraw.ipynb`, with `ExpDATA.txt` and `BUUDATA.txt` exported by `SystemError/LikeAll.cpp` | final detector-filtered theory--experiment comparison |
| `analysis/hmt_inference/ShapeLikelihood.hh` | the common likelihood body in the nine `HMTRatio*/EnergyRange.C` macros | published rebinning, frame transform, interpolation, normalization, positive-count condition, and sample standard deviation |
| `analysis/hmt_inference/RunShapeLikelihood.C` | nine `EnergyRange.C` macros plus the aggregation section of `SystemError/LikeAll.cpp` | parameterized ROOT I/O and nine-spectrum aggregation |
| `analysis/hmt_inference/DisplayTables.hh` and `GenerateDisplayTables.C` | the 4 MeV export section of `SystemError/LikeAll.cpp` | independent experiment/systematic/theory display-table generation with explicit historical-error compatibility mode |
| `scripts/run_display_tables.py` | no historical numerical replacement; new execution wrapper | input identity recovery, hash registration, two table-shape checks, and run metadata |
| `analysis/hmt_inference/CompareHistoricalLikelihood.C` | nine saved `SpectrumAndLikeFunc.root` outputs | explicit old--new vector comparison with the overwritten center identified separately |
| `scripts/run_hmt_likelihood.py` | no historical numerical replacement; new execution wrapper | fixed-order validation, path resolution, SHA-256 registration, and one-command invocation |
| `analysis/hmt_inference/fit_hmt_likelihood.py` | the likelihood-fit part of `SystemError/FigDraw.ipynb` | 5--35% weighted quadratic fit, scaled coefficient covariance, vertex propagation, likelihood-drop intervals, and no-HMT fitted-boundary significance |
| `plotting/plot_hmt_likelihood.py` | the final likelihood-only figure cell of `SystemError/FigDraw.ipynb` | nine likelihood points, the shared validated quadratic fit, and 1-, 3-, and 5-sigma interval guides |
| `RunFastBackgroundInference.C` and `FastBackgroundInference.hh` | `RemoveSSDM2/HMTRatio/PreCom.C` and `EnergyRange.C` | direct production of the separate 4 MeV display tables and 2 MeV nine-point likelihood from validated M11 `histDiff`; historical statistical-error Jacobian corrected explicitly |
| `scripts/run_fast_background_inference.py` | new execution wrapper around the migrated contract | M11 handoff validation, ROOT invocation, and hash-bound output registration |
| `scripts/compare_fast_background_products.py` | registered `PreCom.C` text tables and `EnergyRange.C` ROOT output | explicit direct-versus-historical comparison with the historical error-column Jacobian handled only for comparison |
| `plotting/plot_fast_background_cross_check.py` | `RemoveSSDM2/HMTRatio/TheoreticalExpDraw.ipynb` and the likelihood drawing in `EnergyRange.C` | one horizontal figure combining the fast-coincidence spectrum comparison and nine-point likelihood |

`PreCom.C` remains excluded because it is an early five-point diagnostic. The
later center `EnergyRange.C` state also contains an energy-range scan with
`RebinNum=1`; that scan is not migrated as the production likelihood. The
portable implementation instead uses the recovered publication configuration
shared by the eight saved `RebinNum=2` system-variation macros.

`SystemError/LikeAll.cpp` has two distinct historical roles. Its likelihood
aggregation and its 4 MeV theory--experiment display-table export are now
migrated as separate calculations; the latter is not part of the formal 2 MeV
likelihood. The historical display export transformed the experimental counts
but not their statistical errors. The portable launcher defaults to the
consistent transformed error and retains an explicit historical mode for
reference-table comparison. The final weighted
quadratic fit from `FigDraw.ipynb` is also migrated and numerically validated.
The same implementation evaluates the fitted curve at 0%, records
`q0 = 2 [ell(R_hat) - ell(0)]`, and closes the publication-level no-HMT
significance statement.

Historical `HMTRatio/HMTCL.C` and `HMTCLtest.C` perform an earlier 10000-sample
multinomial comparison between fixed theory curves with 1 MeV rebinning and
scanned energy ranges. `Lookelsewhere/EnergyRange.C` and `elseErrorCal.cpp`
study the stability of the inferred HMT fraction under energy-range changes.
These programs remain provenance evidence but are not migrated as the final
no-HMT significance prescription.

`DetFilter/ReadMatrix.C` only reads one matrix row after closing the source
file. The migrated inspection program validates a supplied matrix without
changing it. Matrix production is intentionally outside the repository's
reproducibility boundary.

The later `ReadBUUSave.C` divided the center-of-mass source density by the
Doppler factor while converting it to the laboratory response grid.  The
earlier `LorentzTrans/MDI_HMT20.C` multiplied by the same factor, consistent
with the inverse of the published laboratory-to-center-of-mass density
transformation.  This is an energy-independent amplitude difference and
cancels in the normalized shape likelihood.  The migrated code uses the
integral-preserving convention and records the transform in the ROOT output.

The formal 130 by 130 matrix, all nine 300-point IBUU spectra, and the
historical nine-entry output were registered by SHA-256 and checked with ROOT
6.28/04. In 10--100 MeV the normalized folded shapes agree to machine
precision. Their unnormalized integral ratio is the same `1.04631^2` for all
nine candidates, directly confirming that the historical discrepancy is a
constant Jacobian convention rather than a response-shape difference. The
historical `counts_cm` and `counts_lab` branches are identical in every entry,
as predicted by the source-code branch binding.

The fast-coincidence cross-check is an independent downstream branch. Its
signal and random-coincidence windows and SSD M2 exclusion are owned by M11 of
the separate calibration/reconstruction repository. The direct inference
entry validates that handoff and consumes the same registered response-folded
theory tree as the main likelihood. The plotting script then preserves the
historical unweighted fit over 5--35% and displays that fitted curve over the
complete 0--40% scan so that the fit and display domains remain explicitly
distinct.

The historical display producer multiplies the five representative theory
curves by `1.7e9 * 4`. The historical likelihood macro contains a different
`1.8e9` multiplier, but every theory curve is divided by its own selected-range
sum before the logarithmic likelihood is evaluated, so that common amplitude
factor cancels exactly. The direct implementation therefore exposes the
`1.7e9` per-MeV scale only for the display table and applies no amplitude scale
to the shape likelihood.
