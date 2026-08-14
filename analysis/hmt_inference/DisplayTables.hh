#ifndef CSHINE_SRC_INFERENCE_DISPLAY_TABLES_HH
#define CSHINE_SRC_INFERENCE_DISPLAY_TABLES_HH

#include "ShapeLikelihood.hh"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace cshine_src {

struct DisplayExperiment {
  std::vector<double> energy_cm_mev;
  std::vector<double> counts_cm;
  std::vector<double> statistical_error;
};

struct DisplayTheoryTable {
  std::vector<int> hmt_percent;
  std::vector<double> energy_cm_mev;
  std::vector<std::vector<double> > scaled_counts_cm;
};

inline DisplayExperiment BuildDisplayExperiment(
    const std::vector<double>& original_counts,
    const std::vector<double>& original_errors, double original_x_min_mev,
    double original_bin_width_mev, int rebin_factor,
    int retained_original_bins, double doppler_factor,
    bool transform_statistical_error) {
  if (original_counts.size() != original_errors.size() ||
      original_counts.size() <
          static_cast<std::size_t>(retained_original_bins)) {
    throw std::runtime_error("Invalid display-spectrum input size");
  }
  if (rebin_factor <= 0 || retained_original_bins <= 0 ||
      retained_original_bins % rebin_factor != 0 ||
      original_bin_width_mev <= 0.0 || doppler_factor <= 0.0) {
    throw std::runtime_error("Invalid display-spectrum configuration");
  }

  DisplayExperiment result;
  const int output_bins = retained_original_bins / rebin_factor;
  result.energy_cm_mev.reserve(static_cast<std::size_t>(output_bins));
  result.counts_cm.reserve(static_cast<std::size_t>(output_bins));
  result.statistical_error.reserve(static_cast<std::size_t>(output_bins));
  const double error_divisor = transform_statistical_error ? doppler_factor : 1.0;

  for (int output = 0; output < output_bins; ++output) {
    const int first = output * rebin_factor;
    double count_sum = 0.0;
    double error_squared_sum = 0.0;
    for (int offset = 0; offset < rebin_factor; ++offset) {
      const std::size_t index = static_cast<std::size_t>(first + offset);
      RequireFinite(original_counts[index], "Display experimental count");
      RequireFinite(original_errors[index], "Display experimental error");
      if (original_errors[index] < 0.0) {
        throw std::runtime_error("Display experimental error is negative");
      }
      count_sum += original_counts[index];
      error_squared_sum += original_errors[index] * original_errors[index];
    }
    const double center_lab =
        original_x_min_mev +
        (static_cast<double>(first) + 0.5 * rebin_factor) *
            original_bin_width_mev;
    result.energy_cm_mev.push_back(center_lab * doppler_factor);
    result.counts_cm.push_back(count_sum / doppler_factor);
    result.statistical_error.push_back(
        std::sqrt(error_squared_sum) / error_divisor);
  }
  return result;
}

inline std::vector<double> DisplaySystematicStandardDeviation(
    const std::vector<DisplayExperiment>& variations) {
  if (variations.size() != 8) {
    throw std::runtime_error(
        "Display systematic spread requires exactly eight variations");
  }
  const std::size_t bins = variations.front().counts_cm.size();
  if (bins == 0) {
    throw std::runtime_error("Display systematic input is empty");
  }
  if (variations.front().energy_cm_mev.size() != bins) {
    throw std::runtime_error("Display systematic input has inconsistent axes");
  }
  std::vector<double> result(bins, 0.0);
  for (std::size_t bin = 0; bin < bins; ++bin) {
    std::vector<double> values;
    values.reserve(variations.size());
    const double reference_energy = variations.front().energy_cm_mev[bin];
    for (const DisplayExperiment& variation : variations) {
      if (variation.counts_cm.size() != bins ||
          variation.energy_cm_mev.size() != bins ||
          std::abs(variation.energy_cm_mev[bin] - reference_energy) > 1.0e-10) {
        throw std::runtime_error(
            "Display systematic spectra do not share one energy grid");
      }
      values.push_back(variation.counts_cm[bin]);
    }
    result[bin] = SampleStandardDeviation(values);
  }
  return result;
}

inline DisplayTheoryTable BuildDisplayTheoryTable(
    const std::vector<TheoryShape>& theories,
    const std::vector<int>& selected_hmt_percent, std::size_t first_point,
    std::size_t number_of_points, double scale) {
  if (selected_hmt_percent.empty() || number_of_points == 0 ||
      !std::isfinite(scale) || scale <= 0.0) {
    throw std::runtime_error("Invalid display-theory configuration");
  }

  DisplayTheoryTable result;
  result.hmt_percent = selected_hmt_percent;
  for (std::size_t selection = 0; selection < selected_hmt_percent.size();
       ++selection) {
    const int requested = selected_hmt_percent[selection];
    const TheoryShape* matched = nullptr;
    for (const TheoryShape& theory : theories) {
      if (theory.hmt_percent == requested) {
        if (matched != nullptr) {
          throw std::runtime_error("Duplicate display-theory HMT value");
        }
        matched = &theory;
      }
    }
    if (matched == nullptr) {
      throw std::runtime_error("Missing display-theory HMT value: " +
                               std::to_string(requested));
    }
    ValidateTheoryShape(*matched);
    if (first_point + number_of_points > matched->energy_cm_mev.size()) {
      throw std::runtime_error("Display theory contains too few points");
    }

    std::vector<double> scaled;
    scaled.reserve(number_of_points);
    if (selection == 0) {
      result.energy_cm_mev.assign(
          matched->energy_cm_mev.begin() + static_cast<std::ptrdiff_t>(first_point),
          matched->energy_cm_mev.begin() +
              static_cast<std::ptrdiff_t>(first_point + number_of_points));
    }
    for (std::size_t point = 0; point < number_of_points; ++point) {
      const std::size_t index = first_point + point;
      if (std::abs(matched->energy_cm_mev[index] -
                   result.energy_cm_mev[point]) > 1.0e-10) {
        throw std::runtime_error(
            "Display theory candidates do not share one energy grid");
      }
      const double value = matched->counts_cm[index] * scale;
      RequireFinite(value, "Scaled display theory");
      if (value < 0.0) {
        throw std::runtime_error("Scaled display theory is negative");
      }
      scaled.push_back(value);
    }
    result.scaled_counts_cm.push_back(scaled);
  }
  return result;
}

}  // namespace cshine_src

#endif
