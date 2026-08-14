#include <TFile.h>
#include <TSystem.h>
#include <TTree.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

struct FoldedEntry {
  std::vector<double> energy_lab;
  std::vector<double> density_lab;
};

std::map<int, FoldedEntry> ReadPortable(const char* path) {
  std::unique_ptr<TFile> input(TFile::Open(path, "READ"));
  if (!input || input->IsZombie()) {
    throw std::runtime_error(std::string("Cannot open portable output: ") + path);
  }
  TTree* tree = nullptr;
  input->GetObject("folded_spectra", tree);
  if (!tree) {
    throw std::runtime_error("Missing tree 'folded_spectra'");
  }

  int hmt_percent = 0;
  std::vector<double>* energy_lab = nullptr;
  std::vector<double>* density_lab = nullptr;
  tree->SetBranchAddress("hmt_percent", &hmt_percent);
  tree->SetBranchAddress("folded_energy_lab", &energy_lab);
  tree->SetBranchAddress("folded_density_lab", &density_lab);

  std::map<int, FoldedEntry> result;
  for (Long64_t entry = 0; entry < tree->GetEntries(); ++entry) {
    tree->GetEntry(entry);
    if (!energy_lab || !density_lab || energy_lab->size() != density_lab->size()) {
      throw std::runtime_error("Invalid portable folded-spectrum entry");
    }
    result[hmt_percent] = FoldedEntry{*energy_lab, *density_lab};
  }
  return result;
}

struct HistoricalEntry {
  std::vector<double> density_lab;
  bool lab_cm_identical = false;
};

std::map<int, HistoricalEntry> ReadHistorical(const char* path) {
  std::unique_ptr<TFile> input(TFile::Open(path, "READ"));
  if (!input || input->IsZombie()) {
    throw std::runtime_error(std::string("Cannot open historical output: ") + path);
  }
  TTree* tree = nullptr;
  input->GetObject("tree", tree);
  if (!tree) {
    throw std::runtime_error("Missing historical tree 'tree'");
  }

  int hmt_rate = 0;
  std::vector<double>* counts_lab = nullptr;
  std::vector<double>* counts_cm = nullptr;
  tree->SetBranchAddress("HMT_rate", &hmt_rate);
  tree->SetBranchAddress("counts_lab", &counts_lab);
  tree->SetBranchAddress("counts_cm", &counts_cm);

  std::map<int, HistoricalEntry> result;
  for (Long64_t entry = 0; entry < tree->GetEntries(); ++entry) {
    tree->GetEntry(entry);
    if (!counts_lab || !counts_cm) {
      throw std::runtime_error("Invalid historical folded-spectrum entry");
    }
    result[hmt_rate] =
        HistoricalEntry{*counts_lab, *counts_lab == *counts_cm};
  }
  return result;
}

void EnsureParentDirectory(const char* path) {
  const std::string full(path);
  const std::string::size_type slash = full.find_last_of('/');
  if (slash == std::string::npos) {
    return;
  }
  const std::string parent = full.substr(0, slash);
  if (!parent.empty() && gSystem->mkdir(parent.c_str(), true) != 0 &&
      gSystem->AccessPathName(parent.c_str())) {
    throw std::runtime_error("Cannot create report directory: " + parent);
  }
}

}  // namespace

void CompareHistoricalFoldedSpectra(
    const char* portable_path = "results/folded_hmt_spectra.root",
    const char* historical_path = "data/reference/BUUcurves.root",
    const char* report_path = "results/folded_shape_comparison.tsv",
    double minimum_energy_mev = 10.0, double maximum_energy_mev = 100.0) {
  if (minimum_energy_mev > maximum_energy_mev) {
    throw std::runtime_error("Invalid comparison energy interval");
  }
  const std::map<int, FoldedEntry> portable = ReadPortable(portable_path);
  const std::map<int, HistoricalEntry> historical =
      ReadHistorical(historical_path);
  if (portable.size() != 9 || historical.size() != 9) {
    throw std::runtime_error("Expected nine HMT candidates in both files");
  }

  EnsureParentDirectory(report_path);
  std::ofstream report(report_path);
  if (!report) {
    throw std::runtime_error(std::string("Cannot create report: ") + report_path);
  }
  report << std::setprecision(17);
  report << "hmt_percent\tcompared_bins\tportable_sum\thistorical_sum"
            "\tportable_to_historical_sum_ratio\tnormalized_max_abs_delta"
            "\tnormalized_l1_delta\tnormalized_rms_delta"
            "\thistorical_counts_lab_equals_counts_cm\n";

  for (const auto& item : portable) {
    const int hmt = item.first;
    const auto found = historical.find(hmt);
    if (found == historical.end()) {
      throw std::runtime_error("Missing historical HMT candidate: " +
                               std::to_string(hmt));
    }
    const FoldedEntry& modern = item.second;
    const HistoricalEntry& old = found->second;
    if (modern.density_lab.size() != old.density_lab.size()) {
      throw std::runtime_error("Folded-vector length mismatch for HMT " +
                               std::to_string(hmt));
    }

    std::vector<std::size_t> selected;
    double modern_sum = 0.0;
    double old_sum = 0.0;
    for (std::size_t index = 0; index < modern.energy_lab.size(); ++index) {
      const double energy = modern.energy_lab[index];
      if (energy >= minimum_energy_mev && energy <= maximum_energy_mev) {
        selected.push_back(index);
        modern_sum += modern.density_lab[index];
        old_sum += old.density_lab[index];
      }
    }
    if (selected.empty() || modern_sum <= 0.0 || old_sum <= 0.0) {
      throw std::runtime_error("Non-positive comparison integral for HMT " +
                               std::to_string(hmt));
    }

    double max_abs = 0.0;
    double l1 = 0.0;
    double squared = 0.0;
    for (const std::size_t index : selected) {
      const double modern_normalized = modern.density_lab[index] / modern_sum;
      const double old_normalized = old.density_lab[index] / old_sum;
      const double delta = modern_normalized - old_normalized;
      max_abs = std::max(max_abs, std::abs(delta));
      l1 += std::abs(delta);
      squared += delta * delta;
    }
    const double rms = std::sqrt(squared / selected.size());
    report << hmt << '\t' << selected.size() << '\t' << modern_sum << '\t'
           << old_sum << '\t' << modern_sum / old_sum << '\t' << max_abs
           << '\t' << l1 << '\t' << rms << '\t'
           << (old.lab_cm_identical ? 1 : 0) << '\n';
  }
}
