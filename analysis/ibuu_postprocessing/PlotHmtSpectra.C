#include "SpectrumIO.hh"

#include <TAxis.h>
#include <TCanvas.h>
#include <TColor.h>
#include <TLegend.h>
#include <TROOT.h>
#include <TString.h>

#include <algorithm>
#include <array>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

void PlotHmtSpectra(const char* input_root = "data/ibuu",
                    const char* output_pdf =
                        "results/ibuu_hmt_spectra.pdf") {
  gROOT->SetBatch(kTRUE);
  cshine_src::EnsureOutputDirectory(output_pdf);

  const std::array<int, 9> hmt_percent = {0, 5, 10, 15, 20, 25, 30, 35, 40};
  const std::array<int, 9> colors = {
      kBlack, kRed + 1, kBlue + 1, kGreen + 2, kMagenta + 1,
      kOrange + 7, kCyan + 2, kViolet + 1, kGray + 2};

  std::vector<TGraph*> graphs;
  double positive_minimum = std::numeric_limits<double>::max();
  double maximum = 0.0;

  for (std::size_t index = 0; index < hmt_percent.size(); ++index) {
    const std::string path =
        Form("%s/124Sn124Sn25MeV/IMD2/-1/%d/average.fpho", input_root,
             hmt_percent[index]);
    const cshine_src::Spectrum spectrum =
        cshine_src::ReadTwoColumnSpectrum(path);
    TGraph* graph = cshine_src::MakeGraph(spectrum);
    graph->SetLineColor(colors[index]);
    graph->SetLineStyle(static_cast<int>(index % 5) + 1);
    graph->SetLineWidth(2);
    graphs.push_back(graph);

    for (double value : spectrum.value) {
      if (value > 0.0) {
        positive_minimum = std::min(positive_minimum, value);
        maximum = std::max(maximum, value);
      }
    }
  }

  if (!(maximum > 0.0) || positive_minimum == std::numeric_limits<double>::max()) {
    throw std::runtime_error("No positive probability values were found");
  }

  TCanvas canvas("c_hmt_spectra", "IBUU HMT spectra", 900, 650);
  canvas.SetLeftMargin(0.16);
  canvas.SetBottomMargin(0.14);
  canvas.SetRightMargin(0.05);
  canvas.SetTopMargin(0.05);
  canvas.SetLogy();

  TGraph* frame = graphs.front();
  frame->SetTitle("");
  frame->GetXaxis()->SetTitle("E_{#gamma}^{cm} (MeV)");
  frame->GetYaxis()->SetTitle(
      "d^{2}P_{#gamma}/dE_{#gamma}d#Omega (MeV^{-1} sr^{-1})");
  frame->GetYaxis()->SetTitleOffset(1.25);
  frame->GetXaxis()->SetRangeUser(0.0, 100.0);
  frame->SetMinimum(positive_minimum * 0.5);
  frame->SetMaximum(maximum * 2.0);
  frame->Draw("AL");
  for (std::size_t index = 1; index < graphs.size(); ++index) {
    graphs[index]->Draw("L SAME");
  }

  TLegend legend(0.68, 0.42, 0.94, 0.93);
  legend.SetBorderSize(0);
  legend.SetFillStyle(0);
  for (std::size_t index = 0; index < graphs.size(); ++index) {
    legend.AddEntry(graphs[index],
                    Form("R_{HMT} = %d%%", hmt_percent[index]), "l");
  }
  legend.Draw();

  canvas.SaveAs(output_pdf);
  std::cout << "Saved " << output_pdf << std::endl;
}

