#include "FastBackgroundInference.hh"

#include <TBranch.h>
#include <TFile.h>
#include <TH1D.h>
#include <TSystem.h>
#include <TTree.h>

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

const int kInputBins = 200;
const int kTheoryPoints = 100;

struct RawHistogram {
  std::vector<double> counts;
  std::vector<double> errors;
};

void RequireBranch(TTree* tree, const char* name) {
  if (!tree->GetBranch(name)) {
    throw std::runtime_error(std::string("Missing theory branch: ") + name);
  }
}

std::string JoinPath(const std::string& directory, const std::string& name) {
  if (directory.empty() || directory.back() == '/') {
    return directory + name;
  }
  return directory + "/" + name;
}

void RequireWritable(const std::string& path, bool overwrite) {
  if (!overwrite && !gSystem->AccessPathName(path.c_str())) {
    throw std::runtime_error("Output exists; use overwrite=true: " + path);
  }
}

RawHistogram ReadFastHistogram(const std::string& path) {
  std::unique_ptr<TFile> input(TFile::Open(path.c_str(), "READ"));
  if (!input || input->IsZombie()) {
    throw std::runtime_error("Cannot open fast-background spectrum: " + path);
  }
  TH1D* histogram = nullptr;
  input->GetObject("histDiff", histogram);
  if (!histogram || histogram->GetNbinsX() != kInputBins ||
      std::abs(histogram->GetXaxis()->GetXmin()) > 1.0e-12 ||
      std::abs(histogram->GetXaxis()->GetXmax() - 200.0) > 1.0e-12) {
    throw std::runtime_error(
        "histDiff must be a TH1D with 200 one-MeV bins over 0--200 MeV");
  }

  RawHistogram result;
  result.counts.reserve(kInputBins);
  result.errors.reserve(kInputBins);
  for (int bin = 1; bin <= kInputBins; ++bin) {
    if (std::abs(histogram->GetXaxis()->GetBinWidth(bin) - 1.0) > 1.0e-12) {
      throw std::runtime_error("histDiff does not have a uniform 1 MeV axis");
    }
    result.counts.push_back(histogram->GetBinContent(bin));
    result.errors.push_back(histogram->GetBinError(bin));
  }
  return result;
}

std::vector<cshine_src::TheoryShape> ReadTheoryShapes(
    const std::string& path) {
  std::unique_ptr<TFile> input(TFile::Open(path.c_str(), "READ"));
  if (!input || input->IsZombie()) {
    throw std::runtime_error("Cannot open folded-theory ROOT file: " + path);
  }
  TTree* tree = nullptr;
  input->GetObject("tree", tree);
  if (!tree) {
    throw std::runtime_error("Missing TTree 'tree' in folded-theory file");
  }
  RequireBranch(tree, "energies_cm");
  RequireBranch(tree, "counts_cm");
  RequireBranch(tree, "HMT_rate");

  std::vector<double>* energies = nullptr;
  std::vector<double>* counts = nullptr;
  int hmt_percent = -1;
  if (tree->SetBranchAddress("energies_cm", &energies) < 0 ||
      tree->SetBranchAddress("counts_cm", &counts) < 0 ||
      tree->SetBranchAddress("HMT_rate", &hmt_percent) < 0) {
    throw std::runtime_error("Cannot bind folded-theory branches");
  }

  std::map<int, cshine_src::TheoryShape> by_hmt;
  for (Long64_t entry = 0; entry < tree->GetEntries(); ++entry) {
    if (tree->GetEntry(entry) <= 0 || !energies || !counts ||
        energies->size() < kTheoryPoints || counts->size() < kTheoryPoints) {
      throw std::runtime_error("Invalid folded-theory entry");
    }
    if (by_hmt.count(hmt_percent) != 0) {
      throw std::runtime_error("Duplicate folded-theory HMT value");
    }
    cshine_src::TheoryShape shape;
    shape.hmt_percent = hmt_percent;
    shape.energy_cm_mev.assign(energies->begin(),
                               energies->begin() + kTheoryPoints);
    shape.counts_cm.assign(counts->begin(),
                           counts->begin() + kTheoryPoints);
    cshine_src::ValidateTheoryShape(shape);
    by_hmt[hmt_percent] = shape;
  }

  std::vector<cshine_src::TheoryShape> result;
  for (int hmt = 0; hmt <= 40; hmt += 5) {
    if (by_hmt.count(hmt) == 0) {
      throw std::runtime_error("Missing folded-theory HMT value: " +
                               std::to_string(hmt));
    }
    result.push_back(by_hmt[hmt]);
  }
  if (by_hmt.size() != result.size()) {
    throw std::runtime_error("Folded-theory tree has unexpected HMT entries");
  }
  return result;
}

}  // namespace

void RunFastBackgroundInference(const char* spectrum_root,
                                const char* theory_root,
                                const char* output_directory,
                                double theory_scale_per_mev = 1.7e9,
                                bool overwrite = false) {
  const std::string spectrum_path(spectrum_root ? spectrum_root : "");
  const std::string theory_path(theory_root ? theory_root : "");
  const std::string output_dir(output_directory ? output_directory : "");
  if (spectrum_path.empty() || theory_path.empty() || output_dir.empty()) {
    throw std::runtime_error(
        "spectrum ROOT, theory ROOT, and output directory are required");
  }

  const RawHistogram raw = ReadFastHistogram(spectrum_path);
  const std::vector<cshine_src::TheoryShape> theories =
      ReadTheoryShapes(theory_path);
  const cshine_src::FastBackgroundProducts products =
      cshine_src::BuildFastBackgroundProducts(
          raw.counts, raw.errors, theories, theory_scale_per_mev);

  gSystem->mkdir(output_dir.c_str(), true);
  const std::string experiment_path = JoinPath(output_dir, "ExpDATA.txt");
  const std::string theory_output_path = JoinPath(output_dir, "BUUDATA.txt");
  const std::string likelihood_path =
      JoinPath(output_dir, "likelihood_values.tsv");
  const std::string nonpositive_path =
      JoinPath(output_dir, "nonpositive_bins.tsv");
  RequireWritable(experiment_path, overwrite);
  RequireWritable(theory_output_path, overwrite);
  RequireWritable(likelihood_path, overwrite);
  RequireWritable(nonpositive_path, overwrite);

  std::ofstream experiment_output(experiment_path.c_str());
  std::ofstream theory_output(theory_output_path.c_str());
  std::ofstream likelihood_output(likelihood_path.c_str());
  std::ofstream nonpositive_output(nonpositive_path.c_str());
  if (!experiment_output || !theory_output || !likelihood_output ||
      !nonpositive_output) {
    throw std::runtime_error("Cannot create fast-background output tables");
  }
  experiment_output << std::setprecision(17);
  theory_output << std::setprecision(17);
  likelihood_output << std::setprecision(17);
  nonpositive_output << std::setprecision(17);

  for (std::size_t bin = 0;
       bin < products.display_experiment.energy_cm_mev.size(); ++bin) {
    experiment_output
        << products.display_experiment.energy_cm_mev[bin] << "\t"
        << products.display_experiment.counts_cm[bin] << "\t"
        << products.display_experiment.statistical_error[bin] << "\n";
  }
  for (std::size_t point = 0;
       point < products.display_theory.energy_cm_mev.size(); ++point) {
    theory_output << products.display_theory.energy_cm_mev[point];
    for (const std::vector<double>& values :
         products.display_theory.scaled_counts_cm) {
      theory_output << "\t" << values[point];
    }
    theory_output << "\n";
  }

  likelihood_output << "# hmt_percent\tlog_likelihood\n";
  for (std::size_t index = 0;
       index < products.likelihood.hmt_percent.size(); ++index) {
    likelihood_output << products.likelihood.hmt_percent[index] << "\t"
                      << products.likelihood.log_likelihood[index] << "\n";
  }
  nonpositive_output << "# rebinned_index\tenergy_cm_mev\tcounts_cm\n";
  for (int index : products.likelihood.nonpositive_selected_bin_indices) {
    const std::size_t bin = static_cast<std::size_t>(index);
    nonpositive_output << index << "\t"
                       << products.likelihood_experiment.energy_cm_mev[bin]
                       << "\t"
                       << products.likelihood_experiment.counts_cm[bin]
                       << "\n";
  }

  experiment_output.close();
  theory_output.close();
  likelihood_output.close();
  nonpositive_output.close();
  if (!experiment_output || !theory_output || !likelihood_output ||
      !nonpositive_output) {
    throw std::runtime_error("Failed while writing fast-background outputs");
  }

  std::cout << "Wrote fast-background 4 MeV display tables and 2 MeV "
               "likelihood to "
            << output_dir << std::endl;
}
