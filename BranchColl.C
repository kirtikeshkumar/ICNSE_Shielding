// BranchColl.C
//
// ROOT macro (post-processing). Builds per-event, per-crystal energies from
// the BranchColl tree, keeping only deposits from branches whose name
// contains "e+", "e-" or "gamma" (i.e. dropping alphas, recoil nuclei,
// etc.). Writes the tree EventColl(Event, Copy, Energy) to
// EventCollectedEdep_InternalKDecay.root. File names are hard-coded.
//
// Assumes all rows of an event are consecutive and that copy numbers are
// 120-123. Rows of merged multithreaded output are not sorted by event;
// sort them first.
//
// Usage: root -l -b -q BranchColl.C
{
   //////////////////////////////////////////////////////////
   //   This file has been automatically generated
   //     (Sat Oct 17 13:20:05 2026 by ROOT version6.28/12)
   //   from TTree BranchColl/BranchColl
   //   found on file: output0.root
   //////////////////////////////////////////////////////////

   // Reset ROOT and connect tree file
   gROOT->Reset();
   std::string fname = "output_KInternalDecay.root";
   TFile *f = new TFile(fname.c_str(), "READ");

   if (!f || f->IsZombie())
   {
      std::cerr << "Error: Unable to open file " << fname << std::endl;
      return; // Exit or handle the error appropriately
   }
   TTree *BranchColl = (TTree *)f->Get("BranchColl");

   // Declaration of leaves types
   Int_t EvNo;
   Int_t Copy;
   Char_t DetectorMat[4];
   Double_t EnergyDep;
   Char_t Branch[21];
   Double_t EDepTime;
   Double_t DecayTime;
   Double_t OrigDecayTime;
   Char_t OrigDecayParticle[15];

   // Set branch addresses.
   BranchColl->SetBranchAddress("EvNo", &EvNo);
   BranchColl->SetBranchAddress("Copy", &Copy);
   BranchColl->SetBranchAddress("DetectorMat", DetectorMat);
   BranchColl->SetBranchAddress("EnergyDep", &EnergyDep);
   BranchColl->SetBranchAddress("Branch", Branch);
   BranchColl->SetBranchAddress("EDepTime", &EDepTime);
   BranchColl->SetBranchAddress("DecayTime", &DecayTime);
   BranchColl->SetBranchAddress("OrigDecayTime", &OrigDecayTime);
   BranchColl->SetBranchAddress("OrigDecayParticle", OrigDecayParticle);

   //     This is the loop skeleton
   //       To read only selected branches, Insert statements like:
   // BranchColl->SetBranchStatus("*",0);  // disable all branches
   // TTreePlayer->SetBranchStatus("branchname",1);  // activate branchname

   // Output tree: one row per event and crystal with a selected deposit.
   std::string outfname = "EventCollectedEdep_InternalKDecay.root";
   TFile *fout = TFile::Open(outfname.c_str(), "RECREATE");

   TTree *EventColl = new TTree("EventColl", "EventColl");
   Int_t Evt;
   Int_t CopyNo;
   Double_t EDep;
   EventColl->Branch("Event", &Evt, "Event/I");
   EventColl->Branch("Copy", &CopyNo, "Copy/I");
   EventColl->Branch("Energy", &EDep, "Energy/D");

   Long64_t nentries = BranchColl->GetEntries();

   // Energy summed per crystal (index = copy - 120) for the current event.
   // When EvNo changes, the previous event's non-zero sums are written.
   std::vector<Double_t> CopyEDep = {0, 0, 0, 0};
   Int_t currEv = 0;
   Long64_t nbytes = 0;
   Int_t startCopy = 120;
   for (Long64_t i = 0; i < nentries; i++)
   {
      nbytes += BranchColl->GetEntry(i);
      if (EvNo == currEv)
      {
         if (std::strstr(Branch, "e+") ||
             std::strstr(Branch, "e-") ||
             std::strstr(Branch, "gamma"))
         {
            CopyEDep[Copy - startCopy] += EnergyDep;
         }
      }
      else
      {
         ushort copy = startCopy;
         for (auto val : CopyEDep)
         {
            if (val > 0)
            {
               Evt = currEv;
               CopyNo = copy;
               EDep = val;
               EventColl->Fill();
            }
            copy++;
         }
         currEv = EvNo;
         CopyEDep = {0, 0, 0, 0};
         if (std::strstr(Branch, "e+") ||
             std::strstr(Branch, "e-") ||
             std::strstr(Branch, "gamma"))
         {
            CopyEDep[Copy - startCopy] += EnergyDep;
         }
      }
   }
   // Save the last event
   ushort copy = startCopy;
   for (auto val : CopyEDep)
   {
      if (val > 0)
      {
         Evt = currEv;
         CopyNo = copy;
         EDep = val;
         EventColl->Fill();
      }
      copy++;
   }

   fout->cd();
   EventColl->Write();
   fout->Close();
   f->Close();
}
