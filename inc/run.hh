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
  MyRunAction();
  ~MyRunAction();

  virtual void BeginOfRunAction(const G4Run *);
  virtual void EndOfRunAction(const G4Run *);
  MySensitiveDetector *GetNaISD() { return naiSD; }
  MySensitiveDetector *GetGeSD() { return geSD; }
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
  G4String fResolutionFile;
  G4bool fUseResolution = true;
  G4double fResolutionA = 0.5;
  G4double fResolutionB = 100.0;
  G4double fResolutionC = 700.0;
  G4int fEventNtupleId = -1;
  void SetResolutionFile(G4String fileName);
  void SetUseResolution(G4bool useResolution);
  void LoadResolution();
  G4double ResolutionSigma(G4double energyKeV) const;
};

#endif
