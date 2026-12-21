#ifndef SHIELDING_HIT_HH
#define SHIELDING_HIT_HH

#include "G4ThreeVector.hh"
#include "G4VHit.hh"
#include <G4String.hh>
class shielding_Hit : public G4VHit {
public:
  shielding_Hit();
  void Set(double edep, G4ThreeVector location, int copynum, double tme,
           G4int parent, G4String part, G4String proc);
  // #ifdef SETUP_DECAY
  void Set(double edep, int copynum, int branchID, int parentBranch,
           double depTime, double decayTime, double origDecayTime,
           G4String parent, G4String branch);
  int GetHitBranchID() const;
  G4String GetHitBranchName() const;
  int GetHitParentBranchID() const;
  double GetDecayTime() const;
  double GetOrigDecayTime() const;
  G4String GetDecayParticle() const;
  // #endif
  virtual ~shielding_Hit();
  void Print();
  int GetHitCopyNum() const;
  bool isHitPrimary() const;
  double GetHitTime() const;
  double GetGlobalTime() const;
  void SetGlobalTime(double time);
  double GetHitEDep() const;
  G4ThreeVector GetHitLocation() const;
  double GetHitLocationX() const;
  double GetHitLocationY() const;
  double GetHitLocationZ() const;
  G4String GetParticleName() const;
  G4String GetDepositionProcess() const;

private:
  double fEdep;
  G4ThreeVector fLocation;
  int fCopyNum;
  double fTime;
  double fGlobalTime;
  G4int fparent;
  G4String fparticle;
  G4String fprocess;
  // #ifdef SETUP_DECAY
  int fBranchID;
  int fParentBranchID;
  double fDecayTime;
  double forigDecayTime;
  G4String fDecayParent;
  G4String fBranch;
  // #endif
};

#endif
