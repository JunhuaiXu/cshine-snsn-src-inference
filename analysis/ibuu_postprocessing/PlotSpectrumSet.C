#include "SpectrumIO.hh"

#include <TAxis.h>
#include <TCanvas.h>
#include <TColor.h>
#include <TLegend.h>
#include <TROOT.h>

#include <algorithm>
#include <array>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <vector>

void PlotSpectrumSet(const char* manifest_path =
                         "config/spectrum_set.example.tsv",
                     const char* output_pdf =
                         "results/theory_comparison.pdf",
                     const char* x_title = "E_{#gamma}^{cm} (MeV)",
                     const char* y_title =
                         "d^{2}P_{#gamma}/dE_{#gamma}d#Omega "
                         "(MeV^{-1} sr^{-1})",
                     bool log_y = true) {
  gROOT->SetBatch(kTRUE);
  cshine_src::EnsureOutputDirectory(output_pdf);

  const std::vector<cshine_src::SpectrumEntry> entries =
      cshine_src::ReadSpectrumManifest(manifest_path);
  const std::array<int, 8> colors = {
      kBlack, kRed + 1, kBlue + 1, kGreen + 2,
      kMagenta + 1, kOrange + 7, kCyan + 2, kViolet + 1};

  std::vector<TGraph*> graphs;
  double positive_minimum = std::numeric_limits<double>::max();
  double maximum = 0.0;
  for (std::size_t index = 0; index < entries.size(); ++index) {
    const cshine_src::Spectrum spectrum =
        cshine_src::ReadTwoColumnSpectrum(entries[index].path);
    TGraph* graph = cshine_src::MakeGraph(spectrum, entries[index].scale);
    graph->SetLineColor(colors[index % colors.size()]);
    graph->SetLineStyle(static_cast<int>(index % 5) + 1);
    graph->SetLineWidth(2);
    graphs.push_back(graph);
    for (double value : spectrum.value) {
      const double scaled = entries[index].scale * value;
      if (scaled > 0.0) {
        positive_minimum = std::min(positive_minimum, scaled);
        maximum = std::max(maximum, scaled);
      }
    }
  }

  if (graphs.empty() || !(maximum > 0.0)) {
    throw std::runtime_error("No positive spectra are available for plotting");
  }

  TCanvas canvas("c_spectrum_set", "IBUU spectrum comparison", 900, 650);
  canvas.SetLeftMargin(0.16);
  canvas.SetBottomMargin(0.14);
  canvas.SetRightMargin(0.05);
  canvas.SetTopMargin(0.05);
  canvas.SetLogy(log_y);

  TGraph* frame = graphs.front();
  frame->SetTitle("");
  frame->GetXaxis()->SetTitle(x_title);
  frame->GetYaxis()->SetTitle(y_title);
  frame->GetYaxis()->SetTitleOffset(1.25);
  frame->GetXaxis()->SetRangeUser(0.0, 100.0);
  if (log_y) {
    frame->SetMinimum(positive_minimum * 0.5);
  }
  frame->SetMaximum(maximum * 2.0);
  frame->Draw("AL");
  for (std::size_t index = 1; index < graphs.size(); ++index) {
    graphs[index]->Draw("L SAME");
  }

  TLegend legend(0.60, 0.62, 0.94, 0.93);
  legend.SetBorderSize(0);
  legend.SetFillStyle(0);
  for (std::size_t index = 0; index < graphs.size(); ++index) {
    legend.AddEntry(graphs[index], entries[index].label.c_str(), "l");
  }
  legend.Draw();

  canvas.SaveAs(output_pdf);
  std::cout << "Saved " << output_pdf << std::endl;
}

