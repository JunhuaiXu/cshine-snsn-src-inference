#include "ShapeLikelihood.hh"

#include <TBranch.h>
#include <TFile.h>
#include <TH1D.h>
#include <TNamed.h>
#include <TParameter.h>
#include <TROOT.h>
#include <TSystem.h>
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

const int kExpectedSpectra = 9;
const int kOriginalBins = 200;
const int kRetainedOriginalBins = 100;
const int kLikelihoodRebin = 2;
const int kTheoryPoints = 100;
const double kDopplerFactor = 1.04631;
const double kEnergyLowCmMeV = 35.0;
const double kEnergyHighCmMeV = 100.0;

struct SpectrumInput {
  int order = -1;
  std::string spectrum_id;
  std::string role;
  std::string calibration_date;
  std::string high_energy_relation;
  std::string path;
  std::string sha256;
  long long size_bytes = -1;
};

struct SpectrumOutput {
  SpectrumInput input;
  cshine_src::ExperimentalShape experiment;
  cshine_src::ShapeLikelihoodResult likelihood;
  std::vector<double> relative_log_likelihood;
};

std::vector<std::string> SplitTab(const std::string& line) {
  std::vector<std::string> fields;
  std::stringstream stream(line);
  std::string field;
  while (std::getline(stream, field, '\t')) {
    if (!field.empty() && field.back() == '\r') {
      field.pop_back();
    }
    fields.push_back(field);
  }
  if (!line.empty() && line.back() == '\t') {
    fields.push_back("");
  }
  return fields;
}

std::map<std::string, std::size_t> HeaderIndex(
    const std::vector<std::string>& fields) {
  std::map<std::string, std::size_t> index;
  for (std::size_t column = 0; column < fields.size(); ++column) {
    index[fields[column]] = column;
  }
  const char* required[] = {"order", "spectrum_id", "role",
                            "calibration_date", "high_energy_relation", "path",
                            "sha256", "size_bytes"};
  for (const char* name : required) {
    if (index.count(name) == 0) {
      throw std::runtime_error("Runtime manifest is missing column: " +
                               std::string(name));
    }
  }
  return index;
}

std::vector<SpectrumInput> ReadManifest(const std::string& manifest_path) {
  std::ifstream input(manifest_path.c_str());
  if (!input) {
    throw std::runtime_error("Cannot open runtime manifest: " + manifest_path);
  }
  std::string line;
  std::map<std::string, std::size_t> header;
  std::vector<SpectrumInput> entries;
  while (std::getline(input, line)) {
    if (line.empty() || line[0] == '#') {
      continue;
    }
    const std::vector<std::string> fields = SplitTab(line);
    if (header.empty()) {
      header = HeaderIndex(fields);
      continue;
    }
    if (fields.size() < header.size()) {
      throw std::runtime_error("Malformed runtime-manifest row: " + line);
    }
    SpectrumInput entry;
    entry.order = std::stoi(fields[header["order"]]);
    entry.spectrum_id = fields[header["spectrum_id"]];
    entry.role = fields[header["role"]];
    entry.calibration_date = fields[header["calibration_date"]];
    entry.high_energy_relation = fields[header["high_energy_relation"]];
    entry.path = fields[header["path"]];
    entry.sha256 = fields[header["sha256"]];
    entry.size_bytes = std::stoll(fields[header["size_bytes"]]);
    entries.push_back(entry);
  }
  if (entries.size() != kExpectedSpectra) {
    throw std::runtime_error("Runtime manifest must contain exactly nine spectra");
  }

  const char* expected_id[kExpectedSpectra] = {
      "central_0308_linear", "variation_0303_linear",
      "variation_0305_linear", "variation_0308_thu04",
      "variation_0303_thu04", "variation_0305_thu04",
      "variation_0308_thu02", "variation_0303_thu02",
      "variation_0305_thu02"};
  const char* expected_date[kExpectedSpectra] = {
      "0308", "0303", "0305", "0308", "0303",
      "0305", "0308", "0303", "0305"};
  const char* expected_relation[kExpectedSpectra] = {
      "Linear", "Linear", "Linear", "THU04", "THU04",
      "THU04", "THU02", "THU02", "THU02"};
  for (int index = 0; index < kExpectedSpectra; ++index) {
    const SpectrumInput& entry = entries[static_cast<std::size_t>(index)];
    if (entry.order != index || entry.spectrum_id != expected_id[index] ||
        entry.calibration_date != expected_date[index] ||
        entry.high_energy_relation != expected_relation[index]) {
      throw std::runtime_error(
          "Runtime manifest does not follow the frozen nine-spectrum order");
    }
    if ((index == 0 && entry.role != "center") ||
        (index > 0 && entry.role != "variation")) {
      throw std::runtime_error("Invalid center/variation role in runtime manifest");
    }
    if (gSystem->AccessPathName(entry.path.c_str())) {
      throw std::runtime_error("Missing experimental ROOT file: " + entry.path);
    }
  }
  return entries;
}

void RequireBranch(TTree* tree, const std::string& branch_name) {
  if (!tree->GetBranch(branch_name.c_str())) {
    throw std::runtime_error("Missing theory branch: " + branch_name);
  }
}

std::vector<cshine_src::TheoryShape> ReadTheoryShapes(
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
  RequireBranch(tree, "energies_cm");
  RequireBranch(tree, "counts_cm");
  RequireBranch(tree, "HMT_rate");

  std::vector<double>* energy = nullptr;
  std::vector<double>* counts = nullptr;
  int hmt_percent = -1;
  if (tree->SetBranchAddress("energies_cm", &energy) < 0 ||
      tree->SetBranchAddress("counts_cm", &counts) < 0 ||
      tree->SetBranchAddress("HMT_rate", &hmt_percent) < 0) {
    throw std::runtime_error("Cannot bind the required theory branches");
  }

  std::map<int, cshine_src::TheoryShape> by_hmt;
  for (Long64_t entry = 0; entry < tree->GetEntries(); ++entry) {
    tree->GetEntry(entry);
    if (!energy || !counts || energy->size() < kTheoryPoints ||
        counts->size() < kTheoryPoints) {
      throw std::runtime_error("Theory entry has fewer than 100 usable points");
    }
    if (by_hmt.count(hmt_percent) != 0) {
      throw std::runtime_error("Duplicate theory HMT value: " +
                               std::to_string(hmt_percent));
    }
    cshine_src::TheoryShape shape;
    shape.hmt_percent = hmt_percent;
    shape.energy_cm_mev.assign(energy->begin(), energy->begin() + kTheoryPoints);
    shape.counts_cm.assign(counts->begin(), counts->begin() + kTheoryPoints);
    cshine_src::ValidateTheoryShape(shape);
    by_hmt[hmt_percent] = shape;
  }

  std::vector<cshine_src::TheoryShape> result;
  for (int hmt = 0; hmt <= 40; hmt += 5) {
    if (by_hmt.count(hmt) == 0) {
      throw std::runtime_error("Missing theory HMT value: " +
                               std::to_string(hmt));
    }
    result.push_back(by_hmt[hmt]);
  }
  if (by_hmt.size() != result.size()) {
    throw std::runtime_error("Theory tree contains unexpected HMT entries");
  }
  return result;
}

cshine_src::ExperimentalShape ReadExperimentalShape(
    const SpectrumInput& spectrum) {
  std::unique_ptr<TFile> input(TFile::Open(spectrum.path.c_str(), "READ"));
  if (!input || input->IsZombie()) {
    throw std::runtime_error("Cannot open experimental ROOT file: " +
                             spectrum.path);
  }
  TH1D* histogram = nullptr;
  input->GetObject("histDiff", histogram);
  if (!histogram) {
    throw std::runtime_error("Missing TH1D 'histDiff' in " + spectrum.path);
  }
  if (histogram->GetNbinsX() != kOriginalBins ||
      std::abs(histogram->GetXaxis()->GetXmin()) > 1e-12 ||
      std::abs(histogram->GetXaxis()->GetXmax() - 200.0) > 1e-12) {
    throw std::runtime_error(
        "histDiff must have 200 one-MeV bins spanning 0--200 MeV");
  }
  for (int bin = 1; bin <= kOriginalBins; ++bin) {
    if (std::abs(histogram->GetXaxis()->GetBinWidth(bin) - 1.0) > 1e-12) {
      throw std::runtime_error("histDiff does not have a uniform 1 MeV axis");
    }
  }
  std::vector<double> counts(static_cast<std::size_t>(kOriginalBins), 0.0);
  for (int bin = 1; bin <= kOriginalBins; ++bin) {
    counts[static_cast<std::size_t>(bin - 1)] = histogram->GetBinContent(bin);
  }
  return cshine_src::RebinAndTransformExperimentalCounts(
      counts, 0.0, 1.0, kLikelihoodRebin, kRetainedOriginalBins,
      kDopplerFactor);
}

std::string JoinPath(const std::string& directory, const std::string& name) {
  if (directory.empty() || directory.back() == '/') {
    return directory + name;
  }
  return directory + "/" + name;
}

void RequireWritableOutput(const std::string& path, bool overwrite) {
  if (!overwrite && !gSystem->AccessPathName(path.c_str())) {
    throw std::runtime_error("Output exists; use overwrite=true to replace: " +
                             path);
  }
}

std::vector<int> OneBased(const std::vector<int>& zero_based) {
  std::vector<int> result = zero_based;
  for (int& value : result) {
    ++value;
  }
  return result;
}

void WritePerSpectrumRoot(const SpectrumOutput& output,
                          const std::string& theory_path,
                          const std::string& theory_sha256,
                          const std::string& output_root) {
  std::unique_ptr<TFile> file(TFile::Open(output_root.c_str(), "RECREATE"));
  if (!file || file->IsZombie()) {
    throw std::runtime_error("Cannot create output ROOT file: " + output_root);
  }
  std::vector<double> counts = output.experiment.counts_cm;
  std::vector<double> likelihood = output.likelihood.log_likelihood;
  TTree tree("treeSysErr", "Published shape-likelihood vectors");
  tree.Branch("Counts_exp_cm", &counts);
  tree.Branch("FLikeValue", &likelihood);
  tree.Fill();
  tree.Write();

  TNamed("spectrum_id", output.input.spectrum_id.c_str()).Write();
  TNamed("input_file", output.input.path.c_str()).Write();
  TNamed("input_sha256", output.input.sha256.c_str()).Write();
  TNamed("theory_file", theory_path.c_str()).Write();
  TNamed("theory_sha256", theory_sha256.c_str()).Write();
  TNamed("likelihood_definition",
         "sum_{n_i>0} n_i log(g_i/sum_all_selected_bins g_i)")
      .Write();
  TParameter<int>("likelihood_rebin_factor", kLikelihoodRebin).Write();
  TParameter<double>("doppler_factor", kDopplerFactor).Write();
  TParameter<double>("energy_low_cm_mev", kEnergyLowCmMeV).Write();
  TParameter<double>("energy_high_cm_mev", kEnergyHighCmMeV).Write();
  file->Write();
}

void WriteSummaryRoot(const std::vector<SpectrumOutput>& outputs,
                      const std::vector<int>& hmt_percent,
                      const std::vector<double>& central_relative,
                      const std::vector<double>& systematic_stddev,
                      const std::string& theory_path,
                      const std::string& theory_sha256,
                      const std::string& output_root) {
  std::unique_ptr<TFile> file(TFile::Open(output_root.c_str(), "RECREATE"));
  if (!file || file->IsZombie()) {
    throw std::runtime_error("Cannot create summary ROOT file: " + output_root);
  }

  int order = -1;
  std::string spectrum_id;
  std::string role;
  std::string calibration_date;
  std::string high_energy_relation;
  std::string input_file;
  std::string input_sha256;
  std::vector<double> energy_exp_cm;
  std::vector<double> counts_exp_cm;
  std::vector<double> absolute_log_likelihood;
  std::vector<double> relative_log_likelihood;
  std::vector<double> theory_normalization;
  std::vector<int> selected_bins;
  std::vector<int> nonpositive_bins;
  TTree spectra("spectrum_likelihood", "Nine experimental-spectrum likelihoods");
  spectra.Branch("order", &order);
  spectra.Branch("spectrum_id", &spectrum_id);
  spectra.Branch("role", &role);
  spectra.Branch("calibration_date", &calibration_date);
  spectra.Branch("high_energy_relation", &high_energy_relation);
  spectra.Branch("input_file", &input_file);
  spectra.Branch("input_sha256", &input_sha256);
  spectra.Branch("Energy_exp_cm", &energy_exp_cm);
  spectra.Branch("Counts_exp_cm", &counts_exp_cm);
  spectra.Branch("FLikeValue", &absolute_log_likelihood);
  spectra.Branch("DeltaLogLikelihood", &relative_log_likelihood);
  spectra.Branch("TheoryNormalization", &theory_normalization);
  spectra.Branch("SelectedBinIndices", &selected_bins);
  spectra.Branch("NonpositiveSelectedBinIndices", &nonpositive_bins);

  for (const SpectrumOutput& output : outputs) {
    order = output.input.order;
    spectrum_id = output.input.spectrum_id;
    role = output.input.role;
    calibration_date = output.input.calibration_date;
    high_energy_relation = output.input.high_energy_relation;
    input_file = output.input.path;
    input_sha256 = output.input.sha256;
    energy_exp_cm = output.experiment.energy_cm_mev;
    counts_exp_cm = output.experiment.counts_cm;
    absolute_log_likelihood = output.likelihood.log_likelihood;
    relative_log_likelihood = output.relative_log_likelihood;
    theory_normalization = output.likelihood.theory_normalization;
    selected_bins = OneBased(output.likelihood.selected_bin_indices);
    nonpositive_bins = OneBased(
        output.likelihood.nonpositive_selected_bin_indices);
    spectra.Fill();
  }
  spectra.Write();

  std::vector<int> hmt = hmt_percent;
  std::vector<double> central = central_relative;
  std::vector<double> systematic = systematic_stddev;
  TTree aggregate("aggregated_likelihood", "Central likelihood and systematic spread");
  aggregate.Branch("HMT_rate", &hmt);
  aggregate.Branch("CentralDeltaLogLikelihood", &central);
  aggregate.Branch("SystematicStdDev", &systematic);
  aggregate.Fill();
  aggregate.Write();

  TNamed("theory_file", theory_path.c_str()).Write();
  TNamed("theory_sha256", theory_sha256.c_str()).Write();
  TNamed("root_version", gROOT->GetVersion()).Write();
  TParameter<int>("likelihood_rebin_factor", kLikelihoodRebin).Write();
  TParameter<double>("doppler_factor", kDopplerFactor).Write();
  TParameter<double>("energy_low_cm_mev", kEnergyLowCmMeV).Write();
  TParameter<double>("energy_high_cm_mev", kEnergyHighCmMeV).Write();
  file->Write();
}

}  // namespace

void RunShapeLikelihood(const char* runtime_manifest,
                        const char* theory_root,
                        const char* output_directory,
                        bool overwrite = false,
                        const char* theory_sha256 = "") {
  const std::string manifest_path(runtime_manifest ? runtime_manifest : "");
  const std::string theory_path(theory_root ? theory_root : "");
  const std::string output_dir(output_directory ? output_directory : "");
  if (manifest_path.empty() || theory_path.empty() || output_dir.empty()) {
    throw std::runtime_error(
        "runtime manifest, theory ROOT file, and output directory are required");
  }
  if (gSystem->AccessPathName(theory_path.c_str())) {
    throw std::runtime_error("Missing theory ROOT file: " + theory_path);
  }

  const std::vector<SpectrumInput> inputs = ReadManifest(manifest_path);
  const std::vector<cshine_src::TheoryShape> theories =
      ReadTheoryShapes(theory_path);
  std::vector<SpectrumOutput> outputs;
  outputs.reserve(inputs.size());
  for (const SpectrumInput& input : inputs) {
    SpectrumOutput output;
    output.input = input;
    output.experiment = ReadExperimentalShape(input);
    output.likelihood = cshine_src::ComputeShapeLikelihood(
        output.experiment, theories, kEnergyLowCmMeV, kEnergyHighCmMeV);
    output.relative_log_likelihood =
        cshine_src::RelativeToFirst(output.likelihood.log_likelihood);
    outputs.push_back(output);
  }

  const std::vector<int>& hmt_percent = outputs.front().likelihood.hmt_percent;
  const std::vector<double>& central_relative =
      outputs.front().relative_log_likelihood;
  std::vector<double> systematic_stddev(hmt_percent.size(), 0.0);
  for (std::size_t hmt = 1; hmt < hmt_percent.size(); ++hmt) {
    std::vector<double> variations;
    for (std::size_t spectrum = 1; spectrum < outputs.size(); ++spectrum) {
      variations.push_back(outputs[spectrum].relative_log_likelihood[hmt]);
    }
    systematic_stddev[hmt] = cshine_src::SampleStandardDeviation(variations);
  }

  gSystem->mkdir(output_dir.c_str(), true);
  const std::string summary_root =
      JoinPath(output_dir, "likelihood_summary.root");
  const std::string flike_text = JoinPath(output_dir, "flikeDATA.txt");
  const std::string values_text =
      JoinPath(output_dir, "likelihood_values.tsv");
  const std::string nonpositive_text =
      JoinPath(output_dir, "nonpositive_bins.tsv");
  RequireWritableOutput(summary_root, overwrite);
  RequireWritableOutput(flike_text, overwrite);
  RequireWritableOutput(values_text, overwrite);
  RequireWritableOutput(nonpositive_text, overwrite);
  for (const SpectrumOutput& output : outputs) {
    const std::string directory = JoinPath(output_dir, output.input.spectrum_id);
    gSystem->mkdir(directory.c_str(), true);
    RequireWritableOutput(JoinPath(directory, "SpectrumAndLikeFunc.root"),
                          overwrite);
  }

  for (const SpectrumOutput& output : outputs) {
    WritePerSpectrumRoot(
        output, theory_path, theory_sha256 ? theory_sha256 : "",
        JoinPath(JoinPath(output_dir, output.input.spectrum_id),
                 "SpectrumAndLikeFunc.root"));
  }
  WriteSummaryRoot(outputs, hmt_percent, central_relative, systematic_stddev,
                   theory_path, theory_sha256 ? theory_sha256 : "",
                   summary_root);

  std::ofstream flike(flike_text.c_str());
  std::ofstream values(values_text.c_str());
  std::ofstream nonpositive(nonpositive_text.c_str());
  if (!flike || !values || !nonpositive) {
    throw std::runtime_error("Cannot create likelihood text outputs");
  }
  flike << std::setprecision(17);
  values << std::setprecision(17);
  nonpositive << std::setprecision(17);
  values << "order\tspectrum_id\trole\thmt_percent\tlog_likelihood"
            "\tdelta_log_likelihood\ttheory_normalization\n";
  nonpositive << "order\tspectrum_id\trebinned_bin\tenergy_lab_mev"
                 "\tenergy_cm_mev\tcounts_cm\n";
  for (std::size_t hmt = 0; hmt < hmt_percent.size(); ++hmt) {
    flike << central_relative[hmt] << "\t" << systematic_stddev[hmt] << "\n";
  }
  for (const SpectrumOutput& output : outputs) {
    for (std::size_t hmt = 0; hmt < hmt_percent.size(); ++hmt) {
      values << output.input.order << "\t" << output.input.spectrum_id << "\t"
             << output.input.role << "\t" << hmt_percent[hmt] << "\t"
             << output.likelihood.log_likelihood[hmt] << "\t"
             << output.relative_log_likelihood[hmt] << "\t"
             << output.likelihood.theory_normalization[hmt] << "\n";
    }
    for (int zero_based :
         output.likelihood.nonpositive_selected_bin_indices) {
      const std::size_t index = static_cast<std::size_t>(zero_based);
      nonpositive << output.input.order << "\t" << output.input.spectrum_id
                  << "\t" << (zero_based + 1) << "\t"
                  << output.experiment.energy_lab_mev[index] << "\t"
                  << output.experiment.energy_cm_mev[index] << "\t"
                  << output.experiment.counts_cm[index] << "\n";
    }
  }

  std::cout << "Wrote nine-spectrum shape likelihood to " << output_dir
            << std::endl;
}
