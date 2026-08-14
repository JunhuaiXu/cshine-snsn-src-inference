#include "../analysis/hmt_inference/RunShapeLikelihood.C"
#include "../analysis/hmt_inference/GenerateDisplayTables.C"

#include <TFile.h>
#include <TH1D.h>
#include <TSystem.h>
#include <TTree.h>

#include <cmath>
#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

void TestShapeLikelihoodRootIO(const char* base_directory = "") {
  std::string base = base_directory ? base_directory : "";
  if (base.empty()) {
    base = std::string(gSystem->TempDirectory()) +
           "/cshine_src_likelihood_test_" + std::to_string(gSystem->GetPid());
  }
  gSystem->mkdir(base.c_str(), true);
  const std::string data = base + "/data";
  const std::string output = base + "/results";
  gSystem->mkdir(data.c_str(), true);

  const char* ids[9] = {
      "central_0308_linear", "variation_0303_linear",
      "variation_0305_linear", "variation_0308_thu04",
      "variation_0303_thu04", "variation_0305_thu04",
      "variation_0308_thu02", "variation_0303_thu02",
      "variation_0305_thu02"};
  const char* roles[9] = {"center", "variation", "variation", "variation",
                          "variation", "variation", "variation", "variation",
                          "variation"};
  const char* dates[9] = {"0308", "0303", "0305", "0308", "0303",
                          "0305", "0308", "0303", "0305"};
  const char* relations[9] = {"Linear", "Linear", "Linear", "THU04", "THU04",
                              "THU04", "THU02", "THU02", "THU02"};

  for (int spectrum = 0; spectrum < 9; ++spectrum) {
    const std::string directory = data + "/" + ids[spectrum];
    gSystem->mkdir(directory.c_str(), true);
    TFile file((directory + "/spectrum_110.root").c_str(), "RECREATE");
    TH1D histogram("histDiff", "synthetic", 200, 0.0, 200.0);
    for (int bin = 1; bin <= 200; ++bin) {
      const double energy = histogram.GetBinCenter(bin);
      const double variation = 1.0 + 0.0002 * spectrum * (energy - 50.0);
      histogram.SetBinContent(bin, 1.0e5 * std::exp(-0.045 * energy) * variation);
    }
    if (spectrum == 0) {
      histogram.SetBinContent(37, -10.0);
      histogram.SetBinContent(38, -10.0);
    }
    histogram.Write();
  }

  const std::string theory_path = base + "/BUUcurves.root";
  {
    TFile file(theory_path.c_str(), "RECREATE");
    TTree tree("tree", "synthetic theory");
    std::vector<double> energies_cm;
    std::vector<double> counts_cm;
    int hmt_rate = 0;
    tree.Branch("energies_cm", &energies_cm);
    tree.Branch("counts_cm", &counts_cm);
    tree.Branch("HMT_rate", &hmt_rate);
    for (hmt_rate = 0; hmt_rate <= 40; hmt_rate += 5) {
      energies_cm.clear();
      counts_cm.clear();
      for (int point = 1; point <= 100; ++point) {
        const double energy = point * 1.04631;
        energies_cm.push_back(energy);
        counts_cm.push_back(std::exp(-(0.043 + 0.00008 * hmt_rate) * energy));
      }
      tree.Fill();
    }
    tree.Write();
  }

  const std::string manifest = base + "/registered_spectra.tsv";
  {
    std::ofstream stream(manifest.c_str());
    stream << "order\tspectrum_id\trole\tcalibration_date"
              "\thigh_energy_relation\tpath\tsha256\tsize_bytes\n";
    for (int index = 0; index < 9; ++index) {
      stream << index << "\t" << ids[index] << "\t" << roles[index] << "\t"
             << dates[index] << "\t" << relations[index] << "\t" << data
             << "/" << ids[index] << "/spectrum_110.root\tsynthetic\t0\n";
    }
  }

  RunShapeLikelihood(manifest.c_str(), theory_path.c_str(), output.c_str(), true,
                     "synthetic");
  std::unique_ptr<TFile> summary(
      TFile::Open((output + "/likelihood_summary.root").c_str(), "READ"));
  if (!summary || summary->IsZombie()) {
    throw std::runtime_error("Synthetic summary ROOT file was not created");
  }
  TTree* spectra = nullptr;
  TTree* aggregate = nullptr;
  summary->GetObject("spectrum_likelihood", spectra);
  summary->GetObject("aggregated_likelihood", aggregate);
  if (!spectra || spectra->GetEntries() != 9 || !aggregate ||
      aggregate->GetEntries() != 1) {
    throw std::runtime_error("Synthetic output tree schema is invalid");
  }
  if (gSystem->AccessPathName((output + "/flikeDATA.txt").c_str()) ||
      gSystem->AccessPathName((output + "/nonpositive_bins.tsv").c_str())) {
    throw std::runtime_error("Synthetic text outputs were not created");
  }

  const std::string display_corrected = base + "/display_corrected";
  const std::string display_historical = base + "/display_historical";
  const std::string summary_path = output + "/likelihood_summary.root";
  GenerateDisplayTables(summary_path.c_str(), theory_path.c_str(),
                        display_corrected.c_str(), true, 2.5e9, true);
  GenerateDisplayTables(summary_path.c_str(), theory_path.c_str(),
                        display_historical.c_str(), false, 2.5e9, true);

  const std::string corrected_experiment =
      display_corrected + "/ExpDATA.txt";
  const std::string historical_experiment =
      display_historical + "/ExpDATA.txt";
  const std::string corrected_theory = display_corrected + "/BUUDATA.txt";
  if (gSystem->AccessPathName(corrected_experiment.c_str()) ||
      gSystem->AccessPathName(historical_experiment.c_str()) ||
      gSystem->AccessPathName(corrected_theory.c_str())) {
    throw std::runtime_error("Synthetic display tables were not created");
  }

  std::ifstream corrected_stream(corrected_experiment.c_str());
  std::ifstream historical_stream(historical_experiment.c_str());
  double corrected_energy = 0.0;
  double corrected_counts = 0.0;
  double corrected_statistical = 0.0;
  double corrected_systematic = 0.0;
  double historical_energy = 0.0;
  double historical_counts = 0.0;
  double historical_statistical = 0.0;
  double historical_systematic = 0.0;
  corrected_stream >> corrected_energy >> corrected_counts >>
      corrected_statistical >> corrected_systematic;
  historical_stream >> historical_energy >> historical_counts >>
      historical_statistical >> historical_systematic;
  if (!corrected_stream || !historical_stream ||
      std::abs(corrected_energy - historical_energy) > 1.0e-12 ||
      std::abs(corrected_counts - historical_counts) > 1.0e-12 ||
      std::abs(corrected_systematic - historical_systematic) > 1.0e-12 ||
      std::abs(historical_statistical /
                   corrected_statistical -
               1.04631) > 1.0e-12) {
    throw std::runtime_error(
        "Display statistical-error compatibility modes are inconsistent");
  }
  std::cout << "Shape-likelihood ROOT I/O test passed in " << base << std::endl;
}

#ifndef __CLING__
int main(int argc, char** argv) {
  TestShapeLikelihoodRootIO(argc > 1 ? argv[1] : "");
  return 0;
}
#endif
