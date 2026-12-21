// run.hh
//
// Run action: books the ntuples, opens and closes the ROOT output file,
// owns the /analysis/ messenger, fits the energy resolution and writes the
// per-crystal NaIEvent summary with Gaussian energy smearing.

#ifndef RUN_HH
#define RUN_HH

#include "G4Run.hh"
#include "G4GenericMessenger.hh"
#include "G4SDManager.hh"
#include "G4UserRunAction.hh"
#include "detector.hh"

#include "G4AnalysisManager.hh"
// #include "g4root.hh"

class MyRunAction : public G4UserRunAction {
public:
  // Books the ntuples BranchColl (0), EventColl (1), NaIEvent (2) and, with
  // USE_CRY, DecayParticle (3); enables ntuple merging in MT builds; creates
  // the /analysis/ messenger.
  MyRunAction();
  ~MyRunAction();

  // Reads the shared /analysis/ settings, fits the resolution file (if set)
  // and opens output_<events>_<generator>_<YYYYMMDD>.root.
  virtual void BeginOfRunAction(const G4Run *);
  // Writes the ntuples and closes the file.
  virtual void EndOfRunAction(const G4Run *);
  // Not set by the current code; always nullptr.
  MySensitiveDetector *GetNaISD() { return naiSD; }
  MySensitiveDetector *GetGeSD() { return geSD; }
  // Fills four NaIEvent rows (crystals 120-123) for one event: summed
  // energy, first/last deposit time, duration, smeared energy, sigma and
  // number of hits. Called from MyEventAction::EndOfEventAction.
  void RecordNaIEvent(G4int eventId, const NaIHitCollection *hits);

  /*void AddNumNeutron(G4int a){numneutron += a;}
  void AddNumGamma(G4int a){numgamma += a;}
  void AddNumElectron(G4int a){numelectron += a;}
  void AddNumPositron(G4int a){numpositron += a;}
  void AddNumNu_e(G4int a){numnu_e += a;}
  void AddNumaNu_e(G4int a){numanu_e += a;}
  void AddNumOther(G4int a){numother += a;}
  void PrintStatus();*/
private:
  //   G4int numneutron, numgamma, numelectron, numpositron, numnu_e, numanu_e,
  //   numother;

  G4SDManager *sdManager = nullptr;
  MySensitiveDetector *naiSD = nullptr;
  MySensitiveDetector *geSD = nullptr;
  G4GenericMessenger *fMessenger = nullptr;

  // Resolution settings. sigma^2 = A^2 + B*E + C*E^2, sigma in keV and E in
  // MeV. The defaults are replaced by the fit when a file is given.
  G4String fResolutionFile;
  G4bool fUseResolution = true;
  G4double fResolutionA = 0.5;   // keV
  G4double fResolutionB = 100.0; // keV^2/MeV
  G4double fResolutionC = 700.0; // keV^2/MeV^2
  // ID of the NaIEvent ntuple.
  G4int fEventNtupleId = -1;

  // /analysis/resolutionFile : file of "energy_keV sigma_keV" rows.
  void SetResolutionFile(G4String fileName);
  // /analysis/useResolution : turn smearing on or off.
  void SetUseResolution(G4bool useResolution);
  // Fits fResolutionA/B/C to the resolution file (no-op if none is set).
  void LoadResolution();
  // Resolution sigma (keV) at the given energy (keV).
  G4double ResolutionSigma(G4double energyKeV) const;
};

#endif
