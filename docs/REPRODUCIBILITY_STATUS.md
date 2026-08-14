# Reproducibility status

## Completed

- historical `BUUCal` files have been assigned to their physical stages;
- public code contains no server-absolute path;
- external two-column and CSV input contracts are documented;
- the ROOT readers now fail explicitly on missing or malformed inputs;
- normalization factors for generic comparisons are explicit manifest values;
- the final three-panel layout is available as a standalone Python script;
- the response matrix is loaded with explicit ROOT ownership and type checks;
- matrix row and column sums can be exported without changing normalization;
- nine HMT source spectra can be transformed, folded, and stored with
  unambiguous frame-specific branch names;
- the formal response matrix, nine source spectra, and historical folded output
  are registered by file size and SHA-256;
- the migrated and historical normalized folded shapes agree to machine
  precision over 10--100 MeV for all nine HMT candidates;
- a synthetic ROOT test covers identity folding, interpolation, and the
  published Doppler factor.
- the final theory--experiment plotting cell is available as a standalone
  script with explicit four- and six-column input contracts;
- the final theory--experiment plotting program has been run from registered
  table hashes; the corrected 4 MeV experiment table changes only the
  statistical-error column, and the resulting PDF is adopted in the thesis.
- the independent 4 MeV table generator consumes the registered nine spectra
  and folded-theory tree, validates fixed source roles, and writes complete
  input/output metadata;
- its historical-compatibility mode reproduces both publication tables within
  their printed precision, while the corrected mode changes only the
  experimental statistical-error column by `1/1.04631`;
- the corrected Section 5.5.1 figure is registered by SHA-256 and has replaced
  the historical-statistical-error version without changing central values,
  systematic uncertainties, theory curves, or likelihood results;
- one parameterized entry validates and registers the frozen order of the
  center spectrum and eight experimental variations;
- the published 2 MeV, 35--100 MeV shape-likelihood calculation and the
  eight-variation sample standard deviation are implemented without nine
  duplicated macros;
- pure C++ tests cover rebinning, frame transformation, amplitude cancellation,
  the positive-effective-count condition, full-range theory normalization, and
  the denominator-seven sample standard deviation;
- the ROOT macro passes header-level C++14 syntax checking, and the synthetic
  ROOT I/O test passes under ROOT 6.28/04;
- the unified likelihood entry has been run on all nine registered spectra;
  no formal 35--100 MeV bin is excluded by the historical positive-count
  condition;
- the eight preserved historical variation outputs reproduce identical
  50-point experimental vectors and absolute log-likelihood values to within
  `1.82e-12`;
- the consolidated central likelihood and denominator-seven systematic spread
  reproduce the historical rounded text output;
- the final 5--35% weighted quadratic fit, scaled coefficient covariance,
  vertex propagation, and likelihood-drop intervals reproduce 20.1209%,
  2.0972 percentage points, and 0.3759 percentage points in both NumPy 1.17.4
  and NumPy 1.26.0.
- the same fit evaluates the no-HMT physical boundary explicitly, giving
  `q0 = 92.0460`, `Z = 9.5941`, and a five-sigma lower crossing at 9.6348%;
  this reproduces the publication-level statement greater than five sigma.
- the independent fast-coincidence spectrum comparison and its nine-point
  likelihood are combined by one Python entry without changing the prepared
  products; the historical environment reproduces 18.0482% and a
  2.7568-percentage-point one-sigma half-width.
- the M11 fast-spectrum handoff has a versioned producer descriptor and a
  data-independent consumer validator that checks the artifact identity and
  complete selection/schema contract without exposing private paths.
- the validated M11 `histDiff` now has a direct downstream implementation for
  the corrected 4 MeV display tables and independent 2 MeV likelihood; its
  pure C++ contract test and ROOT-header syntax check pass. The local ROOT 6.24
  interpreter cannot execute it because its precompiled modules are
  incompatible with the current macOS SDK; no code workaround was introduced.
- the direct producer has been run from a real M11 handoff under ROOT 6.28/04;
  its experiment and theory display tables agree with the registered
  historical text products within `4.4e-6` relative precision, while all nine
  absolute log-likelihood values agree with the historical ROOT vector within
  `1.37e-12`.
- the direct products reproduce a likelihood vertex of `18.0481751934%` and a
  one-sigma half-width of `2.7567529275` percentage points, and the directly
  generated figure is adopted in Thesis Section 5.6.

## External-input boundary

- IBUU curve production is performed by collaborators and is not migrated here;
- numerical reruns require the external `average.fpho`, `Parameter_*.txt`, and
  momentum-distribution tables;
- the adopted thesis model-dependence figure has already been redrawn, so no
  new replacement is generated in this stage;
- the response matrix is an external physics input and its production code is
  out of scope; the adopted file and its stored, non-unit column sums are now
  registered without altering the matrix;
- the registered historical output is a validation reference, not a data file
  distributed by this repository.
- generated `ExpDATA.txt` and `BUUDATA.txt` tables are derived analysis
  products and are not distributed; their 4 MeV calculation remains separate
  from the 2 MeV likelihood. The historical experiment-table error column
  omitted the center-of-mass count-density Jacobian; the generator defaults to
  the corrected value and provides an explicit historical mode.
- all nine experimental spectra remain external, but their formal versions are
  registered by public-safe role, size, and SHA-256.

## Release readiness

The final privacy and publication-boundary audit passed. BSD 3-Clause
licensing, `CITATION.cff`, tested-environment documentation, a thesis-result
map, and data-free GitHub Actions are present. The unified
`scripts/run_checks.py --root require` entry passed under ROOT 6.28/04,
Python 3.6.9, and Ubuntu C++ 9.4.0; GitHub Actions runs the same entry with
ROOT explicitly skipped. The source-tree audit also requires the public data
and result ignore rules, rejects symbolic links and macOS metadata, and checks
the complete set of public entry points, manifests, tests, and navigation
documents. It additionally requires every C++/ROOT/Python source and test file
to be named in the Markdown documentation; the unified check smoke-tests the
`--help` interface of every public Python command.

The current state is therefore **IBUU-output post-processing, detector-response
folding, nine-spectrum shape likelihood, experimental-variation aggregation,
final weighted fitting, fitted-boundary no-HMT significance, the 4 MeV
main-display tables, and the fast-coincidence producer/consumer branch
numerically closed from registered inputs to thesis figures**. The public
repository is available at
<https://github.com/JunhuaiXu/cshine-snsn-src-inference>. The dissertation
citation identifies the exact public commit used for its code description and
numerical validation record.
