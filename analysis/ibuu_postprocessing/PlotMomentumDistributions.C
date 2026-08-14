#include <TAxis.h>
#include <TCanvas.h>
#include <TColor.h>
#include <TGraph.h>
#include <TLegend.h>
#include <TROOT.h>
#include <TSystem.h>

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "SpectrumIO.hh"

namespace {

struct MomentumDistribution {
  std::vector<double> momentum;
  std::vector<double> proton;
  std::vector<double> neutron;
};

MomentumDistribution ReadMomentumCsv(const std::string& path) {
  std::ifstream stream(path);
  if (!stream) {
    throw std::runtime_error("Cannot open momentum-distribution CSV: " + path);
  }

  std::string line;
  std::getline(stream, line);  // header
  MomentumDistribution distribution;
  std::size_t line_number = 1;
  while (std::getline(stream, line)) {
    ++line_number;
    if (cshine_src::Trim(line).empty()) {
      continue;
    }
    std::replace(line.begin(), line.end(), ',', ' ');
    std::istringstream row(line);
    double momentum = 0.0;
    double proton = 0.0;
    double neutron = 0.0;
    if (!(row >> momentum >> proton >> neutron)) {
      throw std::runtime_error("Malformed CSV row " +
                               std::to_string(line_number) + " in " + path);
    }
    distribution.momentum.push_back(momentum);
    distribution.proton.push_back(proton);
    distribution.neutron.push_back(neutron);
  }
  if (distribution.momentum.empty()) {
    throw std::runtime_error("CSV contains no data rows: " + path);
  }
  return distribution;
}

TGraph* MakeMomentumGraph(const std::vector<double>& momentum,
                          const std::vector<double>& values) {
  TGraph* graph = new TGraph(static_cast<int>(momentum.size()));
  for (std::size_t index = 0; index < momentum.size(); ++index) {
    graph->SetPoint(static_cast<int>(index), momentum[index], values[index]);
  }
  return graph;
}

}  // namespace

void PlotMomentumDistributions(
    const char* lfd_csv = "data/momentum/Sn124.csv",
    const char* hmt_csv = "data/momentum/Sn124_HMT15.csv",
    const char* output_pdf = "results/momentum_distributions.pdf") {
  gROOT->SetBatch(kTRUE);
  cshine_src::EnsureOutputDirectory(output_pdf);

  const MomentumDistribution lfd = ReadMomentumCsv(lfd_csv);
  const MomentumDistribution hmt = ReadMomentumCsv(hmt_csv);

  TGraph* lfd_proton = MakeMomentumGraph(lfd.momentum, lfd.proton);
  TGraph* lfd_neutron = MakeMomentumGraph(lfd.momentum, lfd.neutron);
  TGraph* hmt_proton = MakeMomentumGraph(hmt.momentum, hmt.proton);
  TGraph* hmt_neutron = MakeMomentumGraph(hmt.momentum, hmt.neutron);

  lfd_proton->SetLineColor(kRed + 1);
  lfd_neutron->SetLineColor(kBlue + 1);
  hmt_proton->SetLineColor(kRed + 1);
  hmt_neutron->SetLineColor(kBlue + 1);
  lfd_proton->SetLineStyle(2);
  lfd_neutron->SetLineStyle(2);
  hmt_proton->SetLineStyle(1);
  hmt_neutron->SetLineStyle(1);
  for (TGraph* graph : {lfd_proton, lfd_neutron, hmt_proton, hmt_neutron}) {
    graph->SetLineWidth(2);
  }

  TCanvas canvas("c_momentum", "Initial momentum distributions", 900, 650);
  canvas.SetLeftMargin(0.16);
  canvas.SetBottomMargin(0.14);
  canvas.SetRightMargin(0.05);
  canvas.SetTopMargin(0.05);
  canvas.SetLogy();

  hmt_proton->SetTitle("");
  hmt_proton->GetXaxis()->SetTitle("k (fm^{-1})");
  hmt_proton->GetYaxis()->SetTitle("n(k) (fm^{3})");
  hmt_proton->GetYaxis()->SetTitleOffset(1.25);
  hmt_proton->GetXaxis()->SetRangeUser(0.0, 3.0);
  hmt_proton->SetMinimum(1.0e-4);
  hmt_proton->SetMaximum(2.0);
  hmt_proton->Draw("AL");
  hmt_neutron->Draw("L SAME");
  lfd_proton->Draw("L SAME");
  lfd_neutron->Draw("L SAME");

  TLegend legend(0.58, 0.62, 0.94, 0.93);
  legend.SetBorderSize(0);
  legend.SetFillStyle(0);
  legend.AddEntry(lfd_proton, "LFD proton", "l");
  legend.AddEntry(lfd_neutron, "LFD neutron", "l");
  legend.AddEntry(hmt_proton, "R_{HMT}=15% proton", "l");
  legend.AddEntry(hmt_neutron, "R_{HMT}=15% neutron", "l");
  legend.Draw();

  canvas.SaveAs(output_pdf);
  std::cout << "Saved " << output_pdf << std::endl;
}
