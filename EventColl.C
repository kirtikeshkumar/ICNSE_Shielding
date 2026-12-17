// EventColl.C
//
// ROOT macro (post-processing), run after BranchColl.C. Reads the EventColl
// tree of EventCollectedEdep_InternalKDecay.root, smears each energy with
// an empirical NaI resolution, and fills:
//   hE1   - smeared spectrum of crystal 120
//   hEO   - smeared spectrum of the other crystals (121-123)
//   hE1EO - coincidences: E(120) vs E(others) in events where both fired
//           (if several other crystals fire, the last one is used)
// Writes them to EventColl_Smeared_K.root. File names are hard-coded.
//
// Usage: root -l -b -q EventColl.C
{
   gROOT->Reset();

   // Open input file
   std::string fname = "EventCollectedEdep_InternalKDecay.root";
   TFile *f = TFile::Open(fname.c_str(), "READ");

   if (!f || f->IsZombie())
   {
      std::cerr << "Error: Unable to open file "
                << fname << std::endl;
      return;
   }

   // Retrieve tree
   TTree *BranchColl = nullptr;
   f->GetObject("EventColl", BranchColl);

   if (!BranchColl)
   {
      std::cerr << "Error: EventColl tree not found" << std::endl;
      f->Close();
      return;
   }

   // Branch variables
   Int_t Event;
   Int_t Copy;
   Double_t Energy;

   BranchColl->SetBranchAddress("Event", &Event);
   BranchColl->SetBranchAddress("Copy", &Copy);
   BranchColl->SetBranchAddress("Energy", &Energy);

   Long64_t nentries = BranchColl->GetEntries();

   // Histograms
   TH2F *hE1EO = new TH2F(
       "hE1EO", "hE1EO;E_{1} (keV);E_{O} (keV)",
       10000, 0, 100,
       500, 0, 2000);

   TH1F *hE1 = new TH1F(
       "hE1", "hE1;Energy (keV);Counts",
       50000, 0, 5000);

   TH1F *hEO = new TH1F(
       "hEO", "hEO;Energy (keV);Counts",
       50000, 0, 5000);

   // Random number generator
   TRandom3 randGen(0);

   Double_t res = 0;
   Double_t EMes = 0;

   Double_t E1 = 0;
   Double_t EO = 0;

   Long64_t currEvt = -1;
   bool firstEvent = true;

   Long64_t nbytes = 0;

   // Event loop
   for (Long64_t i = 0; i < nentries; ++i)
   {

      if (i % 10000 == 0)
         std::cout << "Entry: " << i
                   << " / " << nentries << std::endl;

      nbytes += BranchColl->GetEntry(i);

      // Energy resolution model: sigma (keV) as a quadratic in E (keV),
      // with separate coefficients below and above 100 keV.
      if (Energy > 100)
         res = -1.252E-5 * Energy * Energy + 0.03684 * Energy + 0.96333;
      else
         res = -0.00019155 * Energy * Energy + 0.017077 * Energy + 1.2218;
      if (res < 0)
      {
         std::cerr << "Warning: Negative resolution at Energy = "
                   << Energy << ", res = " << res
                   << ". Skipping entry." << std::endl;
         continue;
      }

      // Simulate measured energy
      EMes = randGen.Gaus(Energy, res);

      // Fill individual detector spectra
      if (Copy == 120)
         hE1->Fill(EMes);
      else
         hEO->Fill(EMes);

      // Initialize the first event
      if (firstEvent)
      {
         currEvt = Event;
         firstEvent = false;
      }

      // Detect transition to the next event
      if (Event != currEvt)
      {

         // Save the previous event if both detectors registered energy
         if (E1 > 1E-6 && EO > 1E-6)
            hE1EO->Fill(E1, EO);

         // Reset event energies
         E1 = 0;
         EO = 0;

         currEvt = Event;
      }

      // Accumulate the measured energies for the current event
      if (Copy == 120)
         E1 = EMes;
      else
         EO = EMes;
   }

   // Save the final event
   if (!firstEvent && E1 > 1E-6 && EO > 1E-6)
      hE1EO->Fill(E1, EO);

   // Save histograms
   std::string outfname = "EventColl_Smeared_K.root";
   TFile *fout = TFile::Open(outfname.c_str(), "RECREATE");

   if (!fout || fout->IsZombie())
   {
      std::cerr << "Error: Unable to create output file "
                << outfname << std::endl;

      if (fout)
         delete fout;

      f->Close();
      return;
   }

   fout->cd();

   hE1->Write();
   hEO->Write();
   hE1EO->Write();

   fout->Close();
   f->Close();

   delete fout;
   delete f;

   std::cout << "Processing complete." << std::endl;
   std::cout << "Entries processed: " << nentries << std::endl;
   std::cout << "Output saved to: " << outfname << std::endl;
}