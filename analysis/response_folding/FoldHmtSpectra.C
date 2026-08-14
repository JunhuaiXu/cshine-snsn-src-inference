#include "ResponseFolding.hh"

#include <TFile.h>
#include <TNamed.h>
#include <TROOT.h>
#include <TString.h>
#include <TTree.h>
#include <TSystem.h>

#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

void FoldHmtSpectra(
    const char* input_root = "data/ibuu",
    const char* matrix_path = "data/response/matrix_beam_target_130_nosat.root",
    const char* output_path = "results/folded_hmt_spectra.root",
    const char* object_name = "matrix_total", int analysis_bins = 100,
    double doppler_factor = 1.04631, bool overwrite = false) {
  gROOT->SetBatch(kTRUE);
  if (!overwrite && !gSystem->AccessPathName(output_path)) {
    throw std::runtime_error(std::string("Output already exists: ") + output_path +
                             ". Pass overwrite=true to replace it.");
  }
  cshine_src::EnsureOutputDirectory(output_path);

  const TMatrixT<double> response =
      cshine_src::LoadResponseMatrix(matrix_path, object_name);
  const cshine_src::MatrixSummary matrix_summary =
      cshine_src::SummarizeResponseMatrix(response);
  if (response.GetNrows() != 130 || response.GetNcols() != 130) {
    throw std::runtime_error(
        "Published CSHINE-Gamma response must be a 130 x 130 matrix");
  }
  if (matrix_summary.negative_elements != 0) {
    throw std::runtime_error("Response matrix contains negative elements");
  }
  if (analysis_bins <= 0 || analysis_bins > response.GetNrows()) {
    throw std::runtime_error("analysis_bins is outside the response output grid");
  }

  std::unique_ptr<TFile> output(TFile::Open(output_path, "RECREATE"));
  if (!output || output->IsZombie()) {
    throw std::runtime_error(std::string("Cannot create output: ") + output_path);
  }

  TTree tree("folded_spectra", "IBUU spectra after the CSHINE-Gamma response");
  int hmt_percent = 0;
  int response_rows = response.GetNrows();
  int response_columns = response.GetNcols();
  int retained_output_bins = analysis_bins;
  double stored_doppler_factor = doppler_factor;
  std::vector<double> source_energy_cm;
  std::vector<double> source_density_cm;
  std::vector<double> response_input_energy_lab;
  std::vector<double> response_input_density_lab;
  std::vector<double> folded_energy_lab;
  std::vector<double> folded_density_lab;
  std::vector<double> folded_energy_cm;
  std::vector<double> folded_density_cm;

  tree.Branch("hmt_percent", &hmt_percent);
  tree.Branch("response_rows", &response_rows);
  tree.Branch("response_columns", &response_columns);
  tree.Branch("retained_output_bins", &retained_output_bins);
  tree.Branch("doppler_factor", &stored_doppler_factor);
  tree.Branch("source_energy_cm", &source_energy_cm);
  tree.Branch("source_density_cm", &source_density_cm);
  tree.Branch("response_input_energy_lab", &response_input_energy_lab);
  tree.Branch("response_input_density_lab", &response_input_density_lab);
  tree.Branch("folded_energy_lab", &folded_energy_lab);
  tree.Branch("folded_density_lab", &folded_density_lab);
  tree.Branch("folded_energy_cm", &folded_energy_cm);
  tree.Branch("folded_density_cm", &folded_density_cm);

  const std::array<int, 9> hmt_values = {0, 5, 10, 15, 20, 25, 30, 35, 40};
  response_input_energy_lab = cshine_src::UnitMeVEnergyGrid(response.GetNcols());
  folded_energy_lab = cshine_src::UnitMeVEnergyGrid(analysis_bins);
  folded_energy_cm =
      cshine_src::LabGridToCmGrid(folded_energy_lab, doppler_factor);

  for (const int candidate : hmt_values) {
    hmt_percent = candidate;
    const std::string source_path =
        Form("%s/124Sn124Sn25MeV/IMD2/-1/%d/average.fpho", input_root,
             candidate);
    const cshine_src::Spectrum source =
        cshine_src::ReadTwoColumnSpectrum(source_path);
    source_energy_cm = source.energy;
    source_density_cm = source.value;
    response_input_density_lab = cshine_src::SampleCmDensityOnLabGrid(
        source, response.GetNcols(), doppler_factor);

    const std::vector<double> complete_folded =
        cshine_src::ApplyResponse(response, response_input_density_lab);
    folded_density_lab.assign(complete_folded.begin(),
                              complete_folded.begin() + analysis_bins);
    folded_density_cm =
        cshine_src::LabDensityToCmDensity(folded_density_lab, doppler_factor);
    tree.Fill();
  }

  TNamed matrix_reference("response_matrix_reference",
                          (std::string(matrix_path) + ":" + object_name).c_str());
  TNamed theory_input_root("ibuu_input_root", input_root);
  TNamed output_contract_version("output_contract_version",
                                 "cshine-src-folded-spectra-v1");
  TNamed transform_contract(
      "reference_frame_contract",
      "E_cm=L*E_lab; density_cm=density_lab/L; inverse source transform "
      "uses density_lab=L*density_cm(E_cm=L*E_lab)");
  output->cd();
  tree.Write();
  matrix_reference.Write();
  theory_input_root.Write();
  output_contract_version.Write();
  transform_contract.Write();
  output->Close();

  std::cout << "Folded nine HMT spectra with a " << response_rows << " x "
            << response_columns << " response matrix; saved " << output_path
            << std::endl;
}
