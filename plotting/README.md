# Plotting

## IBUU model-input sensitivity

`plot_ibuu_model_dependence.py` is the standalone replacement for the final
horizontal plotting cell in the historical `TheoreticalFigs/Drawing.ipynb`.

Input and output:

```text
Parameter_b.txt     --\
Parameter_MDI.txt   ----> plot_ibuu_model_dependence.py
Parameter_x.txt     --/             |
                                    `-> ibuu_model_dependence.pdf
```

The script validates the historical column order, monotonic energy axes, and
non-negative probabilities. It does not create, smooth, interpolate, or normalize
the collaborator-provided curves. The thesis figure has already been redrawn
and adopted; this entry is retained as its code provenance.

## Response-folded theory and experimental spectrum

`plot_filtered_theory_experiment.py` is the standalone migration of the final
figure cell in the historical `SystemError/TheoreticalExpDraw.ipynb`.

```text
ExpDATA.txt  -------\
                       -> plot_filtered_theory_experiment.py
BUUDATA.txt  -------/                 |
                                      `-> filtered_theory_experiment.pdf
```

`ExpDATA.txt` contains center-of-mass energy, central experimental counts,
statistical uncertainty, and systematic uncertainty. The formal corrected
table applies the same `1/1.04631` count-density Jacobian to the statistical
uncertainty as to the spectrum contents. `BUUDATA.txt` contains
center-of-mass energy followed by the five response-folded predictions for
`R_HMT = 0, 10, 20, 30, 40%`. Both files are generated upstream by the
historical `SystemError/LikeAll.cpp`; they are not raw inputs and are not
distributed.

The plotting script only renders those prepared values. It does not rebin,
normalize, fold spectra, choose the analysis interval, or calculate either
uncertainty. The unchanged script has rendered the corrected registered tables;
the resulting PDF is used in Thesis Section 5.5.1. Relative to the historical
display, only the statistical error bars are 4.426% smaller.

## HMT likelihood curve

`plot_hmt_likelihood.py` is the standalone migration of the final
likelihood-only cell in the historical `SystemError/FigDraw.ipynb`:

```text
flikeDATA.txt  ---> plot_hmt_likelihood.py
                           |---> hmt_likelihood.pdf
                           `---> optional JSON provenance record
```

The two columns of `flikeDATA.txt` are the central relative log-likelihood and
the denominator-seven standard deviation from the eight experimental-spectrum
variations. The script imports the same fitting function used by
`analysis/hmt_inference/fit_hmt_likelihood.py`, applies the published 5--35%
weighted quadratic fit, and marks likelihood drops of 0.5, 4.5, and 12.5 for
the 1-, 3-, and 5-sigma intervals. It performs no new likelihood calculation
and does not alter the nine input points or their uncertainties.

Run from the repository root after producing the likelihood table:

```bash
python3 plotting/plot_hmt_likelihood.py \
  --input results/hmt_likelihood/flikeDATA.txt \
  --output results/hmt_likelihood/final_fit/hmt_likelihood.pdf \
  --metadata results/hmt_likelihood/final_fit/hmt_likelihood_figure.json
```

The full-precision, numerically validated likelihood product has been used to
generate the figure adopted in Thesis Section 5.5.3.  The plotting style is
scaled for its final thesis width: it uses the compact
`Delta_0 ell(R_HMT)` label, enlarged points and interval guides, and an opaque
in-panel legend.  These display choices do not alter the shared fit result.

## Fast-coincidence background cross-check

`plot_fast_background_cross_check.py` combines the two numerical products of
the independent fast-coincidence analysis into one horizontal thesis figure:

```text
ExpDATA.txt  -------------------\
BUUDATA.txt  --------------------> plot_fast_background_cross_check.py
likelihood_values.tsv -----------/             |---> combined PDF
                                                 `---> optional JSON record
```

The preferred inputs are prepared directly from the versioned M11 handoff by
`scripts/run_fast_background_inference.py`. The likelihood table contains the
nine values for `R_HMT = 0, 5, ..., 40%`. The plotting script preserves the
historical separation
between the 4 MeV display spectrum and the 2 MeV, 35--100 MeV likelihood. It
performs the same unweighted quadratic fit over 5--35% as the historical
`EnergyRange.C` and displays that curve across the full 0--40% scan; it does
not repeat event selection, background subtraction,
response folding, rebinning, or likelihood calculation.

The direct producer validates the M11 `observed_spectrum_handoff.json` plus
adjacent `spectrum_110.root:histDiff` before ROOT calculation. The plotting
entry remains plotting-only and can also read the three registered historical
downstream products for numerical comparison.

The historical `ExpDATA.txt` already stores the center-of-mass energy and
count density, but `PreCom.C` copied the laboratory-frame bin error without
the corresponding Jacobian. The plotting entry therefore divides the third
column by `1.04631` by default, matching
`n_cm = n_lab / 1.04631`. The direct producer already applies the transformation,
so use `--statistical-error-divisor 1` for its output. Use the default
`1.04631` only with the registered historical experiment table.

```bash
python3 plotting/plot_fast_background_cross_check.py \
  --experiment results/fast_background/direct/ExpDATA.txt \
  --theory results/fast_background/direct/BUUDATA.txt \
  --likelihood-table results/fast_background/direct/likelihood_values.tsv \
  --statistical-error-divisor 1 \
  --output results/fast_background/fast_background_cross_check.pdf \
  --metadata results/fast_background/fast_background_cross_check.json
```

`--likelihood-root` remains available for the registered historical
`treeSysErr:FLikeValue` product. The historical
environment reproduces 18.0482% and a 2.7568-percentage-point one-sigma
half-width, which round to the published `(18.0 +/- 2.8)%` result used in
Thesis Section 5.6.  Both panel legends are kept inside reserved blank regions
of the axes, and the thesis-scale canvas enlarges markers and line samples;
the experiment table, theory curves, likelihood points, and fit remain
unchanged.
