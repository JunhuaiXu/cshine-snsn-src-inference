#include "../analysis/hmt_inference/DisplayTables.hh"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace {

void RequireClose(double actual, double expected, double tolerance,
                  const char* label) {
  if (std::abs(actual - expected) > tolerance) {
    throw std::runtime_error(std::string(label) + " mismatch");
  }
}

}  // namespace

int main() {
  std::vector<double> counts(200, 0.0);
  std::vector<double> errors(200, 0.0);
  for (int index = 0; index < 200; ++index) {
    counts[static_cast<std::size_t>(index)] = index + 1.0;
    errors[static_cast<std::size_t>(index)] = 2.0;
  }
  const double factor = 1.04631;
  const cshine_src::DisplayExperiment corrected =
      cshine_src::BuildDisplayExperiment(counts, errors, 0.0, 1.0, 4, 100,
                                         factor, true);
  const cshine_src::DisplayExperiment historical =
      cshine_src::BuildDisplayExperiment(counts, errors, 0.0, 1.0, 4, 100,
                                         factor, false);
  if (corrected.energy_cm_mev.size() != 25 || corrected.counts_cm.size() != 25) {
    throw std::runtime_error("Display rebin did not produce 25 bins");
  }
  RequireClose(corrected.energy_cm_mev[0], 2.0 * factor, 1.0e-12,
               "first display energy");
  RequireClose(corrected.counts_cm[0], 10.0 / factor, 1.0e-12,
               "first display count");
  RequireClose(corrected.statistical_error[0], 4.0 / factor, 1.0e-12,
               "corrected statistical error");
  RequireClose(historical.statistical_error[0], 4.0, 1.0e-12,
               "historical statistical error");

  std::vector<cshine_src::DisplayExperiment> variations;
  for (int variation = 0; variation < 8; ++variation) {
    cshine_src::DisplayExperiment item = corrected;
    for (double& value : item.counts_cm) {
      value += variation;
    }
    variations.push_back(item);
  }
  const std::vector<double> systematic =
      cshine_src::DisplaySystematicStandardDeviation(variations);
  RequireClose(systematic[0], std::sqrt(6.0), 1.0e-12,
               "denominator-seven systematic spread");

  std::vector<cshine_src::TheoryShape> theories;
  for (int hmt = 40; hmt >= 0; hmt -= 5) {
    cshine_src::TheoryShape theory;
    theory.hmt_percent = hmt;
    for (int point = 1; point <= 100; ++point) {
      theory.energy_cm_mev.push_back(point * factor);
      theory.counts_cm.push_back(hmt + point);
    }
    theories.push_back(theory);
  }
  const std::vector<int> selected = {0, 10, 20, 30, 40};
  const cshine_src::DisplayTheoryTable table =
      cshine_src::BuildDisplayTheoryTable(theories, selected, 1, 99, 4.0);
  if (table.energy_cm_mev.size() != 99 || table.scaled_counts_cm.size() != 5) {
    throw std::runtime_error("Display theory table has the wrong shape");
  }
  RequireClose(table.energy_cm_mev[0], 2.0 * factor, 1.0e-12,
               "first theory energy");
  RequireClose(table.scaled_counts_cm[0][0], 8.0, 1.0e-12,
               "HMT 0 theory selection");
  RequireClose(table.scaled_counts_cm[4][98], 560.0, 1.0e-12,
               "HMT 40 theory selection");

  std::cout << "Display-table tests passed." << std::endl;
  return 0;
}
