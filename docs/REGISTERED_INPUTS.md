# Registered numerical inputs and reference output

This registry identifies the exact external files used to close the
detector-response-folding stage. The files themselves are not distributed in
this repository. Paths below are relative to the layouts documented in
`data/README.md`; no internal server location is required by the public code.

## Detector response

| File | Size (bytes) | SHA-256 | ROOT object |
|---|---:|---|---|
| `response/matrix_beam_target_130_nosat.root` | 294996 | `9f7f162c0be21dca67e4d4bcddcd2fd6dc78648dbc928d7b09edf88f9ee7a476` | `matrix_total`, `TMatrixT<double>`, 130 by 130 |

The registered matrix has no negative elements. Its entries span
0--0.0015459 and its column sums span 0.00125291--0.00332028. The code
therefore consumes the stored response weights without renormalizing columns.
Rows represent reconstructed-energy bins and columns represent incident-energy
bins on the adopted 1 MeV grid.

## IBUU source spectra

Each file contains 300 two-column rows covering 1--300 MeV. The directory
label is the high-momentum-tail percentage.

| HMT (%) | Relative file | Size (bytes) | SHA-256 |
|---:|---|---:|---|
| 0 | `ibuu/124Sn124Sn25MeV/IMD2/-1/0/average.fpho` | 15000 | `2f4cc1df2fc71e7db98bc14e19571d8566f745b961aa93dcff30dbe00b65811e` |
| 5 | `ibuu/124Sn124Sn25MeV/IMD2/-1/5/average.fpho` | 15000 | `d266981d894d108dd51d5eaf3278fdd587b3c091b479259757c335c703f08579` |
| 10 | `ibuu/124Sn124Sn25MeV/IMD2/-1/10/average.fpho` | 15000 | `cb3b2385e78b5195878db2859fc7edb75e9909fec053290a8354437636c88fe4` |
| 15 | `ibuu/124Sn124Sn25MeV/IMD2/-1/15/average.fpho` | 15000 | `e30a7063bf5b752d44fe3ecac74124f3f6515ac3316271185b483c55d71d53c1` |
| 20 | `ibuu/124Sn124Sn25MeV/IMD2/-1/20/average.fpho` | 15000 | `d615778e159f465d76564404b91bf45e50cd45e0f49d237e4db1c10c7d9113bc` |
| 25 | `ibuu/124Sn124Sn25MeV/IMD2/-1/25/average.fpho` | 15000 | `47feb53e7f28110b7bd5451ef8f183ecc753eed47ca716bf99a56f65d942fa63` |
| 30 | `ibuu/124Sn124Sn25MeV/IMD2/-1/30/average.fpho` | 15000 | `0f69d8ccacbc7487846b649b4514d694de986f8c48c94a875685192b5aefb68a` |
| 35 | `ibuu/124Sn124Sn25MeV/IMD2/-1/35/average.fpho` | 15000 | `77afadec6e3c51b7c4960534915932a70835604b7031409965908fe9f847bb1e` |
| 40 | `ibuu/124Sn124Sn25MeV/IMD2/-1/40/average.fpho` | 15000 | `912e84bdbdba81c95af5835792dd96db488701492d5f9972f84f46bd400771d7` |

## Historical reference output

| File | Size (bytes) | SHA-256 | Role |
|---|---:|---|---|
| `reference/BUUcurves.root` | 68320 | `f29a368a804933b9cc99ad671d5c9d47240e939528a71c86b29a35383ba67c85` | nine-entry historical folding tree used only for migration validation |

The reference tree contains HMT values 0, 5, ..., 40 and 300 source points per
entry. Its `counts_cm` branch is numerically identical to `counts_lab` in all
nine entries, confirming the historical branch-binding defect documented in
`PROVENANCE.md`.

## Historical theory--experiment plotting-table references

These historical derived tables are not distributed. They are reference
outputs for validating the migrated 4 MeV table generator.

| Relative file | Size (bytes) | SHA-256 | Columns |
|---|---:|---|---|
| `comparison/ExpDATA.txt` | 1317 | `efb01a094961461816f51ae0307c92e0a107e2b0bb1af17ad6cfbc5ee5990991` | energy, measured counts, statistical uncertainty, systematic uncertainty |
| `comparison/BUUDATA.txt` | 9038 | `ca0af13203f2136db225f5e79a3022d76e5a3d7f76451da9c6d6fbde448edb7e` | energy and five detector-filtered predictions for HMT 0, 10, 20, 30, and 40 percent |

The standalone plotting entry was run with Python 3.6.9, NumPy 1.17.4, and
Matplotlib 3.3.1. The resulting PDF has SHA-256
`3f1194ed05aee47f5ee5fd96f41fb37be3494ab861fbb9ab51ec2b96c3e3e6f0`.
The migrated historical-compatibility output agrees with these rounded tables
to maximum relative differences of `4.0517e-6` for the experiment table and
`4.2148e-6` for the theory table. Full-precision generated output hashes are:

| Mode and file | SHA-256 |
|---|---|
| historical-compatible `ExpDATA.txt` | `020128ad2acf839640b728045cde2a1e655041cb9e1a97cd71d8fe14e1a44be8` |
| corrected `ExpDATA.txt` | `d8bbfbb161831e4cc8de5162438f62b947bb5e8795a596bba8944de263c46f8c` |
| either-mode `BUUDATA.txt` | `e63ccbde705b456b4e555f44b6463165059d70373e3eae5c665623cb0851d19b` |

The corrected and historical-compatible experiment tables have identical
energy, central-count, and systematic columns. Their statistical-error ratio
is exactly 1.04631 in every bin. This closes the upstream table calculation;
the generated files remain untracked runtime products.

## P3 experimental likelihood inputs

The exact nine detector-level spectra are not distributed. Their fixed roles,
dates, high-energy relations, and relative layout are defined by
`config/experiment_spectra.example.tsv`. The authorized formal run registered
the following public-safe relative identities. All files contain
`spectrum_110.root:histDiff`; the role order is part of the numerical contract.

| Order | Role | Calibration | High-energy relation | Relative file | Size (bytes) | SHA-256 |
|---:|---|---|---|---|---:|---|
| 0 | center | 0308 | Linear | `spectra/0308/Linear/spectrum_110.root` | 6771 | `be1a3d2a0510e142bd9570fb677483947d01bb4fdc621ce59a8272ed07392904` |
| 1 | variation | 0303 | Linear | `spectra/0303/Linear/spectrum_110.root` | 6811 | `290bdb3edc561fe76dc90d68de394c9228d8219dcda76aad38f63edb574dda86` |
| 2 | variation | 0305 | Linear | `spectra/0305/Linear/spectrum_110.root` | 6763 | `2361ad0ddd63ef58f2af644bef638475747b662ed9d2458f2b6da93565990735` |
| 3 | variation | 0308 | THU04 | `spectra/0308/THU04/spectrum_110.root` | 6775 | `4bad27289b2653d90e1a645a3c3fb615b89256cad134779cef0c33abc308b13f` |
| 4 | variation | 0303 | THU04 | `spectra/0303/THU04/spectrum_110.root` | 6795 | `8ddeff0d59296fc913b2facb5fb3bb01159e9f0eda5854de3c43cccf7e12c966` |
| 5 | variation | 0305 | THU04 | `spectra/0305/THU04/spectrum_110.root` | 6761 | `935c84fc90f8f0d78aed6eded9a835b15429e22dce786b5649f6470bee865e33` |
| 6 | variation | 0308 | THU02 | `spectra/0308/THU02/spectrum_110.root` | 6782 | `31b384388396acd8ba455e48ddd91f2018b26660e0f7e415ea4821bf683dcd59` |
| 7 | variation | 0303 | THU02 | `spectra/0303/THU02/spectrum_110.root` | 6795 | `8dfbc0fc235cfb30d714ec549291d87888637081682f0f8ca7ff355260cb97d5` |
| 8 | variation | 0305 | THU02 | `spectra/0305/THU02/spectrum_110.root` | 6807 | `59eacdeab8476a4fd4f95afab1de7e6bdde0b0b994552833fbb6c12ba56d32b4` |

The theory input for this stage is the same registered
`reference/BUUcurves.root` listed above. The likelihood matches its nine
entries by `HMT_rate`, not by tree-entry order.

## Validation result

The migrated code was run with ROOT 6.28/04. Over 10--100 MeV, the nine
unit-area folded shapes agree with the historical reference to machine
precision: the largest pointwise absolute difference is 1.95e-16. The
unnormalized integral ratio is 1.0947646161 for every HMT candidate, equal to
`1.04631^2`; this is the expected constant consequence of the two historical
reference-frame Jacobian conventions, not a shape change.

The shape-likelihood stage was then run under ROOT 6.28/04 with the nine
registered spectra. No rebinned experimental count is nonpositive in the
35--100 MeV center-of-mass interval, so the historical `n_i > 0` condition
excludes no formal likelihood bin for these inputs. For all eight preserved
variation outputs, the 50-point experimental vectors are identical to the
historical vectors and the largest absolute difference among the nine
absolute log-likelihood values is `1.82e-12`. The surviving historical center
ROOT file was overwritten by a later one-MeV-binning diagnostic and is not
used as a validation reference. The consolidated `flikeDATA.txt` agrees with
the historical text after accounting for its six-significant-digit output
rounding: the largest differences are `4.60e-05` for the central relative
log-likelihood and `4.99e-06` for the systematic standard deviation.

The full-precision migrated `flikeDATA.txt` has SHA-256
`eb6dd349b8315ecad537058ddc351a74802cfecc221c9ef9ea6af60c82eeff6d`.
Applying the frozen final fit gives a vertex of `20.1208632426%`, a one-sigma
likelihood half-width of `2.0972205444` percentage points, and a propagated
vertex fit uncertainty of `0.3758541268` percentage points. Runs with the
historical NumPy 1.17.4 and current NumPy 1.26.0 differ by no more than
`2.85e-14` among the reported vertex and interval quantities and give the same
publication rounding: `20.1%`, `2.1`, and `0.4` percentage points.

Using the same fitted coefficients, the fitted value at the physical boundary
`R_HMT = 0%` is `10.760376632532122` and the fitted maximum is
`56.78338631353137`. The resulting `q0 = 92.0460193619985` and
`Z = 9.594061671784193`; the five-sigma lower crossing is
`9.634760520426333%`. This validates the publication-level conclusion
`>5 sigma`. The scanned 0% likelihood point remains the relative-likelihood
reference and is not substituted for the fitted boundary value.

## Fast-coincidence cross-check products

The cross-repository producer contract is
`cshine.gamma.fast-coincidence-observed-spectrum.v1`. A numerical run must
first validate the M11 `observed_spectrum_handoff.json` and its adjacent
`spectrum_110.root:histDiff`. The hashes below identify historical downstream
products and do not replace that producer handoff.

The three historical derived products below are no longer required by the
portable calculation. They remain registered, undistributed references for
the completed real-input comparison of the direct M11-to-inference entry.

| Relative file | Size (bytes) | SHA-256 | Role |
|---|---:|---|---|
| `fast_background/ExpDATA.txt` | 947 | `d96af2ae6348adce42a7a4120f57b53edf180eab90db34858fc3860f8325112e` | three-column 4 MeV experimental display spectrum; the historical third column is the untransformed laboratory-frame bin error |
| `fast_background/BUUDATA.txt` | 9043 | `cd02c2265c9a0ff69bc0c18f9c16a841fbe7d5c95b8f4cb0db82961e6be683ed` | five detector-filtered display predictions |
| `fast_background/SpectrumAndLikeFunc.root` | 6724 | `aeb3557f0ab047cd85184f43745163b19c29fdc8bafb79ca0fdd9b0ea3335d0d` | one `treeSysErr:FLikeValue` vector for HMT 0, 5, ..., 40% |

The spectrum display uses the prepared 4 MeV tables. The likelihood was
computed separately with 2 MeV bins over 35--100 MeV in the center-of-mass
frame. An unweighted quadratic fit to the seven points from 5% through 35%
gives a vertex of `18.0481751934%` and a one-sigma half-width of
`2.7567529275` percentage points. The fitted curve is displayed over the full
0--40% scan; extending the display does not add the 0% or 40% points to the
fit.

For the thesis display, the statistical-error column is divided by `1.04631`,
the same count-density Jacobian already applied upstream to the spectrum
contents. This correction changes only the left-panel error bars; the
likelihood input and the fitted HMT result are unchanged.

`RunFastBackgroundInference.C` now applies this error transformation while it
builds the 4 MeV table, so its direct `ExpDATA.txt` must be plotted with
`--statistical-error-divisor 1`. The same run independently creates the 2 MeV
likelihood table; it does not derive the likelihood from the display table.
The direct implementation has been run on a real versioned M11 handoff under
ROOT 6.28/04. The registered direct products are:

| Product | SHA-256 | Shape |
|---|---|---|
| corrected fast `ExpDATA.txt` | `958d0a42d7a6c31a5b9aa864d699a3a82298d662f56f89ad64bf3deb1bedcb3a` | 25 rows × 3 columns |
| direct fast `BUUDATA.txt` | `55e10f03da97069d1ed1b6435bc6679e843ee1de344784e6274ab5525ffb07e4` | 99 rows × 6 columns |
| direct fast `likelihood_values.tsv` | `8943346bcf6af57a2448040f28a162cb14e295242e024f514dfd0668f7708d65` | 9 rows × 2 columns |
| direct fast `nonpositive_bins.tsv` | `f4d251fc773714a2cc290ae72dfca884e0475c94fbfd18b8c2b089ecc42e65a2` | explicit likelihood-bin report |

The display-table comparison is limited by the printed precision of the
historical text products: maximum relative differences are `4.06e-6` for
experiment energy/counts, `3.81e-6` for the corrected statistical errors, and
`4.38e-6` for the five theory curves. The nine absolute log-likelihood values
agree with the historical ROOT vector within `1.37e-12`.

The corrected main-display tables and adopted thesis figure have the following
registered identities:

| Product | SHA-256 | Role |
|---|---|---|
| corrected `ExpDATA.txt` | `d8bbfbb161831e4cc8de5162438f62b947bb5e8795a596bba8944de263c46f8c` | 4 MeV experiment table with the center-of-mass statistical-error Jacobian |
| corrected `BUUDATA.txt` | `e63ccbde705b456b4e555f44b6463165059d70373e3eae5c665623cb0851d19b` | unchanged five-curve response-folded theory table |
| `src_detector_filtered_spectra_comparison.pdf` | `2df4fc966f6317d09eb4fbec26c26434249655fe08f9ba4610d51d61f9bbe4c9` | figure adopted in Thesis Section 5.5.1 |
