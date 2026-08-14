# Spectrum-set manifests

Each non-comment row has three tab-separated fields:

```text
path    legend label    positive scale factor
```

Paths are resolved relative to the manifest. Scale factors are never derived
inside the plotting macro.

Copy an `*.example.tsv` file before editing it. Working `config/*.tsv`
manifests are ignored by Git because they may contain private data paths; only
the `*.example.tsv` templates belong in the public repository.

- `impact_parameter_legacy.example.tsv` preserves the two conditions read by
  the historical diagnostic macro; it is not the five-curve publication panel.
- `symmetry_energy.example.tsv` covers the three historical $x$ values.
- `initial_momentum_model.example.tsv` compares the HMT parameterization with
  the LFD input.
- `spectrum_set.example.tsv` is a minimal generic template.

## Nine-spectrum likelihood manifest

`experiment_spectra.example.tsv` is a separate, fixed-schema manifest for the
published likelihood. Its eight tab-separated columns are:

```text
order  spectrum_id  role  calibration_date  high_energy_relation  path  sha256  size_bytes
```

The nine rows and their order are part of the physics contract. Paths are
resolved relative to the manifest. Set `sha256` and `size_bytes` to `auto`
while preparing a local manifest; the launcher always computes and records
both. Replace either value with an expected digest or integer size to enforce
it before ROOT runs. Do not reuse the three-column generic spectrum manifest
for experimental data.
