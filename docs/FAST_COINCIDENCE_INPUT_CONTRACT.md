# Fast-coincidence input contract

The fast-coincidence cross-check begins from the detector-level spectrum
produced by M11 of the separate calibration/reconstruction repository. The
stable contract ID is
`cshine.gamma.fast-coincidence-observed-spectrum.v1`.

## Required producer package

```text
fast/
├── spectrum_110.root
└── observed_spectrum_handoff.json
```

The JSON descriptor binds the relative ROOT filename to its size and SHA-256
and declares `histDiff` as a laboratory-frame `TH1D` with 200 one-MeV bins over
0--200 MeV. It also freezes the equal-width time windows, SSD M2 exclusion,
central/side core selection, side-core veto requirement, subtraction scale,
stored-error meaning, retained flow bins, and allowed negative bins.

The direct inference launcher validates the handoff before any physics
calculation. The validator can also be run independently:

```bash
python3 scripts/validate_fast_background_handoff.py \
  --handoff /path/to/m11/fast/observed_spectrum_handoff.json \
  --output results/fast_background/handoff_validation.json
```

The validator checks the versioned fields, safe relative path, file size, and
SHA-256. It does not infer or modify event selections, histogram contents, bin
errors, energy frame, or ROOT object name. The producer's ROOT/C++ synthetic
tests establish the object schema; the downstream inference reader must still
reject a missing or incompatible `histDiff` object when numerical production
is migrated.

## Scientific responsibility boundary

The producer repository owns calibration, time correction, event
reconstruction, SSD M2 exclusion, timing-window selection, veto selection,
random-window subtraction, and the detector-level laboratory-frame spectrum.

This repository owns the subsequent laboratory-to-center-of-mass convention,
external response-folded theory, 2 MeV shape likelihood over 35--100 MeV, the
unweighted 5%--35% quadratic fit, and the 4 MeV comparison display. IBUU source
spectra and the detector response matrix remain external physics inputs.

Run the direct downstream calculation with the same registered folded-theory
tree used by the main likelihood:

```bash
python3 scripts/run_fast_background_inference.py \
  --handoff /path/to/m11/fast/observed_spectrum_handoff.json \
  --theory /path/to/BUUcurves.root \
  --theory-sha256 f29a368a804933b9cc99ad671d5c9d47240e939528a71c86b29a35383ba67c85 \
  --output results/fast_background/direct
```

The calculation produces a corrected three-column 4 MeV experiment table, a
six-column five-curve display table, a nine-point 2 MeV likelihood table, an
explicit nonpositive-bin report, and hash-bound run metadata. The display
table and likelihood are calculated independently from the same validated
`histDiff`; the 4 MeV display binning never enters the 2 MeV likelihood.

The direct implementation and data-independent contract test are complete.
A real M11 handoff has also been rerun through this entry under ROOT 6.28/04
and compared with the three registered historical derived products. The 4 MeV
experiment and theory display tables agree within `4.4e-6` relative
precision; the nine absolute log-likelihood values agree within `1.37e-12`.
The contract is numerically closed from the versioned M11 product and
registered folded-theory input to the downstream tables and likelihood. Raw
data production and IBUU calculation remain external responsibilities.
