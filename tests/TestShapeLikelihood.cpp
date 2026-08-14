#include "../analysis/hmt_inference/ShapeLikelihood.hh"

#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

int main() {
  const double doppler = 1.04631;
  std::vector<double> original(200, 2.0);
  cshine_src::ExperimentalShape experiment =
      cshine_src::RebinAndTransformExperimentalCounts(original, 0.0, 1.0, 2,
                                                      100, doppler);
  assert(experiment.counts_cm.size() == 50);
  assert(std::abs(experiment.energy_lab_mev.front() - 1.0) < 1e-12);
  assert(std::abs(experiment.energy_lab_mev.back() - 99.0) < 1e-12);
  assert(std::abs(experiment.counts_cm.front() - 4.0 / doppler) < 1e-12);

  std::vector<cshine_src::TheoryShape> theories;
  for (int hmt = 0; hmt <= 40; hmt += 5) {
    cshine_src::TheoryShape theory;
    theory.hmt_percent = hmt;
    for (int point = 1; point <= 100; ++point) {
      const double energy = point * doppler;
      theory.energy_cm_mev.push_back(energy);
      // All candidates have the same shape and differ only by amplitude.
      theory.counts_cm.push_back((1.0 + hmt) * std::exp(-0.03 * energy));
    }
    theories.push_back(theory);
  }
  cshine_src::ShapeLikelihoodResult likelihood =
      cshine_src::ComputeShapeLikelihood(experiment, theories, 35.0, 100.0);
  assert(likelihood.hmt_percent.size() == 9);
  assert(likelihood.selected_bin_indices.size() == 31);
  assert(likelihood.nonpositive_selected_bin_indices.empty());
  for (std::size_t index = 1; index < likelihood.log_likelihood.size(); ++index) {
    assert(std::abs(likelihood.log_likelihood[index] -
                    likelihood.log_likelihood.front()) < 1e-9);
  }

  std::vector<double> relative =
      cshine_src::RelativeToFirst(likelihood.log_likelihood);
  for (double value : relative) {
    assert(std::abs(value) < 1e-9);
  }
  const std::vector<double> one_to_eight = {1, 2, 3, 4, 5, 6, 7, 8};
  assert(std::abs(cshine_src::SampleStandardDeviation(one_to_eight) -
                  std::sqrt(6.0)) < 1e-12);

  // A nonpositive experimental count is omitted from the logarithmic sum but
  // does not alter the theory normalization range.
  const int excluded = likelihood.selected_bin_indices.front();
  experiment.counts_cm[static_cast<std::size_t>(excluded)] = -1.0;
  cshine_src::ShapeLikelihoodResult with_nonpositive =
      cshine_src::ComputeShapeLikelihood(experiment, theories, 35.0, 100.0);
  assert(with_nonpositive.nonpositive_selected_bin_indices.size() == 1);
  assert(with_nonpositive.nonpositive_selected_bin_indices.front() == excluded);
  for (std::size_t index = 0; index < theories.size(); ++index) {
    assert(std::abs(with_nonpositive.theory_normalization[index] -
                    likelihood.theory_normalization[index]) < 1e-12);
  }

  std::cout << "Shape-likelihood unit tests passed." << std::endl;
  return 0;
}
