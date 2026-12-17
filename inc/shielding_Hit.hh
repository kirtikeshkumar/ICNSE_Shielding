// shielding_Hit.hh
//
// One energy deposit (one step) in a sensitive volume. Holds the energy,
// crystal copy number, times and the decay-chain information copied from
// the track's trackInformation.

#ifndef SHIELDING_HIT_HH
#define SHIELDING_HIT_HH

#include "G4ThreeVector.hh"
#include "G4VHit.hh"
#include <G4String.hh>
class shielding_Hit : public G4VHit {
public:
  shielding_Hit();
  // Older setter: energy, position, copy number, time, parent track ID,
  // particle name and process name. Not used by MySensitiveDetector.
  void Set(double edep, G4ThreeVector location, int copynum, double tme,
           G4int parent, G4String part, G4String proc);
  // #ifdef SETUP_DECAY
  // Setter used by MySensitiveDetector::ProcessHits:
  //   edep         energy deposit (keV)
  //   copynum      crystal copy number (120-123)
  //   branchID     decay branch of the depositing track
  //   parentBranch branch of the parent decay
  //   depTime      time since the latest decay (ns)
  //   decayTime    accumulated decay time along the chain (ms)
  //   origDecayTime time of the first decay in the chain (s)
  //   parent       name of the decaying nucleus ("Primary" if none)
  //   branch       name of the particle that started the branch
  // Note: it does not set fparent, which isHitPrimary() reads.
  void Set(double edep, int copynum, int branchID, int parentBranch,
           double depTime, double decayTime, double origDecayTime,
           G4String parent, G4String branch);
  int GetHitBranchID() const;
  G4String GetHitBranchName() const;
  int GetHitParentBranchID() const;
  double GetDecayTime() const;      // ms
  double GetOrigDecayTime() const;  // s
  G4String GetDecayParticle() const;
  // #endif
  virtual ~shielding_Hit();
  // Prints energy, location, copy number and time.
  void Print();
  int GetHitCopyNum() const;
  // True if the parent track ID is 0. Only meaningful after the older Set().
  bool isHitPrimary() const;
  // Time stored by Set(): time since the latest decay (ns).
  double GetHitTime() const;
  // Global time of the step's post-step point (ns).
  double GetGlobalTime() const;
  void SetGlobalTime(double time);
  // Energy deposit (keV).
  double GetHitEDep() const;
  // Location, particle and process are only set by the older Set().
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
