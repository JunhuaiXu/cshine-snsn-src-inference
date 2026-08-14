#ifndef CSHINE_SRC_INFERENCE_RESPONSE_FOLDING_HH
#define CSHINE_SRC_INFERENCE_RESPONSE_FOLDING_HH

#include "../ibuu_postprocessing/SpectrumIO.hh"

#include <TFile.h>
#include <TMatrixT.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace cshine_src {

struct MatrixSummary {
  int rows = 0;
  int columns = 0;
  double minimum = 0.0;
  double maximum = 0.0;
  std::size_t negative_elements = 0;
  std::vector<double> row_sums;
  std::vector<double> column_sums;
};

inline TMatrixT<double> LoadResponseMatrix(const std::string& path,
                                           const std::string& object_name) {
  std::unique_ptr<TFile> input(TFile::Open(path.c_str(), "READ"));
  if (!input || input->IsZombie()) {
    throw std::runtime_error("Cannot open response-matrix file: " + path);
  }

  TMatrixT<double>* stored = nullptr;
  input->GetObject(object_name.c_str(), stored);
  if (!stored) {
    throw std::runtime_error("Missing TMatrixT<double> object '" + object_name +
                             "' in " + path);
  }

  // Copy while the file is open.  Historical macros retained a pointer after
  // closing the file, which made object ownership depend on ROOT internals.
  return TMatrixT<double>(*stored);
}

inline MatrixSummary SummarizeResponseMatrix(const TMatrixT<double>& matrix) {
  MatrixSummary summary;
  summary.rows = matrix.GetNrows();
  summary.columns = matrix.GetNcols();
  if (summary.rows <= 0 || summary.columns <= 0) {
    throw std::runtime_error("Response matrix has zero dimension");
  }

  summary.minimum = matrix(0, 0);
  summary.maximum = matrix(0, 0);
  summary.row_sums.assign(summary.rows, 0.0);
  summary.column_sums.assign(summary.columns, 0.0);
  for (int row = 0; row < summary.rows; ++row) {
    for (int column = 0; column < summary.columns; ++column) {
      const double value = matrix(row, column);
      if (!std::isfinite(value)) {
        throw std::runtime_error("Response matrix contains a non-finite value");
      }
      summary.minimum = std::min(summary.minimum, value);
      summary.maximum = std::max(summary.maximum, value);
      if (value < 0.0) {
        ++summary.negative_elements;
      }
      summary.row_sums[row] += value;
      summary.column_sums[column] += value;
    }
  }
  return summary;
}

inline double LinearInterpolate(const Spectrum& spectrum, double energy) {
  if (spectrum.energy.empty() || spectrum.energy.size() != spectrum.value.size()) {
    throw std::runtime_error("Invalid spectrum passed to interpolation");
  }
  if (energy < spectrum.energy.front() || energy > spectrum.energy.back()) {
    return 0.0;
  }
  const std::vector<double>::const_iterator upper =
      std::lower_bound(spectrum.energy.begin(), spectrum.energy.end(), energy);
  if (upper == spectrum.energy.begin()) {
    return spectrum.value.front();
  }
  if (upper == spectrum.energy.end()) {
    return spectrum.value.back();
  }
  const std::size_t right =
      static_cast<std::size_t>(upper - spectrum.energy.begin());
  if (spectrum.energy[right] == energy) {
    return spectrum.value[right];
  }
  const std::size_t left = right - 1;
  const double fraction =
      (energy - spectrum.energy[left]) /
      (spectrum.energy[right] - spectrum.energy[left]);
  return spectrum.value[left] +
         fraction * (spectrum.value[right] - spectrum.value[left]);
}

inline double DopplerFactor(double kinetic_energy_per_nucleon_mev,
                            double nucleon_mass_mev, double beam_mass_number,
                            double target_mass_number,
                            double detector_angle_degree) {
  if (kinetic_energy_per_nucleon_mev <= 0.0 || nucleon_mass_mev <= 0.0 ||
      beam_mass_number <= 0.0 || target_mass_number <= 0.0) {
    throw std::runtime_error("Doppler-factor inputs must be positive");
  }
  const double total_energy =
      kinetic_energy_per_nucleon_mev + nucleon_mass_mev;
  const double beam_momentum =
      std::sqrt(total_energy * total_energy - nucleon_mass_mev * nucleon_mass_mev);
  const double beam_rapidity = std::asinh(beam_momentum / nucleon_mass_mev);
  const double exp_rapidity = std::exp(beam_rapidity);
  const double cm_rapidity =
      0.5 * beam_rapidity +
      0.5 * std::log((beam_mass_number * exp_rapidity + target_mass_number) /
                     (beam_mass_number + exp_rapidity * target_mass_number));
  const double exp_twice_cm = std::exp(2.0 * cm_rapidity);
  const double beta_cm = (exp_twice_cm - 1.0) / (exp_twice_cm + 1.0);
  const double pi = std::acos(-1.0);
  const double theta = detector_angle_degree * pi / 180.0;
  return (1.0 - beta_cm * std::cos(theta)) /
         std::sqrt(1.0 - beta_cm * beta_cm);
}

inline std::vector<double> SampleCmDensityOnLabGrid(
    const Spectrum& source_cm, int input_bins, double doppler_factor) {
  if (input_bins <= 0 || doppler_factor <= 0.0) {
    throw std::runtime_error("Invalid response grid or Doppler factor");
  }
  std::vector<double> source_lab(static_cast<std::size_t>(input_bins), 0.0);
  for (int column = 0; column < input_bins; ++column) {
    const double energy_lab = static_cast<double>(column + 1);
    const double energy_cm = energy_lab * doppler_factor;
    // E_cm = L E_lab and s_cm dE_cm = s_lab dE_lab.
    source_lab[static_cast<std::size_t>(column)] =
        doppler_factor * LinearInterpolate(source_cm, energy_cm);
  }
  return source_lab;
}

inline std::vector<double> ApplyResponse(const TMatrixT<double>& response,
                                         const std::vector<double>& source_lab) {
  if (response.GetNcols() != static_cast<int>(source_lab.size())) {
    throw std::runtime_error(
        "Response-matrix column count does not match the source vector");
  }
  std::vector<double> folded(static_cast<std::size_t>(response.GetNrows()), 0.0);
  for (int row = 0; row < response.GetNrows(); ++row) {
    double value = 0.0;
    for (int column = 0; column < response.GetNcols(); ++column) {
      value += response(row, column) *
               source_lab[static_cast<std::size_t>(column)];
    }
    folded[static_cast<std::size_t>(row)] = value;
  }
  return folded;
}

inline std::vector<double> UnitMeVEnergyGrid(int bins) {
  if (bins <= 0) {
    throw std::runtime_error("Energy grid must contain at least one bin");
  }
  std::vector<double> energy(static_cast<std::size_t>(bins), 0.0);
  for (int index = 0; index < bins; ++index) {
    energy[static_cast<std::size_t>(index)] = static_cast<double>(index + 1);
  }
  return energy;
}

inline std::vector<double> LabDensityToCmDensity(
    const std::vector<double>& density_lab, double doppler_factor) {
  if (doppler_factor <= 0.0) {
    throw std::runtime_error("Doppler factor must be positive");
  }
  std::vector<double> density_cm = density_lab;
  for (double& value : density_cm) {
    value /= doppler_factor;
  }
  return density_cm;
}

inline std::vector<double> LabGridToCmGrid(const std::vector<double>& energy_lab,
                                           double doppler_factor) {
  if (doppler_factor <= 0.0) {
    throw std::runtime_error("Doppler factor must be positive");
  }
  std::vector<double> energy_cm = energy_lab;
  for (double& value : energy_cm) {
    value *= doppler_factor;
  }
  return energy_cm;
}

}  // namespace cshine_src

#endif
