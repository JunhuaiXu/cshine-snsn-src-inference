# Generated results

Generated ROOT files and figures belong in this directory and are ignored by
Git. Do not commit publication PDFs or data-derived outputs.

The response-folding stage normally creates:

- `response_matrix_summary.tsv`: matrix dimensions and row/column sums;
- `folded_hmt_spectra.root`: nine detector-level theoretical spectra;
- `folded_shape_comparison.tsv`: per-HMT comparison with a registered
  historical reference output.
- `filtered_theory_experiment.pdf`: rendering of prepared experimental and
  detector-filtered theory tables.
- `hmt_likelihood/registered_spectra.tsv` and `run_metadata.json`: resolved
  runtime inputs, hashes, versions, and configuration;
- `hmt_likelihood/<spectrum_id>/SpectrumAndLikeFunc.root`: the nine
  historical-schema per-spectrum outputs;
- `hmt_likelihood/likelihood_summary.root`: consolidated nine-spectrum and
  aggregate trees;
- `hmt_display_tables/ExpDATA.txt`: 25-by-4 experimental display table;
- `hmt_display_tables/BUUDATA.txt`: 99-by-6 selected folded-theory table;
- `hmt_display_tables/display_table_metadata.json`: input identities,
  display configuration, compatibility mode, output shapes, and hashes;
- `hmt_likelihood/flikeDATA.txt`: central relative likelihood and systematic
  standard deviation in the historical two-column format;
- `hmt_likelihood/likelihood_values.tsv`: long-form absolute and relative
  likelihood values and theory normalizations;
- `hmt_likelihood/nonpositive_bins.tsv`: every selected experimental bin
  omitted by the historical `n_i > 0` condition.
- `hmt_likelihood/final_fit/hmt_fit_summary.json`: complete weighted quadratic
  fit, covariance, vertex, interval, fitted-boundary null value, `q0`, `Z`,
  five-sigma decision, software, and input metadata;
- `hmt_likelihood/final_fit/hmt_confidence_intervals.tsv`: 1-, 3-, and 5-sigma
  likelihood-drop crossings.
- `hmt_likelihood/final_fit/hmt_likelihood.pdf`: the nine likelihood points,
  shared validated quadratic fit, and interval guides;
- `hmt_likelihood/final_fit/hmt_likelihood_figure.json`: optional input/output,
  software, fit, and interval provenance for the figure.
- `fast_background/direct/ExpDATA.txt`: corrected 25-by-3 experimental display
  table generated from the validated M11 handoff;
- `fast_background/direct/BUUDATA.txt`: 99-by-6 folded-theory display table;
- `fast_background/direct/likelihood_values.tsv`: independent nine-point,
  2 MeV shape-likelihood result;
- `fast_background/direct/nonpositive_bins.tsv`: selected nonpositive bins;
- `fast_background/direct/run_metadata.json`: input identities, physics
  configuration, software environment, and output hashes;
- `fast_background/fast_background_cross_check.pdf` and the optional adjacent
  JSON record: combined spectrum and likelihood cross-check.

All are derived artifacts and must remain untracked.
