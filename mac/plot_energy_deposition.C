// plot_energy_deposition.C
//
// ROOT macro: raw and resolution-smeared energy spectra of the four NaI
// crystals, read from the NaIEvent tree of a simulation output file.
//
// Usage:
//   root -l -b -q 'plot_energy_deposition.C("output_....root", "prefix")'
//
// Writes <prefix>.root (histograms and canvases), <prefix>_full.png and
// <prefix>_low_energy.png.
#include <algorithm>
#include <cmath>
#include <iostream>
#include <memory>
#include <tuple>

#include "TCanvas.h"
#include "TFile.h"
#include "TH1D.h"
#include "TLatex.h"
#include "TLegend.h"
#include "TPad.h"
#include "TString.h"
#include "TTree.h"

// inputPath    : simulation output file containing the NaIEvent tree.
// outputPrefix : prefix of the output ROOT and PNG files.
void plot_energy_deposition(
    const char *inputPath = "output_500000_CRY_20261217.root",
    const char *outputPrefix = "energy_deposition")
{
  std::unique_ptr<TFile> input(TFile::Open(inputPath, "READ"));
  if (!input || input->IsZombie())
  {
    std::cerr << "Cannot open input ROOT file: " << inputPath << std::endl;
    return;
  }

  auto *tree = dynamic_cast<TTree *>(input->Get("NaIEvent"));
  if (!tree)
  {
    std::cerr << "Input file has no NaIEvent tree: " << inputPath << std::endl;
    return;
  }

  // Full-range upper edge: the largest energy rounded up to 10 MeV, plus 5%
  // (at least 1 MeV). Event count = largest EventID + 1.
  const double maxEnergy =
      std::max(tree->GetMaximum("EnergyDeposit_keV"),
               tree->GetMaximum("SmearedEnergy_keV"));
  const double fullRangeKeV =
      std::max(1000., std::ceil(maxEnergy / 10000.) * 10000. * 1.05);
  const Long64_t eventCount =
      static_cast<Long64_t>(tree->GetMaximum("EventID")) + 1;
  const TString rootPath = TString(outputPrefix) + ".root";
  TFile output(rootPath, "RECREATE");
  if (output.IsZombie())
  {
    std::cerr << "Cannot create output ROOT file: " << rootPath << std::endl;
    return;
  }
  output.cd();

  // For each crystal: four histograms (raw/smeared x full/low range) filled
  // from the rows of that crystal with a non-zero deposit.
  constexpr int crystalCopies[] = {120, 121, 122, 123};
  TH1D *rawFull[4];
  TH1D *smearedFull[4];
  TH1D *rawLow[4];
  TH1D *smearedLow[4];
  for (int i = 0; i < 4; ++i)
  {
    const int copy = crystalCopies[i];
    const TString selection =
        Form("CrystalCopyNumber==%d && EnergyDeposit_keV>0", copy);
    rawFull[i] = new TH1D(Form("RawEnergy_Copy%d", copy),
                          Form("Crystal %d;Energy deposit (keV);Events", copy),
                          300, 0., fullRangeKeV);
    smearedFull[i] =
        new TH1D(Form("SmearedEnergy_Copy%d", copy),
                 Form("Crystal %d;Energy deposit (keV);Events", copy), 300,
                 0., fullRangeKeV);
    rawLow[i] =
        new TH1D(Form("RawEnergyLow_Copy%d", copy),
                 Form("Crystal %d;Energy deposit (keV);Events", copy), 200,
                 0., 10000.);
    smearedLow[i] =
        new TH1D(Form("SmearedEnergyLow_Copy%d", copy),
                 Form("Crystal %d;Energy deposit (keV);Events", copy), 200,
                 0., 10000.);

    const Long64_t rawRows = tree->Draw(
        Form("EnergyDeposit_keV>>%s", rawFull[i]->GetName()), selection, "goff");
    const Long64_t smearedRows = tree->Draw(
        Form("SmearedEnergy_keV>>%s", smearedFull[i]->GetName()), selection,
        "goff");
    tree->Draw(Form("EnergyDeposit_keV>>%s", rawLow[i]->GetName()), selection,
               "goff");
    tree->Draw(Form("SmearedEnergy_keV>>%s", smearedLow[i]->GetName()),
               selection, "goff");
    if (rawRows < 0 || smearedRows < 0)
    {
      std::cerr << "Failed to read energy columns for crystal " << copy
                << std::endl;
      return;
    }

    // Percentage of events in which this crystal saw a deposit.
    const double hitFraction =
        eventCount > 0 ? 100. * rawRows / eventCount : 0.;
    rawFull[i]->SetTitle(
        Form("Crystal %d (%.3f%% events hit);Energy deposit (keV);Events",
             copy, hitFraction));
    rawLow[i]->SetTitle(
        Form("Crystal %d (%.3f%% events hit);Energy deposit (keV);Events",
             copy, hitFraction));
    for (auto *histogram : {rawFull[i], smearedFull[i], rawLow[i],
                            smearedLow[i]})
    {
      histogram->SetStats(false);
    }
    rawFull[i]->SetLineColor(kBlue + 1);
    rawLow[i]->SetLineColor(kBlue + 1);
    smearedFull[i]->SetLineColor(kRed + 1);
    smearedLow[i]->SetLineColor(kRed + 1);
    rawFull[i]->SetLineWidth(2);
    rawLow[i]->SetLineWidth(2);
    smearedFull[i]->SetLineWidth(2);
    smearedLow[i]->SetLineWidth(2);
  }

  // Two 2x2 canvases (full range, 0-10 MeV), raw vs smeared, log y.
  TCanvas fullCanvas("EnergyDeposit_FullRange", "NaI energy deposits", 1200,
                     900);
  fullCanvas.Divide(2, 2);
  TCanvas lowCanvas("EnergyDeposit_LowEnergy", "NaI low-energy deposits",
                    1200, 900);
  lowCanvas.Divide(2, 2);
  for (int i = 0; i < 4; ++i)
  {
    for (auto [canvas, raw, smeared] :
         {std::tuple<TCanvas *, TH1D *, TH1D *>(&fullCanvas, rawFull[i],
                                                smearedFull[i]),
          std::tuple<TCanvas *, TH1D *, TH1D *>(&lowCanvas, rawLow[i],
                                                smearedLow[i])})
    {
      canvas->cd(i + 1);
      gPad->SetLogy();
      raw->Draw("hist");
      smeared->Draw("hist same");
      auto *legend = new TLegend(0.55, 0.77, 0.88, 0.89);
      legend->AddEntry(raw, "Raw", "l");
      legend->AddEntry(smeared, "Resolution smeared", "l");
      legend->Draw();
    }
  }

  fullCanvas.SaveAs(TString(outputPrefix) + "_full.png");
  lowCanvas.SaveAs(TString(outputPrefix) + "_low_energy.png");
  output.cd();
  fullCanvas.Write();
  lowCanvas.Write();
  output.Write();
  output.Close();
}
