#include <TFile.h>
#include <TTree.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct MigratedLikelihood {
  std::vector<double> counts_exp_cm;
  std::vector<double> absolute_log_likelihood;
};

struct HistoricalInput {
  int order = -1;
  std::string spectrum_id;
  std::string expectation;
  std::string path;
};

std::vector<std::string> SplitTabComparison(const std::string& line) {
  std::vector<std::string> fields;
  std::stringstream stream(line);
  std::string field;
  while (std::getline(stream, field, '\t')) {
    if (!field.empty() && field.back() == '\r') {
      field.pop_back();
    }
    fields.push_back(field);
  }
  return fields;
}

std::vector<HistoricalInput> ReadHistoricalManifest(
    const std::string& manifest_path) {
  std::ifstream input(manifest_path.c_str());
  if (!input) {
    throw std::runtime_error("Cannot open historical-output manifest: " +
                             manifest_path);
  }
  std::vector<HistoricalInput> entries;
  std::string line;
  bool saw_header = false;
  while (std::getline(input, line)) {
    if (line.empty() || line[0] == '#') {
      continue;
    }
    const std::vector<std::string> fields = SplitTabComparison(line);
    if (!saw_header) {
      if (fields.size() != 4 || fields[0] != "order" ||
          fields[1] != "spectrum_id" || fields[2] != "expectation" ||
          fields[3] != "path") {
        throw std::runtime_error("Invalid historical-output manifest header");
      }
      saw_header = true;
      continue;
    }
    if (fields.size() != 4) {
      throw std::runtime_error("Malformed historical-output manifest row");
    }
    HistoricalInput entry;
    entry.order = std::stoi(fields[0]);
    entry.spectrum_id = fields[1];
    entry.expectation = fields[2];
    entry.path = fields[3];
    entries.push_back(entry);
  }
  if (entries.size() != 9) {
    throw std::runtime_error("Historical-output manifest must contain nine rows");
  }
  for (int index = 0; index < 9; ++index) {
    if (entries[static_cast<std::size_t>(index)].order != index) {
      throw std::runtime_error("Historical-output manifest order is invalid");
    }
  }
  return entries;
}

std::map<int, MigratedLikelihood> ReadMigratedSummary(
    const std::string& summary_path) {
  std::unique_ptr<TFile> file(TFile::Open(summary_path.c_str(), "READ"));
  if (!file || file->IsZombie()) {
    throw std::runtime_error("Cannot open migrated summary: " + summary_path);
  }
  TTree* tree = nullptr;
  file->GetObject("spectrum_likelihood", tree);
  if (!tree) {
    throw std::runtime_error("Missing spectrum_likelihood tree");
  }
  int order = -1;
  std::vector<double>* counts = nullptr;
  std::vector<double>* likelihood = nullptr;
  tree->SetBranchAddress("order", &order);
  tree->SetBranchAddress("Counts_exp_cm", &counts);
  tree->SetBranchAddress("FLikeValue", &likelihood);
  std::map<int, MigratedLikelihood> result;
  for (Long64_t entry = 0; entry < tree->GetEntries(); ++entry) {
    tree->GetEntry(entry);
    if (!counts || !likelihood) {
      throw std::runtime_error("Null vector in migrated summary");
    }
    result[order] = {*counts, *likelihood};
  }
  if (result.size() != 9) {
    throw std::runtime_error("Migrated summary does not contain nine spectra");
  }
  return result;
}

MigratedLikelihood ReadHistoricalOutput(const std::string& path) {
  std::unique_ptr<TFile> file(TFile::Open(path.c_str(), "READ"));
  if (!file || file->IsZombie()) {
    throw std::runtime_error("Cannot open historical likelihood output: " + path);
  }
  TTree* tree = nullptr;
  file->GetObject("treeSysErr", tree);
  if (!tree || tree->GetEntries() != 1) {
    throw std::runtime_error("Invalid historical treeSysErr in " + path);
  }
  std::vector<double>* counts = nullptr;
  std::vector<double>* likelihood = nullptr;
  tree->SetBranchAddress("Counts_exp_cm", &counts);
  tree->SetBranchAddress("FLikeValue", &likelihood);
  tree->GetEntry(0);
  if (!counts || !likelihood) {
    throw std::runtime_error("Null vector in historical output: " + path);
  }
  return {*counts, *likelihood};
}

double MaxAbsoluteDifference(const std::vector<double>& left,
                             const std::vector<double>& right) {
  if (left.size() != right.size()) {
    return -1.0;
  }
  double maximum = 0.0;
  for (std::size_t index = 0; index < left.size(); ++index) {
    maximum = std::max(maximum, std::abs(left[index] - right[index]));
  }
  return maximum;
}

}  // namespace

void CompareHistoricalLikelihood(const char* migrated_summary,
                                 const char* historical_manifest,
                                 const char* output_tsv,
                                 double tolerance = 1e-8) {
  const std::map<int, MigratedLikelihood> migrated =
      ReadMigratedSummary(migrated_summary);
  const std::vector<HistoricalInput> historical =
      ReadHistoricalManifest(historical_manifest);
  std::ofstream report(output_tsv);
  if (!report) {
    throw std::runtime_error("Cannot create comparison report");
  }
  report << std::setprecision(17);
  report << "order\tspectrum_id\texpectation\thistorical_counts_length"
            "\tmigrated_counts_length\tmax_abs_counts_difference"
            "\thistorical_likelihood_length\tmigrated_likelihood_length"
            "\tmax_abs_likelihood_difference\tcomparison_status\n";

  bool unexpected_failure = false;
  for (const HistoricalInput& input : historical) {
    const MigratedLikelihood old_output = ReadHistoricalOutput(input.path);
    const MigratedLikelihood& new_output = migrated.at(input.order);
    const double counts_difference = MaxAbsoluteDifference(
        old_output.counts_exp_cm, new_output.counts_exp_cm);
    const double likelihood_difference = MaxAbsoluteDifference(
        old_output.absolute_log_likelihood, new_output.absolute_log_likelihood);
    const bool matches = counts_difference >= 0.0 && likelihood_difference >= 0.0 &&
                         counts_difference <= tolerance &&
                         likelihood_difference <= tolerance;
    std::string status = matches ? "match" : "mismatch";
    if (input.expectation == "expected_match" && !matches) {
      unexpected_failure = true;
      status = "unexpected_mismatch";
    } else if (input.expectation == "known_overwritten" && !matches) {
      status = "expected_mismatch_overwritten_center";
    }
    report << input.order << "\t" << input.spectrum_id << "\t"
           << input.expectation << "\t" << old_output.counts_exp_cm.size()
           << "\t" << new_output.counts_exp_cm.size() << "\t"
           << counts_difference << "\t"
           << old_output.absolute_log_likelihood.size() << "\t"
           << new_output.absolute_log_likelihood.size() << "\t"
           << likelihood_difference << "\t" << status << "\n";
  }
  report.close();
  if (unexpected_failure) {
    throw std::runtime_error(
        "At least one historical output expected to match did not match");
  }
  std::cout << "Wrote historical likelihood comparison to " << output_tsv
            << std::endl;
}
