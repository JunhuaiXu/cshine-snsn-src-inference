#include "DisplayTables.hh"

#include <TBranch.h>
#include <TFile.h>
#include <TH1D.h>
#include <TSystem.h>
#include <TTree.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

const int kDisplayExpectedSpectra = 9;
const int kDisplayOriginalBins = 200;
const int kDisplayRetainedOriginalBins = 100;
const int kDisplayRebin = 4;
const int kDisplayTheoryPoints = 100;
const double kDisplayDopplerFactor = 1.04631;

struct SpectrumSource {
  int order = -1;
  std::string spectrum_id;
  std::string role;
  std::string path;
};

struct RawHistogram {
  std::vector<double> counts;
  std::vector<double> errors;
};

void DisplayRequireBranch(TTree* tree, const std::string& name) {
  if (!tree->GetBranch(name.c_str())) {
    throw std::runtime_error("Missing branch: " + name);
  }
}

std::string DisplayJoinPath(const std::string& directory,
                            const std::string& name) {
  if (directory.empty() || directory.back() == '/') {
    return directory + name;
  }
  return directory + "/" + name;
}

void DisplayRequireWritableOutput(const std::string& path, bool overwrite) {
  if (!overwrite && !gSystem->AccessPathName(path.c_str())) {
    throw std::runtime_error("Output exists; use overwrite=true to replace: " +
                             path);
  }
}

std::vector<SpectrumSource> ReadDisplaySpectrumSources(
    const std::string& likelihood_summary_path) {
  std::unique_ptr<TFile> input(
      TFile::Open(likelihood_summary_path.c_str(), "READ"));
  if (!input || input->IsZombie()) {
    throw std::runtime_error("Cannot open likelihood summary: " +
                             likelihood_summary_path);
  }
  TTree* tree = nullptr;
  input->GetObject("spectrum_likelihood", tree);
  if (!tree || tree->GetEntries() != kDisplayExpectedSpectra) {
    throw std::runtime_error(
        "likelihood summary must contain nine spectrum_likelihood entries");
  }
  DisplayRequireBranch(tree, "order");
  DisplayRequireBranch(tree, "spectrum_id");
  DisplayRequireBranch(tree, "role");
  DisplayRequireBranch(tree, "input_file");

  int order = -1;
  std::string* spectrum_id = nullptr;
  std::string* role = nullptr;
  std::string* input_file = nullptr;
  if (tree->SetBranchAddress("order", &order) < 0 ||
      tree->SetBranchAddress("spectrum_id", &spectrum_id) < 0 ||
      tree->SetBranchAddress("role", &role) < 0 ||
      tree->SetBranchAddress("input_file", &input_file) < 0) {
    throw std::runtime_error("Cannot bind likelihood-summary source branches");
  }

  std::map<int, SpectrumSource> by_order;
  for (Long64_t entry = 0; entry < tree->GetEntries(); ++entry) {
    if (tree->GetEntry(entry) <= 0) {
      throw std::runtime_error(
          "Cannot read source metadata from likelihood summary");
    }
    if (!spectrum_id || !role || !input_file) {
      throw std::runtime_error("Null source metadata in likelihood summary");
    }
    SpectrumSource source;
    source.order = order;
    source.spectrum_id = *spectrum_id;
    source.role = *role;
    source.path = *input_file;
    if (by_order.count(order) != 0) {
      throw std::runtime_error("Duplicate spectrum order in likelihood summary");
    }
    by_order[order] = source;
  }

  const char* expected_ids[kDisplayExpectedSpectra] = {
      "central_0308_linear", "variation_0303_linear",
      "variation_0305_linear", "variation_0308_thu04",
      "variation_0303_thu04", "variation_0305_thu04",
      "variation_0308_thu02", "variation_0303_thu02",
      "variation_0305_thu02"};
  std::vector<SpectrumSource> result;
  for (int index = 0; index < kDisplayExpectedSpectra; ++index) {
    if (by_order.count(index) == 0) {
      throw std::runtime_error("Missing spectrum order in likelihood summary");
    }
    const SpectrumSource& source = by_order[index];
    if (source.spectrum_id != expected_ids[index] ||
        (index == 0 && source.role != "center") ||
        (index > 0 && source.role != "variation")) {
      throw std::runtime_error(
          "Likelihood summary does not follow the frozen spectrum order");
    }
    if (gSystem->AccessPathName(source.path.c_str())) {
      throw std::runtime_error("Missing experimental ROOT file: " + source.path);
    }
    result.push_back(source);
  }
  return result;
}

RawHistogram ReadDisplayRawHistogram(const std::string& path) {
  std::unique_ptr<TFile> input(TFile::Open(path.c_str(), "READ"));
  if (!input || input->IsZombie()) {
    throw std::runtime_error("Cannot open experimental ROOT file: " + path);
  }
  TH1D* histogram = nullptr;
  input->GetObject("histDiff", histogram);
  if (!histogram || histogram->GetNbinsX() != kDisplayOriginalBins ||
      std::abs(histogram->GetXaxis()->GetXmin()) > 1.0e-12 ||
      std::abs(histogram->GetXaxis()->GetXmax() - 200.0) > 1.0e-12) {
    throw std::runtime_error(
        "histDiff must be a TH1D with 200 one-MeV bins over 0--200 MeV");
  }
  RawHistogram result;
  result.counts.reserve(kDisplayOriginalBins);
  result.errors.reserve(kDisplayOriginalBins);
  for (int bin = 1; bin <= kDisplayOriginalBins; ++bin) {
    if (std::abs(histogram->GetXaxis()->GetBinWidth(bin) - 1.0) > 1.0e-12) {
      throw std::runtime_error("histDiff does not have a uniform 1 MeV axis");
    }
    result.counts.push_back(histogram->GetBinContent(bin));
    result.errors.push_back(histogram->GetBinError(bin));
  }
  return result;
}

std::vector<cshine_src::TheoryShape> ReadDisplayTheoryShapes(
    const std::string& theory_path) {
  std::unique_ptr<TFile> input(TFile::Open(theory_path.c_str(), "READ"));
  if (!input || input->IsZombie()) {
    throw std::runtime_error("Cannot open theory ROOT file: " + theory_path);
  }
  TTree* tree = nullptr;
  input->GetObject("tree", tree);
  if (!tree) {
    throw std::runtime_error("Missing TTree 'tree' in theory file");
  }
  DisplayRequireBranch(tree, "energies_cm");
  DisplayRequireBranch(tree, "counts_cm");
  DisplayRequireBranch(tree, "HMT_rate");

  std::vector<double>* energy = nullptr;
  std::vector<double>* counts = nullptr;
  int hmt_percent = -1;
  if (tree->SetBranchAddress("energies_cm", &energy) < 0 ||
      tree->SetBranchAddress("counts_cm", &counts) < 0 ||
      tree->SetBranchAddress("HMT_rate", &hmt_percent) < 0) {
    throw std::runtime_error("Cannot bind display-theory branches");
  }

  std::vector<cshine_src::TheoryShape> result;
  for (Long64_t entry = 0; entry < tree->GetEntries(); ++entry) {
    if (tree->GetEntry(entry) <= 0) {
      throw std::runtime_error("Cannot read display-theory entry");
    }
    if (!energy || !counts || energy->size() < kDisplayTheoryPoints ||
        counts->size() < kDisplayTheoryPoints) {
      throw std::runtime_error("Display-theory entry has fewer than 100 points");
    }
    cshine_src::TheoryShape shape;
    shape.hmt_percent = hmt_percent;
    shape.energy_cm_mev.assign(energy->begin(),
                               energy->begin() + kDisplayTheoryPoints);
    shape.counts_cm.assign(counts->begin(),
                           counts->begin() + kDisplayTheoryPoints);
    cshine_src::ValidateTheoryShape(shape);
    result.push_back(shape);
  }
  return result;
}

}  // namespace

void GenerateDisplayTables(const char* likelihood_summary_root,
                           const char* theory_root,
                           const char* output_directory,
                           bool transform_statistical_error = true,
                           double theory_scale_per_mev = 2.5e9,
                           bool overwrite = false) {
  const std::string summary_path(
      likelihood_summary_root ? likelihood_summary_root : "");
  const std::string theory_path(theory_root ? theory_root : "");
  const std::string output_dir(output_directory ? output_directory : "");
  if (summary_path.empty() || theory_path.empty() || output_dir.empty()) {
    throw std::runtime_error(
        "likelihood summary, theory ROOT, and output directory are required");
  }
  if (gSystem->AccessPathName(summary_path.c_str()) ||
      gSystem->AccessPathName(theory_path.c_str())) {
    throw std::runtime_error("Display-table input file is missing");
  }
  if (!std::isfinite(theory_scale_per_mev) || theory_scale_per_mev <= 0.0) {
    throw std::runtime_error("theory_scale_per_mev must be positive");
  }

  const std::vector<SpectrumSource> sources =
      ReadDisplaySpectrumSources(summary_path);
  std::vector<cshine_src::DisplayExperiment> spectra;
  spectra.reserve(sources.size());
  for (const SpectrumSource& source : sources) {
    const RawHistogram raw = ReadDisplayRawHistogram(source.path);
    spectra.push_back(cshine_src::BuildDisplayExperiment(
        raw.counts, raw.errors, 0.0, 1.0, kDisplayRebin,
        kDisplayRetainedOriginalBins, kDisplayDopplerFactor,
        transform_statistical_error));
  }
  const cshine_src::DisplayExperiment& central = spectra.front();
  const std::vector<cshine_src::DisplayExperiment> variations(
      spectra.begin() + 1, spectra.end());
  const std::vector<double> systematic =
      cshine_src::DisplaySystematicStandardDeviation(variations);

  const std::vector<cshine_src::TheoryShape> theories =
      ReadDisplayTheoryShapes(theory_path);
  const std::vector<int> selected_hmt = {0, 10, 20, 30, 40};
  const double theory_scale = theory_scale_per_mev * kDisplayRebin;
  const cshine_src::DisplayTheoryTable theory =
      cshine_src::BuildDisplayTheoryTable(theories, selected_hmt, 1, 99,
                                          theory_scale);

  gSystem->mkdir(output_dir.c_str(), true);
  const std::string experiment_path =
      DisplayJoinPath(output_dir, "ExpDATA.txt");
  const std::string theory_output_path =
      DisplayJoinPath(output_dir, "BUUDATA.txt");
  DisplayRequireWritableOutput(experiment_path, overwrite);
  DisplayRequireWritableOutput(theory_output_path, overwrite);

  std::ofstream experiment_output(experiment_path.c_str());
  std::ofstream theory_output(theory_output_path.c_str());
  if (!experiment_output || !theory_output) {
    throw std::runtime_error("Cannot create display-table output");
  }
  experiment_output << std::setprecision(17);
  theory_output << std::setprecision(17);
  for (std::size_t bin = 0; bin < central.energy_cm_mev.size(); ++bin) {
    experiment_output << central.energy_cm_mev[bin] << "\t"
                      << central.counts_cm[bin] << "\t"
                      << central.statistical_error[bin] << "\t"
                      << systematic[bin] << "\n";
  }
  for (std::size_t point = 0; point < theory.energy_cm_mev.size(); ++point) {
    theory_output << theory.energy_cm_mev[point];
    for (const std::vector<double>& values : theory.scaled_counts_cm) {
      theory_output << "\t" << values[point];
    }
    theory_output << "\n";
  }
  experiment_output.close();
  theory_output.close();
  if (!experiment_output || !theory_output) {
    throw std::runtime_error("Failed while writing display-table output");
  }

  std::cout << "Wrote 4 MeV display tables to " << output_dir
            << "; statistical-error mode = "
            << (transform_statistical_error ? "center-of-mass corrected"
                                            : "historical untransformed")
            << std::endl;
}
