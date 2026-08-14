#ifndef CSHINE_SRC_INFERENCE_SHAPE_LIKELIHOOD_HH
#define CSHINE_SRC_INFERENCE_SHAPE_LIKELIHOOD_HH

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <string>
#include <vector>

namespace cshine_src {

struct ExperimentalShape {
  std::vector<double> energy_lab_mev;
  std::vector<double> energy_cm_mev;
  std::vector<double> counts_cm;
};

struct TheoryShape {
  int hmt_percent = -1;
  std::vector<double> energy_cm_mev;
  std::vector<double> counts_cm;
};

struct ShapeLikelihoodResult {
  std::vector<int> selected_bin_indices;
  std::vector<int> nonpositive_selected_bin_indices;
  std::vector<int> hmt_percent;
  std::vector<double> theory_normalization;
  std::vector<double> log_likelihood;
};

inline void RequireFinite(double value, const std::string& label) {
  if (!std::isfinite(value)) {
    throw std::runtime_error(label + " is not finite");
  }
}

inline ExperimentalShape RebinAndTransformExperimentalCounts(
    const std::vector<double>& original_counts, double original_x_min_mev,
    double original_bin_width_mev, int rebin_factor,
    int retained_original_bins, double doppler_factor) {
  if (rebin_factor <= 0 || retained_original_bins <= 0 ||
      retained_original_bins % rebin_factor != 0) {
    throw std::runtime_error("Invalid experimental rebin configuration");
  }
  if (original_bin_width_mev <= 0.0 || doppler_factor <= 0.0) {
    throw std::runtime_error("Energy-bin width and Doppler factor must be positive");
  }
  if (original_counts.size() <
      static_cast<std::size_t>(retained_original_bins)) {
    throw std::runtime_error("Experimental spectrum has too few bins");
  }

  ExperimentalShape result;
  const int output_bins = retained_original_bins / rebin_factor;
  result.energy_lab_mev.reserve(static_cast<std::size_t>(output_bins));
  result.energy_cm_mev.reserve(static_cast<std::size_t>(output_bins));
  result.counts_cm.reserve(static_cast<std::size_t>(output_bins));

  for (int output = 0; output < output_bins; ++output) {
    double rebinned_count = 0.0;
    const int first = output * rebin_factor;
    for (int offset = 0; offset < rebin_factor; ++offset) {
      const double count =
          original_counts[static_cast<std::size_t>(first + offset)];
      RequireFinite(count, "Experimental bin content");
      rebinned_count += count;
    }
    const double center_lab =
        original_x_min_mev +
        (static_cast<double>(first) + 0.5 * rebin_factor) *
            original_bin_width_mev;
    result.energy_lab_mev.push_back(center_lab);
    result.energy_cm_mev.push_back(center_lab * doppler_factor);
    result.counts_cm.push_back(rebinned_count / doppler_factor);
  }
  return result;
}

inline void ValidateTheoryShape(const TheoryShape& theory) {
  if (theory.energy_cm_mev.size() < 2 ||
      theory.energy_cm_mev.size() != theory.counts_cm.size()) {
    throw std::runtime_error("Invalid theory spectrum for HMT=" +
                             std::to_string(theory.hmt_percent));
  }
  for (std::size_t index = 0; index < theory.energy_cm_mev.size(); ++index) {
    RequireFinite(theory.energy_cm_mev[index], "Theory energy");
    RequireFinite(theory.counts_cm[index], "Theory value");
    if (index > 0 &&
        theory.energy_cm_mev[index] <= theory.energy_cm_mev[index - 1]) {
      throw std::runtime_error("Theory energy grid is not strictly increasing");
    }
  }
}

// TGraph::Eval without a spline performs linear interpolation and uses the
// first or last segment for extrapolation.  The published energy interval lies
// inside the registered theory grid, but the endpoint behavior is retained
// here so that the numerical contract remains explicit.
inline double InterpolateTheoryLikeTGraph(const TheoryShape& theory,
                                          double energy_cm_mev) {
  ValidateTheoryShape(theory);
  const std::vector<double>& x = theory.energy_cm_mev;
  const std::vector<double>& y = theory.counts_cm;
  std::size_t left = 0;
  std::size_t right = 1;
  if (energy_cm_mev <= x.front()) {
    left = 0;
    right = 1;
  } else if (energy_cm_mev >= x.back()) {
    right = x.size() - 1;
    left = right - 1;
  } else {
    const std::vector<double>::const_iterator upper =
        std::lower_bound(x.begin(), x.end(), energy_cm_mev);
    right = static_cast<std::size_t>(upper - x.begin());
    if (x[right] == energy_cm_mev) {
      return y[right];
    }
    left = right - 1;
  }
  const double fraction =
      (energy_cm_mev - x[left]) / (x[right] - x[left]);
  return y[left] + fraction * (y[right] - y[left]);
}

inline ShapeLikelihoodResult ComputeShapeLikelihood(
    const ExperimentalShape& experiment,
    const std::vector<TheoryShape>& theories, double energy_low_cm_mev,
    double energy_high_cm_mev) {
  if (experiment.energy_cm_mev.size() != experiment.counts_cm.size() ||
      experiment.energy_lab_mev.size() != experiment.counts_cm.size() ||
      experiment.counts_cm.empty()) {
    throw std::runtime_error("Invalid experimental spectrum");
  }
  if (theories.empty() || energy_low_cm_mev > energy_high_cm_mev) {
    throw std::runtime_error("Invalid likelihood configuration");
  }

  ShapeLikelihoodResult result;
  for (std::size_t index = 0; index < experiment.counts_cm.size(); ++index) {
    RequireFinite(experiment.energy_cm_mev[index], "Experimental energy");
    RequireFinite(experiment.counts_cm[index], "Experimental count");
    if (experiment.energy_cm_mev[index] >= energy_low_cm_mev &&
        experiment.energy_cm_mev[index] <= energy_high_cm_mev) {
      result.selected_bin_indices.push_back(static_cast<int>(index));
      if (experiment.counts_cm[index] <= 0.0) {
        result.nonpositive_selected_bin_indices.push_back(
            static_cast<int>(index));
      }
    }
  }
  if (result.selected_bin_indices.empty()) {
    throw std::runtime_error("No experimental bins fall in the likelihood range");
  }

  for (const TheoryShape& theory : theories) {
    ValidateTheoryShape(theory);
    std::vector<double> evaluated;
    evaluated.reserve(result.selected_bin_indices.size());
    double normalization = 0.0;
    for (int index : result.selected_bin_indices) {
      const double value = InterpolateTheoryLikeTGraph(
          theory, experiment.energy_cm_mev[static_cast<std::size_t>(index)]);
      RequireFinite(value, "Interpolated theory value");
      evaluated.push_back(value);
      normalization += value;
    }
    if (!(normalization > 0.0) || !std::isfinite(normalization)) {
      throw std::runtime_error("Nonpositive theory normalization for HMT=" +
                               std::to_string(theory.hmt_percent));
    }

    double log_likelihood = 0.0;
    for (std::size_t selected = 0; selected < evaluated.size(); ++selected) {
      const int index = result.selected_bin_indices[selected];
      const double count =
          experiment.counts_cm[static_cast<std::size_t>(index)];
      if (count <= 0.0) {
        continue;
      }
      const double probability = evaluated[selected] / normalization;
      if (!(probability > 0.0) || !std::isfinite(probability)) {
        throw std::runtime_error(
            "Nonpositive theory probability in a contributing bin for HMT=" +
            std::to_string(theory.hmt_percent));
      }
      log_likelihood += count * std::log(probability);
    }
    result.hmt_percent.push_back(theory.hmt_percent);
    result.theory_normalization.push_back(normalization);
    result.log_likelihood.push_back(log_likelihood);
  }
  return result;
}

inline std::vector<double> RelativeToFirst(
    const std::vector<double>& log_likelihood) {
  if (log_likelihood.empty()) {
    throw std::runtime_error("Cannot reference an empty likelihood vector");
  }
  std::vector<double> relative = log_likelihood;
  for (double& value : relative) {
    value -= log_likelihood.front();
  }
  relative.front() = 0.0;
  return relative;
}

inline double SampleStandardDeviation(const std::vector<double>& values) {
  if (values.size() < 2) {
    throw std::runtime_error("Sample standard deviation needs at least two values");
  }
  const double mean =
      std::accumulate(values.begin(), values.end(), 0.0) / values.size();
  double squared_sum = 0.0;
  for (double value : values) {
    const double difference = value - mean;
    squared_sum += difference * difference;
  }
  return std::sqrt(squared_sum / static_cast<double>(values.size() - 1));
}

}  // namespace cshine_src

#endif
