// shielding_Hit.cc
//
// Setters and getters of a single energy deposit (see shielding_Hit.hh).
#include "shielding_Hit.hh"
#include <G4String.hh>
#include <iostream>

// Zero energy, origin, copy 0, zero times.
shielding_Hit::shielding_Hit()
    : fEdep(0.), fLocation(G4ThreeVector(0., 0., 0.)), fCopyNum(0), fTime(0),
      fGlobalTime(0) {}

shielding_Hit::~shielding_Hit() {}

// Older setter: location, parent track ID, particle and process names.
void shielding_Hit::Set(double edep, G4ThreeVector location, int copynum,
                        double tme, G4int parent, G4String part,
                        G4String proc) {
  // std::cout <<"@@@@@@@@@@@@@ INSIDE SET @@@@@@@@@@@@@@" << std::endl;
  fEdep = edep;
  fLocation = location;
  fCopyNum = copynum;
  fTime = tme;
  fparent = parent;
  fparticle = part;
  fprocess = proc;
}

// Prints energy, location, copy number and time on one line.
void shielding_Hit::Print() {
  std::cout << fEdep << " : " << fLocation << " : " << fCopyNum << " : "
            << fTime << std::endl;
}

// Simple accessors.
int shielding_Hit::GetHitCopyNum() const { return fCopyNum; }
bool shielding_Hit::isHitPrimary() const { return (fparent == 0); }
double shielding_Hit::GetHitTime() const { return fTime; }
double shielding_Hit::GetGlobalTime() const { return fGlobalTime; }
void shielding_Hit::SetGlobalTime(double time) { fGlobalTime = time; }
double shielding_Hit::GetHitEDep() const { return fEdep; }
G4ThreeVector shielding_Hit::GetHitLocation() const { return fLocation; }
double shielding_Hit::GetHitLocationX() const { return fLocation.x(); }
double shielding_Hit::GetHitLocationY() const { return fLocation.y(); }
double shielding_Hit::GetHitLocationZ() const { return fLocation.z(); }
G4String shielding_Hit::GetParticleName() const { return fparticle; }
G4String shielding_Hit::GetDepositionProcess() const { return fprocess; }

// #ifdef SETUP_DECAY
// Decay-chain setter used by MySensitiveDetector::ProcessHits.
// The time argument (depTime) is stored in fTime.
void shielding_Hit::Set(double edep, int copynum, int branchID,
                        int parentBranch, double depTime, double decayTime,
                        double origDecayTime, G4String parent,
                        G4String branch) {
  fEdep = edep;
  fCopyNum = copynum;
  fBranchID = branchID;
  fParentBranchID = parentBranch;
  fTime = depTime;
  fDecayTime = decayTime;
  forigDecayTime = origDecayTime;
  fDecayParent = parent;
  fBranch = branch;
}

// Decay-chain accessors.
int shielding_Hit::GetHitBranchID() const { return fBranchID; }
G4String shielding_Hit::GetHitBranchName() const { return fBranch; }
int shielding_Hit::GetHitParentBranchID() const { return fParentBranchID; }
double shielding_Hit::GetDecayTime() const { return fDecayTime; }
double shielding_Hit::GetOrigDecayTime() const { return forigDecayTime; }
G4String shielding_Hit::GetDecayParticle() const { return fDecayParent; }
// #endif
