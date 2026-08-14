#ifndef CSHINE_SRC_INFERENCE_FAST_BACKGROUND_INFERENCE_HH
#define CSHINE_SRC_INFERENCE_FAST_BACKGROUND_INFERENCE_HH

#include "DisplayTables.hh"
#include "ShapeLikelihood.hh"

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

namespace cshine_src {

struct FastBackgroundProducts {
  DisplayExperiment display_experiment;
  DisplayTheoryTable display_theory;
  ExperimentalShape likelihood_experiment;
  ShapeLikelihoodResult likelihood;
};

inline void ValidateFastBackgroundTheoryGrid(
    const std::vector<TheoryShape>& theories) {
  if (theories.size() != 9) {
    throw std::runtime_error(
        "Fast-background inference requires nine HMT theory spectra");
  }
  for (std::size_t index = 0; index < theories.size(); ++index) {
    const int expected_hmt = static_cast<int>(index) * 5;
    if (theories[index].hmt_percent != expected_hmt) {
      throw std::runtime_error(
          "Fast-background theory grid must be ordered as 0, 5, ..., 40%");
    }
    ValidateTheoryShape(theories[index]);
  }
}

inline FastBackgroundProducts BuildFastBackgroundProducts(
    const std::vector<double>& original_counts,
    const std::vector<double>& original_errors,
    const std::vector<TheoryShape>& theories,
    double theory_scale_per_mev = 1.7e9) {
  const int input_bins = 200;
  const int retained_bins = 100;
  const double input_min_mev = 0.0;
  const double input_bin_width_mev = 1.0;
  const double doppler_factor = 1.04631;

  if (original_counts.size() != static_cast<std::size_t>(input_bins) ||
      original_errors.size() != static_cast<std::size_t>(input_bins)) {
    throw std::runtime_error(
        "Fast-background histDiff must contain exactly 200 regular bins");
  }
  if (!std::isfinite(theory_scale_per_mev) ||
      !(theory_scale_per_mev > 0.0)) {
    throw std::runtime_error("Fast-background display scale must be positive");
  }
  ValidateFastBackgroundTheoryGrid(theories);

  FastBackgroundProducts result;
  result.display_experiment = BuildDisplayExperiment(
      original_counts, original_errors, input_min_mev, input_bin_width_mev,
      4, retained_bins, doppler_factor, true);
  result.display_theory = BuildDisplayTheoryTable(
      theories, std::vector<int>{0, 10, 20, 30, 40}, 1, 99,
      theory_scale_per_mev * 4.0);
  result.likelihood_experiment = RebinAndTransformExperimentalCounts(
      original_counts, input_min_mev, input_bin_width_mev, 2,
      retained_bins, doppler_factor);
  result.likelihood = ComputeShapeLikelihood(
      result.likelihood_experiment, theories, 35.0, 100.0);
  return result;
}

}  // namespace cshine_src

#endif
