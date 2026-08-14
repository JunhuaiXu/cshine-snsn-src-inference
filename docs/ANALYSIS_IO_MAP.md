# Analysis input-output map

| Stage | Input | Program | Output | Status |
|---|---|---|---|---|
| HMT source spectra | nine `average.fpho` files for $R_{\rm HMT}=0,5,\ldots,40\%$ | `PlotHmtSpectra.C` | comparison PDF | migrated; real inputs not rerun |
| arbitrary theory comparison | two-column spectra plus explicit TSV labels and scales | `PlotSpectrumSet.C` | comparison PDF | migrated; normalization remains caller-controlled |
| initial momentum distributions | collaborator-provided LFD and HMT CSV files | `PlotMomentumDistributions.C` | four-curve PDF | migrated; external input versions are not distributed |
| model-input sensitivity | collaborator-provided `Parameter_b.txt`, `Parameter_MDI.txt`, `Parameter_x.txt` | `plot_ibuu_model_dependence.py` | horizontal three-panel PDF | plotting code migrated; thesis figure already adopted |
| response inspection | registered external ROOT file containing `matrix_total` | `InspectResponseMatrix.C` | TSV dimensions and row/column sums | closed with the 130 by 130 formal matrix |
| detector folding | nine registered IBUU spectra plus `matrix_total` | `FoldHmtSpectra.C` | `folded_hmt_spectra.root:folded_spectra` | numerically run with the formal inputs |
| historical folding comparison | migrated folded tree plus registered `BUUcurves.root` | `CompareHistoricalFoldedSpectra.C` | per-HMT normalized-shape comparison TSV | closed at machine precision over 10--100 MeV |
| 4 MeV display-table generation | consolidated likelihood source registry, nine registered `histDiff` objects, and registered `BUUcurves.root` | `scripts/run_display_tables.py` and `GenerateDisplayTables.C` | 25-by-4 `ExpDATA.txt`, 99-by-6 `BUUDATA.txt`, JSON metadata | numerically closed under ROOT 6.28/04; historical-table mode agrees within printed precision, corrected mode changes only statistical errors |
| theory--experiment display | generated four-column `ExpDATA.txt` plus six-column `BUUDATA.txt` | `plot_filtered_theory_experiment.py` | comparison PDF | plotting-only stage; corrected table adopted in Thesis Section 5.5.1, with only the statistical error bars changed from the historical display |
| HMT shape likelihood | registered `BUUcurves.root:tree` plus the fixed manifest of nine `histDiff` objects | `scripts/run_hmt_likelihood.py` and `analysis/hmt_inference/RunShapeLikelihood.C` | nine `SpectrumAndLikeFunc.root` files, consolidated ROOT summary, `flikeDATA.txt`, long-form values, and nonpositive-bin report | numerically validated under ROOT 6.28/04; eight preserved historical variations agree to `1.82e-12` or better |
| final HMT fit | `flikeDATA.txt` from the migrated likelihood stage | `analysis/hmt_inference/fit_hmt_likelihood.py` | JSON fit/covariance record and TSV likelihood-drop intervals | numerically validated in NumPy 1.17.4 and 1.26.0; reproduces 20.1%, 2.1, and 0.4 percentage points after publication rounding |
| HMT likelihood figure | the same full-precision `flikeDATA.txt` | `plotting/plot_hmt_likelihood.py` | likelihood PDF and optional JSON provenance record | uses the shared validated fit implementation; adopted in Thesis Section 5.5.3 |
| fast-background direct inference | M11 `observed_spectrum_handoff.json` plus adjacent `spectrum_110.root:histDiff`; registered folded-theory `tree` | `scripts/run_fast_background_inference.py` → `RunFastBackgroundInference.C` | corrected 25-by-3 4 MeV experiment table, 99-by-6 theory table, nine-point 2 MeV likelihood, nonpositive-bin report, run metadata | validates the versioned producer contract; keeps 4 MeV display and 2 MeV likelihood calculations separate; ROOT 6.28/04 real-handoff comparison passed, with display-table relative differences below `4.4e-6` and absolute likelihood differences below `1.37e-12` |
| fast-background cross-check figure | direct or registered historical three-column experiment table, six-column folded-theory table, and nine-point likelihood table/ROOT vector | `plotting/plot_fast_background_cross_check.py` | horizontal spectrum/likelihood PDF and optional JSON record | use statistical-error divisor 1 for the corrected direct table; divisor 1.04631 only repairs the historical laboratory-frame error column; historical products reproduce 18.0482% and a 2.7568-point one-sigma half-width |
| fast-background cross-repository handoff validation only | M11 `observed_spectrum_handoff.json` plus adjacent `spectrum_110.root:histDiff` | `scripts/validate_fast_background_handoff.py` | hash-bound validation JSON | standalone form of the validation that is mandatory inside the direct inference launcher |
| no-HMT null-hypothesis significance | full-precision `flikeDATA.txt`; 5--35% fitted quadratic evaluated at 0% | `analysis/hmt_inference/fit_hmt_likelihood.py` | `hmt_fit_summary.json` fields for fitted null, `q0`, `Z`, and five-sigma decision | migrated and numerically closed; `q0=92.0460`, `Z=9.5941`, publication statement `>5 sigma` |

## Response-folding branch contract

| Branch | Frame and meaning | Length |
|---|---|---:|
| `source_energy_cm`, `source_density_cm` | external IBUU source spectrum | input-dependent |
| `response_input_energy_lab`, `response_input_density_lab` | source on the response input grid | matrix columns |
| `folded_energy_lab`, `folded_density_lab` | response-folded prediction | `retained_output_bins` |
| `folded_energy_cm`, `folded_density_cm` | folded prediction transformed to the comparison frame | `retained_output_bins` |

The migrated tree intentionally does not preserve the ambiguous historical
branch names `energies`, `counts`, `counts_lab`, and `counts_cm`.

## Shape-likelihood contract

The launcher fixes the center-plus-eight-variation order before ROOT runs and
records hashes in `results/`. The ROOT stage writes the historical
`treeSysErr:Counts_exp_cm,FLikeValue` schema for each spectrum and a separate
consolidated tree with selected and nonpositive bin indices. Theory
normalization uses every 35--100 MeV bin, whereas only bins with positive
experimental effective counts contribute to the logarithmic sum. The 2 MeV
likelihood binning is not shared with the 4 MeV theory--experiment display.
