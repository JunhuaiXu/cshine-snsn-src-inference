# External input data

All files in this directory are external and ignored by Git.

## IBUU photon spectra

Each `average.fpho` file is whitespace-delimited and contains at least two
numeric columns:

```text
E_gamma_cm_MeV  d2P_dE_dOmega_per_MeV_sr
```

Rows beginning with `#` and blank rows are ignored by the migrated readers.

## Model-input-sensitivity tables

The Python figure script expects the historical column order:

- `Parameter_b.txt`: five `(energy, probability)` pairs for
  $b=0$--$5$ fm, $b=0$ fm, $b=5$ fm, $b=9$ fm, and $b=0$--$9$ fm;
- `Parameter_MDI.txt`: five pairs for MDI and SBKD with
  $\sigma=7/6,4/3,2,2.77$;
- `Parameter_x.txt`: three pairs for $x=-1,0,1$.

The plotted values are used exactly as supplied. The theory tables are external
inputs prepared from collaborator calculations. According to the publication,
non-reference curves were normalized to the relevant reference spectrum before
plotting; that theory-side preparation is outside this repository.

## Momentum-distribution CSV files

Both files have a header and three comma-separated columns:

```text
k_fm-1,proton_nk_fm3,neutron_nk_fm3
```

## Detector response matrix

The response-folding stage expects an external ROOT file containing
`matrix_total` as `TMatrixT<double>`.  The published analysis uses a
$130\times130$ matrix on 1 MeV incident- and reconstructed-energy grids from
1 to 130 MeV.  Code consumers use rows for reconstructed energy and columns
for incident energy.

The response matrix is an external physics input; its generation program is
outside this repository. Before numerical use, verify the file against
`../docs/REGISTERED_INPUTS.md` and run `InspectResponseMatrix.C`. Do not force
column sums to one. The registered matrix has column sums between 0.00125291
and 0.00332028, and the published analysis consumes these stored response
weights directly.

## Prepared theory--experiment plotting tables

The published comparison plot consumes two derived text tables:

```text
ExpDATA.txt: energy_cm, experimental_counts, statistical_error, systematic_error
BUUDATA.txt: energy_cm, folded_HMT0, folded_HMT10, folded_HMT20,
             folded_HMT30, folded_HMT40
```

The preferred portable route generates both tables with
`scripts/run_display_tables.py` from the consolidated nine-spectrum registry
and the registered folded-theory tree. The historical
`SystemError/LikeAll.cpp` products remain comparison references. `BUUDATA.txt`
already includes the selected display scale; the Python plotting program must
not normalize or rescale either table again.

## Fast-coincidence background cross-check products

The preferred upstream input is the versioned M11 package documented in
[`../docs/FAST_COINCIDENCE_INPUT_CONTRACT.md`](../docs/FAST_COINCIDENCE_INPUT_CONTRACT.md):
`spectrum_110.root:histDiff` plus `observed_spectrum_handoff.json`. The ROOT
spectrum is a detector-level laboratory-frame result; this repository must not
repeat or reinterpret its event selections.

The preferred portable route passes the handoff descriptor and the registered
folded-theory ROOT file to `scripts/run_fast_background_inference.py`. It
creates corrected display and likelihood products under `results/`; those
generated files remain ignored by Git.

The three files below are historical downstream products retained only for
numerical comparison. They are not the preferred cross-repository handoff.

The alternative beam-on background analysis uses three prepared products:

```text
ExpDATA.txt: energy_cm, experimental_counts,
             historical_untransformed_statistical_error
BUUDATA.txt: energy_cm, folded_HMT0, folded_HMT10, folded_HMT20,
             folded_HMT30, folded_HMT40
SpectrumAndLikeFunc.root:
  treeSysErr:FLikeValue, one entry containing nine values for HMT 0--40%
```

The spectrum table already uses 4 MeV display bins and includes the historical
common display scale in the theory columns. The likelihood vector is produced
separately with 2 MeV bins over 35--100 MeV. These files are derived analysis
products, not raw data, and are not distributed. Their identities must be
recorded before generating the combined cross-check figure. The historical
producer omitted the count-density Jacobian from the third experiment column;
the dedicated plotting entry divides that column by `1.04631` and records
the transformation in its JSON metadata.

## Detector-level spectra for the HMT likelihood

The likelihood consumes exactly nine ROOT files listed in
`config/experiment_spectra.example.tsv`. Every file must contain

```text
histDiff: TH1D, 200 bins, 0--200 MeV, 1 MeV per bin
```

The center input is the 0308 linear-calibration spectrum. The remaining eight
rows are the frozen combinations of 0303/0305 dates and Linear/THU02/THU04
high-energy relations. Row order, role, date, and relation are validated before
ROOT is invoked. Bin errors and flow bins remain in the source files, but the
published shape likelihood uses the bin contents after rebinning by two.

The theory input is the registered `reference/BUUcurves.root:tree`, using
`energies_cm`, `counts_cm`, and `HMT_rate`. The launcher records SHA-256 and
file size for every experimental file and the theory file in the ignored
runtime output directory.

## Data integrity

For a numerical reproduction, record the source location, file size,
modification time, and SHA-256 digest outside the public repository before
running the analysis.
