# Reproduction guide: SRC forward modeling and HMT inference

## Requirements

- ROOT 6 for the C++ macros;
- Python 3.8 or newer;
- NumPy and Matplotlib from `requirements.txt`.

The current stage does not build or run the IBUU transport model.

Install the public Python dependencies with:

```bash
python3 -m pip install -r requirements.txt
```

## Reproduction routes

- **Repository verification without private data:** run Step 13.
- **Published central HMT inference from registered downstream inputs:**
  prepare the nine experimental spectra and `BUUcurves.root`, then run
  Steps 9--11. Steps 2--8 are not required when that registered folded-theory
  product is already available.
- **Response-folding closure:** run Steps 6--8 with the registered response
  matrix and nine IBUU source spectra.
- **Fast-coincidence background cross-check:** run Step 12 with the versioned
  M11 handoff and the same registered folded-theory product.

All commands are run from the repository root. Generated files belong under
`results/` and are intentionally ignored by Git.

## 1. Prepare external inputs

Place the external files under `data/` using the schemas in
[`data/README.md`](data/README.md). Generated outputs belong under `results/`.

## 2. Plot the nine high-momentum-tail source spectra

The default layout expected by the ROOT macro is

```text
data/ibuu/124Sn124Sn25MeV/IMD2/-1/0/average.fpho
data/ibuu/124Sn124Sn25MeV/IMD2/-1/5/average.fpho
...
data/ibuu/124Sn124Sn25MeV/IMD2/-1/40/average.fpho
```

Run:

```bash
root -l -b -q \
  'analysis/ibuu_postprocessing/PlotHmtSpectra.C("data/ibuu","results/ibuu_hmt_spectra.pdf")'
```

The macro plots the raw IBUU source probabilities. It does not apply a
detector response or normalize the candidate spectra to one another.

## 3. Plot an explicit set of theoretical spectra

Copy `config/spectrum_set.example.tsv`, replace its placeholder paths and
scale factors, and run:

```bash
root -l -b -q \
  'analysis/ibuu_postprocessing/PlotSpectrumSet.C("config/my_spectra.tsv","results/theory_comparison.pdf")'
```

The macro applies only the scale factor written in the manifest. It never
derives an implicit normalization from a bin-index range.

Ready-to-edit manifests for the historical impact-parameter diagnostic,
symmetry-energy comparison, and HMT/LFD comparison are provided under
`config/`. They preserve the external input paths used by the old macros while
keeping every scale factor explicit.

## 4. Plot the initial momentum distributions

```bash
root -l -b -q \
  'analysis/ibuu_postprocessing/PlotMomentumDistributions.C("data/momentum/Sn124.csv","data/momentum/Sn124_HMT15.csv","results/momentum_distributions.pdf")'
```

Each CSV must contain a header followed by `k,proton,neutron` columns.

## 5. Reproduce the three-panel model-input-sensitivity layout

```bash
python3 plotting/plot_ibuu_model_dependence.py \
  --impact data/model_dependence/Parameter_b.txt \
  --mean-field data/model_dependence/Parameter_MDI.txt \
  --symmetry data/model_dependence/Parameter_x.txt \
  --output results/ibuu_model_dependence.pdf
```

This command preserves the numerical values supplied in the three text files.
It performs no renormalization. The exact column order is documented in
`data/README.md`.

## 6. Inspect the detector response matrix

Place the registered ROOT file under `data/response/`.  It must contain a
`TMatrixT<double>` object named `matrix_total`.  Run:

```bash
root -l -b -q \
  'analysis/response_folding/InspectResponseMatrix.C("data/response/matrix_beam_target_130_nosat.root","matrix_total","results/response_matrix_summary.tsv")'
```

The report records the dimensions, value range, negative-element count, and
every row and column sum.  Inspecting the column sums is mandatory because the
program deliberately does not renormalize the matrix.

## 7. Fold the nine HMT source spectra

```bash
root -l -b -q \
  'analysis/response_folding/FoldHmtSpectra.C("data/ibuu","data/response/matrix_beam_target_130_nosat.root","results/folded_hmt_spectra.root","matrix_total",100,1.04631,false)'
```

The output tree is `folded_spectra`, with one entry for each
`hmt_percent = 0,5,...,40`.  Its vector branches are:

- `source_energy_cm`, `source_density_cm`: untouched external IBUU input;
- `response_input_energy_lab`, `response_input_density_lab`: source sampled on
  the response input grid after the center-of-mass-to-laboratory transform;
- `folded_energy_lab`, `folded_density_lab`: detector-level prediction in the
  laboratory frame;
- `folded_energy_cm`, `folded_density_cm`: the same prediction returned to the
  center-of-mass frame for comparison with the experimental spectrum.

Scalar branches record the HMT value, matrix dimensions, retained output-bin
count, and Doppler factor.  Existing output is not overwritten unless the last
argument is changed to `true`.  ROOT metadata objects also record the external
theory root, matrix file and object, transform contract, and output-schema
version.

## 8. Compare with the registered historical folding output

Place the historical reference file at `data/reference/BUUcurves.root`, then
run:

```bash
root -l -b -q \
  'analysis/response_folding/CompareHistoricalFoldedSpectra.C("results/folded_hmt_spectra.root","data/reference/BUUcurves.root","results/folded_shape_comparison.tsv",10.0,100.0)'
```

The report compares unit-area detector-level shapes for each HMT candidate in
the stated energy interval; the 10--100 MeV validation interval contains the
later 35--100 MeV inference interval. Raw integral ratios are retained
separately so that a reference-frame Jacobian convention cannot be mistaken
for a shape difference. The historical `counts_cm` branch is audited because the source
macro bound it to the `counts_lab` vector.

## 9. Run the nine-spectrum HMT shape likelihood

Copy `config/experiment_spectra.example.tsv` to a working manifest and replace
the nine placeholder paths. Do not change the row order, role, calibration
date, or high-energy relation. Optional expected SHA-256 and size values may be
added to the last two columns. Working non-example TSV manifests under
`config/` are ignored by Git so that resolved private paths are not committed.

First validate and register all files without invoking ROOT:

```bash
python3 scripts/run_hmt_likelihood.py \
  --spectra config/experiment_spectra.tsv \
  --theory data/reference/BUUcurves.root \
  --output results/hmt_likelihood \
  --theory-sha256 f29a368a804933b9cc99ad671d5c9d47240e939528a71c86b29a35383ba67c85 \
  --prepare-only
```

Remove the prepared output directory or rerun with `--overwrite`, then execute
the likelihood:

```bash
python3 scripts/run_hmt_likelihood.py \
  --spectra config/experiment_spectra.tsv \
  --theory data/reference/BUUcurves.root \
  --output results/hmt_likelihood \
  --theory-sha256 f29a368a804933b9cc99ad671d5c9d47240e939528a71c86b29a35383ba67c85 \
  --overwrite
```

The launcher computes SHA-256 and file size for every input, creates a runtime
manifest, and invokes one ROOT macro for all nine spectra. Inspect at least:

- `run_metadata.json` and `registered_spectra.tsv` for input identity;
- `nonpositive_bins.tsv` for the actual effect of the historical `n_i > 0`
  condition;
- `likelihood_values.tsv` for all absolute and relative likelihood values;
- `flikeDATA.txt` for the central curve and denominator-seven systematic
  spread;
- the nine `SpectrumAndLikeFunc.root:treeSysErr` objects and the consolidated
  `likelihood_summary.root` schema.

The command implements the likelihood and system-variation aggregation. The
following fit command performs the final weighted quadratic fit and the
no-HMT fitted-boundary test.

If historical `SpectrumAndLikeFunc.root` files are available, prepare a
four-column tab-separated manifest with
`order`, `spectrum_id`, `expectation`, and `path`, then run:

```bash
root -l -b -q \
  'analysis/hmt_inference/CompareHistoricalLikelihood.C("results/hmt_likelihood/likelihood_summary.root","config/historical_outputs.tsv","results/hmt_likelihood/historical_comparison.tsv",1e-8)'
```

Use `expected_match` for preserved variation outputs and
`known_overwritten` only for a documented historical overwrite. The comparison
checks both the 50-point experimental vectors and the nine absolute
log-likelihood values; it does not silently accept a mismatch that was expected
to match.

## 10. Generate and plot the theory--experiment comparison

After the preceding likelihood command has created `likelihood_summary.root`,
generate the independent 4 MeV display tables from the same registered nine
spectra and folded-theory tree:

```bash
python3 scripts/run_display_tables.py \
  --likelihood-summary results/hmt_likelihood/likelihood_summary.root \
  --theory data/reference/BUUcurves.root \
  --output results/hmt_display_tables \
  --theory-sha256 f29a368a804933b9cc99ad671d5c9d47240e939528a71c86b29a35383ba67c85
```

The default transforms the rebinned statistical uncertainty with the same
`1/1.04631` count-density Jacobian used for the experimental counts. Add
`--historical-statistical-errors` only when reproducing the historical text
table exactly. That compatibility mode does not define the preferred corrected
display.

Then render the comparison:

```bash
python3 plotting/plot_filtered_theory_experiment.py \
  --experiment results/hmt_display_tables/ExpDATA.txt \
  --theory results/hmt_display_tables/BUUDATA.txt \
  --output results/filtered_theory_experiment.pdf
```

`ExpDATA.txt` contains the center-of-mass energy, measured counts, statistical
uncertainty, and systematic uncertainty. `BUUDATA.txt` contains the energy and
five detector-filtered predictions for
$R_{\rm HMT}=0,10,20,30,40\%$. The plotting command performs no response
folding, rebinning, normalization, scaling, or uncertainty calculation. Those
operations belong to `GenerateDisplayTables.C`, which keeps the 4 MeV display
definition separate from the 2 MeV likelihood.

The migrated historical-compatibility tables agree with the registered
publication tables within their printed precision. The corrected mode changes
only the experimental statistical-error column; all 25 bin ratios between the
historical and corrected errors are exactly 1.04631.

## 11. Fit the final HMT likelihood curve

Run the frozen weighted quadratic fit on the two-column likelihood product:

```bash
python3 analysis/hmt_inference/fit_hmt_likelihood.py \
  --input results/hmt_likelihood/flikeDATA.txt \
  --output results/hmt_likelihood/final_fit
```

The program uses the seven points from 5% through 35%, NumPy weights
`1 / systematic_standard_deviation`, and `numpy.polyfit(..., cov=True)`. It
writes:

- `hmt_fit_summary.json`: input identity, software versions, fit points,
  coefficients, covariance, vertex, propagated vertex uncertainty, interval
  boundaries, fitted-boundary null value, `q0`, `Z`, five-sigma decision, and
  publication rounding;
- `hmt_confidence_intervals.tsv`: the 1-, 3-, and 5-sigma crossings obtained
  from likelihood drops 0.5, 4.5, and 12.5.

The validated full-precision likelihood gives a best fit of 20.1209%, a
one-sigma half-width of 2.0972 percentage points, and a propagated vertex fit
uncertainty of 0.3759 percentage points. These round to 20.1%, 2.1 percentage
points, and 0.4 percentage points. The fitted curve at 0% gives
`q0 = 92.0460193619985` and `Z = 9.594061671784193`; the five-sigma lower
crossing is 9.634760520426333%, so the program reports the publication-level
statement `>5 sigma`.

The scanned 0% point is the reference used to define the relative-likelihood
origin. It is retained in the JSON but is not substituted for the quadratic
fit evaluated at 0%. Historical `HMTCL.C` multinomial studies and the
`Lookelsewhere/` energy-range scan are separate early/stability studies, not
the production source of this final significance.

Generate the publication-style likelihood figure from the same full-precision
table and shared fit implementation:

```bash
python3 plotting/plot_hmt_likelihood.py \
  --input results/hmt_likelihood/flikeDATA.txt \
  --output results/hmt_likelihood/final_fit/hmt_likelihood.pdf \
  --metadata results/hmt_likelihood/final_fit/hmt_likelihood_figure.json
```

The optional JSON record stores the input and output hashes, software versions,
fit values, and interval definitions. The plot performs no independent fit or
likelihood calculation.

## 12. Produce and render the fast-coincidence background cross-check

The direct launcher validates the versioned M11 handoff, checks the adjacent
ROOT artifact size and SHA-256, and then generates the display and likelihood
products from `histDiff`:

```bash
python3 scripts/run_fast_background_inference.py \
  --handoff /path/to/m11/fast/observed_spectrum_handoff.json \
  --theory /path/to/BUUcurves.root \
  --theory-sha256 f29a368a804933b9cc99ad671d5c9d47240e939528a71c86b29a35383ba67c85 \
  --output results/fast_background/direct
```

When the registered historical products are available, validate the migration
explicitly rather than comparing plots by eye:

```bash
python3 scripts/compare_fast_background_products.py \
  --direct-directory results/fast_background/direct \
  --historical-experiment /path/to/historical/ExpDATA.txt \
  --historical-theory /path/to/historical/BUUDATA.txt \
  --historical-likelihood-root /path/to/historical/SpectrumAndLikeFunc.root \
  --output results/fast_background/direct_historical_comparison.json
```

The comparison applies the known `1/1.04631` correction only to the historical
error column, checks table shape and numerical tolerances, and fails on any
out-of-contract difference.

The calculation uses 4 MeV bins only for the spectrum display and 2 MeV bins
only for the 35--100 MeV likelihood. It writes corrected center-of-mass-frame
statistical errors. Render the result with no additional error Jacobian:

```bash
python3 plotting/plot_fast_background_cross_check.py \
  --experiment results/fast_background/direct/ExpDATA.txt \
  --theory results/fast_background/direct/BUUDATA.txt \
  --likelihood-table results/fast_background/direct/likelihood_values.tsv \
  --statistical-error-divisor 1 \
  --output results/fast_background/fast_background_cross_check.pdf \
  --metadata results/fast_background/fast_background_cross_check.json
```

The right panel reads the nine absolute log-likelihood values, subtracts the
0% point only for display, and applies the historical unweighted quadratic fit
over 5--35%; the fitted curve is displayed over the full 0--40% scan. The
registered inputs reproduce a vertex of 18.0482% and a
one-sigma half-width of 2.7568 percentage points. Those numerical values still
agree with the direct real-handoff run: display-table relative differences are
below `4.4e-6`, and the nine absolute log-likelihood values differ by at most
`1.37e-12`.

For strict comparison with the historical three-column table, use the
registered table and `--statistical-error-divisor 1.04631`; that option repairs
the historical omission only at plotting time.

## 13. Run the synthetic tests

The preferred repository-wide command is:

```bash
python3 scripts/run_checks.py
```

It checks the publication boundary and documentation coverage, compiles all
Python sources in an isolated cache directory, smoke-tests every public Python
command-line entry, runs every data-free Python and C++ test, and automatically
runs the ROOT tests only when a ROOT probe succeeds. For a release environment
that must include ROOT, use:

```bash
python3 scripts/run_checks.py --root require
```

The individual commands below remain documented for focused diagnosis.

The pure C++ test has no ROOT dependency:

```bash
g++ -std=c++14 -Wall -Wextra -Werror \
  tests/TestShapeLikelihood.cpp -o /tmp/TestShapeLikelihood
/tmp/TestShapeLikelihood
```

The direct fast-background transformation test is also ROOT-independent:

```bash
g++ -std=c++14 -Wall -Wextra -Werror \
  tests/TestFastBackgroundInference.cpp -o /tmp/TestFastBackgroundInference
/tmp/TestFastBackgroundInference
```

The independent 4 MeV display-table contract has a second data-free C++ test:

```bash
g++ -std=c++14 -Wall -Wextra -Werror \
  tests/TestDisplayTables.cpp -o /tmp/TestDisplayTables
/tmp/TestDisplayTables
```

The data-free final-fit test is:

```bash
python3 tests/test_hmt_likelihood_fit.py
```

The data-free fast-background fit test is:

```bash
python3 tests/test_fast_background_cross_check.py
python3 tests/test_fast_background_handoff.py
```

With a working ROOT installation, run the complete synthetic ROOT I/O test:

```bash
root -l -b -q 'tests/TestShapeLikelihoodRootIO.C()'
```

It creates temporary synthetic spectra, runs the same nine-spectrum entry,
generates both corrected and historical-compatible 4 MeV tables, and checks
the output trees, text products, and exact statistical-error ratio. It does
not use or validate the experimental data.

The existing response-folding test remains:

```bash
root -l -b -q 'tests/TestResponseFolding.C()'
```

This test checks identity-matrix folding, interpolation boundaries, and the
published Doppler factor.  It does not validate the unpublished numerical
response matrix.

## 14. Validate the source tree

The unified `scripts/run_checks.py` command already performs these checks. The
commands below are retained for focused diagnosis.

```bash
python3 -m py_compile plotting/plot_ibuu_model_dependence.py \
  plotting/plot_filtered_theory_experiment.py \
  plotting/plot_fast_background_cross_check.py \
  analysis/hmt_inference/fit_hmt_likelihood.py \
  tests/test_fast_background_cross_check.py \
  tests/test_hmt_likelihood_fit.py \
  scripts/run_hmt_likelihood.py \
  scripts/run_display_tables.py \
  scripts/run_fast_background_inference.py \
  scripts/validate_fast_background_handoff.py \
  scripts/check_repository.py
python3 scripts/check_repository.py
```

These checks do not establish numerical agreement with the published result.
