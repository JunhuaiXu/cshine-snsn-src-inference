#include "ResponseFolding.hh"

#include <TROOT.h>

#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

void InspectResponseMatrix(
    const char* matrix_path = "data/response/matrix_beam_target_130_nosat.root",
    const char* object_name = "matrix_total",
    const char* report_path = "results/response_matrix_summary.tsv") {
  gROOT->SetBatch(kTRUE);
  cshine_src::EnsureOutputDirectory(report_path);

  const TMatrixT<double> matrix =
      cshine_src::LoadResponseMatrix(matrix_path, object_name);
  const cshine_src::MatrixSummary summary =
      cshine_src::SummarizeResponseMatrix(matrix);

  std::ofstream report(report_path);
  if (!report) {
    throw std::runtime_error(std::string("Cannot create report: ") + report_path);
  }
  report << "# matrix_file\t" << matrix_path << "\n";
  report << "# object_name\t" << object_name << "\n";
  report << "# row_contract\treconstructed-energy bin (MeV)\n";
  report << "# column_contract\tincident-energy bin (MeV)\n";
  report << "# rows\t" << summary.rows << "\n";
  report << "# columns\t" << summary.columns << "\n";
  report << "# minimum\t" << std::setprecision(17) << summary.minimum << "\n";
  report << "# maximum\t" << std::setprecision(17) << summary.maximum << "\n";
  report << "# negative_elements\t" << summary.negative_elements << "\n";
  report << "axis\tindex\tenergy_mev\tsum\n";
  for (int row = 0; row < summary.rows; ++row) {
    report << "row\t" << row << "\t" << row + 1 << "\t"
           << std::setprecision(17)
           << summary.row_sums[static_cast<std::size_t>(row)] << "\n";
  }
  for (int column = 0; column < summary.columns; ++column) {
    report << "column\t" << column << "\t" << column + 1 << "\t"
           << std::setprecision(17)
           << summary.column_sums[static_cast<std::size_t>(column)] << "\n";
  }

  std::cout << "Response matrix: " << summary.rows << " x " << summary.columns
            << ", range [" << summary.minimum << ", " << summary.maximum
            << "], negative elements " << summary.negative_elements << "\n"
            << "Saved " << report_path << std::endl;
}
