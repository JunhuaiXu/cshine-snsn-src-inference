# Thesis result map

This table maps the Chapter 5 physics outputs to the public code that consumes
their external inputs. Figure numbers follow the current thesis draft; stable
result descriptions should be used if numbering changes.

## Evidence levels

- **External-input numerical closure:** the public code recomputes the result
  from hash-registered external analysis inputs and has passed a numerical
  comparison with the historical result.
- **Plotting closure:** the public code redraws an already prepared external
  numerical table without changing its physics content.
- **Provenance only:** the relevant calculation or source artifact is outside
  this repository; the repository documents the boundary but does not claim to
  reproduce it.

| Thesis output | Public calculation | Required external input | Generated product | Evidence level |
|---|---|---|---|---|
| Model-input sensitivity in Section 5.2.5 | `plotting/plot_ibuu_model_dependence.py` | collaborator-prepared collision, mean-field, and symmetry-energy tables | three-panel comparison figure | Plotting closure; IBUU transport calculation remains external |
| IBUU HMT source spectra in Section 5.3.1 | `analysis/ibuu_postprocessing/PlotHmtSpectra.C` | nine collaborator-provided `average.fpho` spectra | candidate source-spectrum figure | Plotting closure; transport events and averaging remain external |
| Detector response in Section 5.3.2 | `InspectResponseMatrix.C`, `FoldHmtSpectra.C`, `CompareHistoricalFoldedSpectra.C` | registered 130×130 response matrix and nine source spectra | inspected matrix summaries and folded-theory ROOT tree | External-input numerical closure over the adopted 10--100 MeV comparison range; matrix generation remains external |
| Theory--experiment comparison in Section 5.5.1 | `run_display_tables.py` → `GenerateDisplayTables.C` → `plot_filtered_theory_experiment.py` | registered center/eight-variation spectra and folded-theory tree | corrected 4 MeV experiment/theory tables and comparison figure | External-input numerical closure; historical text precision limits the comparison to below `4.3e-6` relative difference |
| HMT likelihood and intervals in Sections 5.5.2--5.5.3 | `run_hmt_likelihood.py` → `RunShapeLikelihood.C` → `fit_hmt_likelihood.py` → `plot_hmt_likelihood.py` | registered nine experimental spectra and folded-theory tree | nine-point likelihood, systematic spread, fit record, intervals, and likelihood figure | External-input numerical closure; historical likelihood agreement is `1.82e-12` or better |
| No-HMT exclusion in Section 5.5.3 | `fit_hmt_likelihood.py` | full-precision consolidated likelihood table | fitted-boundary `q0`, `Z`, and decision record | External-input numerical closure; reproduces `q0=92.0460`, `Z=9.5941`, and the publication statement above five sigma |
| Fast-coincidence cross-check in Section 5.6 | `run_fast_background_inference.py` → `RunFastBackgroundInference.C` → `plot_fast_background_cross_check.py` | versioned R1 M11 `histDiff` handoff and registered folded-theory tree | corrected 4 MeV tables, independent 2 MeV likelihood, fit, and combined figure | External-input numerical closure; display-table differences are below `4.4e-6`, likelihood difference below `1.37e-12` |
| Final reported \(R_{\mathrm{HMT}}=(20\pm3)\%\) in Section 5.7 | central likelihood fit plus the documented fast-background difference and publication rounding | the preceding main and cross-check products | component numerical records; final combination stated in the thesis/papers | Component calculations numerically closed; the final publication error prescription is documented rather than hidden in a second executable |

## Repository boundary

The following Chapter 5 inputs or outputs are intentionally not distributed:
experimental ROOT spectra, IBUU event calculations and prepared source spectra,
the Geant4 response matrix, historical derived ROOT/text products, and thesis
figures. The calibration-date and background-normalization stability checks are
owned by the separate R1 calibration/reconstruction repository. Source-spectrum
unfolding is owned by the future R3 repository.
