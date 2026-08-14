#include "../analysis/hmt_inference/FastBackgroundInference.hh"

#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

int main() {
  std::vector<double> counts(200, 1.0);
  std::vector<double> errors(200, 1.0);
  std::vector<cshine_src::TheoryShape> theories;
  for (int hmt = 0; hmt <= 40; hmt += 5) {
    cshine_src::TheoryShape theory;
    theory.hmt_percent = hmt;
    for (int point = 1; point <= 100; ++point) {
      theory.energy_cm_mev.push_back(static_cast<double>(point));
      theory.counts_cm.push_back(
          (1.0 + 0.01 * hmt) * std::exp(-0.03 * point));
    }
    theories.push_back(theory);
  }

  const cshine_src::FastBackgroundProducts products =
      cshine_src::BuildFastBackgroundProducts(counts, errors, theories, 2.0);
  assert(products.display_experiment.energy_cm_mev.size() == 25);
  assert(products.display_theory.energy_cm_mev.size() == 99);
  assert(products.display_theory.scaled_counts_cm.size() == 5);
  assert(products.likelihood_experiment.energy_cm_mev.size() == 50);
  assert(products.likelihood.hmt_percent.size() == 9);
  assert(products.likelihood.nonpositive_selected_bin_indices.empty());
  for (std::size_t index = 1;
       index < products.likelihood.log_likelihood.size(); ++index) {
    assert(std::abs(products.likelihood.log_likelihood[index] -
                    products.likelihood.log_likelihood.front()) < 1.0e-10);
  }
  assert(std::abs(products.display_experiment.energy_cm_mev.front() -
                  2.0 * 1.04631) < 1.0e-12);
  assert(std::abs(products.display_experiment.counts_cm.front() -
                  4.0 / 1.04631) < 1.0e-12);
  assert(std::abs(products.display_experiment.statistical_error.front() -
                  2.0 / 1.04631) < 1.0e-12);
  assert(std::abs(products.display_theory.scaled_counts_cm.front().front() -
                  theories.front().counts_cm[1] * 8.0) < 1.0e-12);

  std::cout << "Fast-background inference contract test passed.\n";
  return 0;
}
