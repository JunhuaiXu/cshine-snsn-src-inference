# Short-range-correlation inference from CSHINE Sn+Sn gamma spectra

This project organizes the forward-model analysis used to constrain the
high-momentum-tail fraction in $^{124}$Sn from bremsstrahlung gamma-ray spectra
measured in $^{124}$Sn+$^{124}$Sn collisions at 25 MeV/nucleon.

The repository is independent of the experimental calibration and
reconstruction project. It consumes external IBUU source spectra, a documented
detector response matrix, and the detector-level gamma spectra produced by the
calibration project.

## What this repository covers

| Stage | Main public entry | Result |
|---|---|---|
| IBUU-output post-processing | `analysis/ibuu_postprocessing/` | source-spectrum, model-input, and momentum-distribution comparisons |
| Detector-response folding | `analysis/response_folding/` | inspected response and nine frame-explicit folded spectra |
| Central HMT inference | `scripts/run_hmt_likelihood.py` | nine-spectrum likelihood, experimental-variation spread, and nonpositive-bin report |
| Final result and figures | `scripts/run_display_tables.py`, `fit_hmt_likelihood.py`, `plotting/` | 4 MeV display tables, weighted fit, likelihood intervals, no-HMT test, and figures |
| Fast-coincidence cross-check | `scripts/run_fast_background_inference.py` | independent 4 MeV display and 2 MeV likelihood products from a versioned M11 handoff |

The IBUU calculations, response-matrix generation, and experimental-spectrum
reconstruction remain external. Given the registered downstream inputs, the
response folding, central likelihood, final fit, display tables, and
fast-coincidence cross-check have passed numerical comparisons under ROOT
6.28/04. Exact evidence levels and tolerances are recorded in
[`docs/REPRODUCIBILITY_STATUS.md`](docs/REPRODUCIBILITY_STATUS.md) and
[`docs/THESIS_RESULT_MAP.md`](docs/THESIS_RESULT_MAP.md).

## Layout

```text
analysis/ibuu_postprocessing/  ROOT macros for IBUU-output post-processing
analysis/response_folding/      matrix inspection and forward folding
analysis/hmt_inference/         published spectral-shape likelihood
plotting/                      independent publication/thesis figure scripts
config/                        example manifests with explicit scale factors
data/                          external inputs; ignored by Git
results/                       generated outputs; ignored by Git
docs/                          provenance, data contracts, and validation state
scripts/                       execution wrappers and unified checks
tests/                         data-free C++/Python and synthetic ROOT tests
REPRODUCE.md                   current command sequence
requirements.txt               public Python dependencies
LICENSE                        BSD 3-Clause terms
CITATION.cff                   software and associated-paper citation metadata
```

## Quick start

Install the public Python dependencies, then run the complete data-free
repository check:

```bash
python3 -m pip install -r requirements.txt
python3 scripts/run_checks.py
```

This validates the publication boundary and documentation coverage, compiles
every Python source, smoke-tests every command-line `--help` entry, runs the
Python and ROOT-independent C++ tests, and runs the two synthetic ROOT tests
when a working ROOT installation is detected. Use `--root require` in a
release environment where omission of the ROOT tests must be fatal.
GitHub Actions runs the same entry with `--root skip`; the release-level ROOT
tests remain covered by the registered ROOT 6.28/04 validation environment.

For the shortest path through the published central inference, prepare the
nine-spectrum manifest and registered folded-theory ROOT file, then follow
Steps 9--11 of [`REPRODUCE.md`](REPRODUCE.md). Steps 2--8 document supporting
theory post-processing and response-folding closure; they are not prerequisites
when the registered `BUUcurves.root` product is already available.

```bash
cp config/experiment_spectra.example.tsv config/experiment_spectra.tsv
# Edit only the paths and optional SHA-256/size fields in the working manifest.
```

Working manifests under `config/` are ignored by Git; only `*.example.tsv`
templates are public.

The likelihood has one public entry:

```bash
python3 scripts/run_hmt_likelihood.py \
  --spectra config/experiment_spectra.tsv \
  --theory data/reference/BUUcurves.root \
  --output results/hmt_likelihood \
  --theory-sha256 f29a368a804933b9cc99ad671d5c9d47240e939528a71c86b29a35383ba67c85
```

The independent 4 MeV display tables are generated after that command:

```bash
python3 scripts/run_display_tables.py \
  --likelihood-summary results/hmt_likelihood/likelihood_summary.root \
  --theory data/reference/BUUcurves.root \
  --output results/hmt_display_tables \
  --theory-sha256 f29a368a804933b9cc99ad671d5c9d47240e939528a71c86b29a35383ba67c85
```

The final fit and no-HMT fitted-boundary test are then run on the generated
two-column table:

```bash
python3 analysis/hmt_inference/fit_hmt_likelihood.py \
  --input results/hmt_likelihood/flikeDATA.txt \
  --output results/hmt_likelihood/final_fit
```

The corresponding likelihood figure is generated from the same table and
shared fit implementation:

```bash
python3 plotting/plot_hmt_likelihood.py \
  --input results/hmt_likelihood/flikeDATA.txt \
  --output results/hmt_likelihood/final_fit/hmt_likelihood.pdf \
  --metadata results/hmt_likelihood/final_fit/hmt_likelihood_figure.json
```

The independent fast-coincidence downstream products are generated directly
from the M11 handoff and the registered folded-theory tree:

```bash
python3 scripts/run_fast_background_inference.py \
  --handoff /path/to/m11/fast/observed_spectrum_handoff.json \
  --theory /path/to/BUUcurves.root \
  --theory-sha256 f29a368a804933b9cc99ad671d5c9d47240e939528a71c86b29a35383ba67c85 \
  --output results/fast_background/direct
```

Authorized users can compare those outputs with the registered historical
products using `scripts/compare_fast_background_products.py`; the command and
required inputs are documented in [`REPRODUCE.md`](REPRODUCE.md). The program
writes a hash-bound JSON comparison record and fails when any tolerance is
exceeded.

Render those corrected products with:

```bash
python3 plotting/plot_fast_background_cross_check.py \
  --experiment results/fast_background/direct/ExpDATA.txt \
  --theory results/fast_background/direct/BUUDATA.txt \
  --likelihood-table results/fast_background/direct/likelihood_values.tsv \
  --statistical-error-divisor 1 \
  --output results/fast_background/fast_background_cross_check.pdf \
  --metadata results/fast_background/fast_background_cross_check.json
```

## Reproducibility boundary

No IBUU output, experimental data, ROOT file, response matrix, PDF, or PNG is
distributed in this repository. The source tree can be inspected and the
Python scripts can be syntax-checked without external data. Numerical
reproduction requires the inputs described in [`data/README.md`](data/README.md).

Exact input hashes are in
[`docs/REGISTERED_INPUTS.md`](docs/REGISTERED_INPUTS.md), the full source and
method boundary is in [`docs/PROVENANCE.md`](docs/PROVENANCE.md), and the
documentation index is [`docs/README.md`](docs/README.md). Generated data and
figures belong under `data/` and `results/` and remain untracked.

## Citation

Please identify the software commit and cite both relevant experimental and
physics analyses. Machine-readable metadata is provided in `CITATION.cff`:

```bibtex
@article{Xu2025SRC,
  author  = {Xu, Junhuai and others},
  title   = {Precise Measurement of Short-Range Correlations in Nuclei from
             Bremsstrahlung Gamma-Ray Emission in Low-Energy Heavy-Ion
             Collisions},
  journal = {Physical Review Research},
  volume  = {7},
  number  = {4},
  pages   = {043174},
  year    = {2025},
  doi     = {10.1103/jw1p-36pb}
}

@article{Xu2026SnSnGamma,
  author  = {Xu, Junhuai and others},
  title   = {Experimental Study of Bremsstrahlung Gamma-Ray Emission and
             Short-Range Correlations in {$^{124}$Sn+$^{124}$Sn} Collisions
             at 25 MeV/Nucleon},
  journal = {Physical Review C},
  volume  = {113},
  number  = {4},
  pages   = {044613},
  year    = {2026},
  doi     = {10.1103/dhz2-nl56}
}
```

## License

The source code is released under the BSD 3-Clause License. External
experimental data, IBUU spectra, response matrices, historical ROOT products,
and thesis figures are not distributed by this repository and are not covered
by this software license.
