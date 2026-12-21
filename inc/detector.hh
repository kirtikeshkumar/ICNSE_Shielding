// detector.hh
//
// Sensitive detector attached to the NaI(Tl) crystals. It turns every step
// that deposits energy into a shielding_Hit, stores the hits in
// "naiHitCollection", and at the end of each event writes the per-branch
// (BranchColl) and per-crystal (EventColl) ntuples.

#ifndef DETECTOR_HH
#define DETECTOR_HH

#include "G4PhysicsOrderedFreeVector.hh"
#include "G4RunManager.hh"
#include "G4SDManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4VSensitiveDetector.hh"
#include "HitCollections.hh"
#include "shielding_Hit.hh"
// #include "construction.hh"

#include "G4AnalysisManager.hh"
#include "G4VProcess.hh"
// #include "g4root.hh"
#include "HitCollections.hh"
#include "trackInfo.hh"
#include "vector"
#include <map>

class MySensitiveDetector : public G4VSensitiveDetector {
public:
  // name : SD name registered with G4SDManager ("SensitiveDetector").
  //        The hits collection is reachable as "<name>/naiHitCollection".
  MySensitiveDetector(G4String);
  ~MySensitiveDetector();
  // Start of event: creates an empty NaI hits collection and adds it to
  // the event's collection of hits collections.
  virtual void Initialize(G4HCofThisEvent *);
  // Called for every step in a sensitive volume. Creates a hit from the
  // deposited energy, copy number, time and the track's decay-chain
  // information (trackInformation). Always returns true.
  virtual G4bool ProcessHits(G4Step *, G4TouchableHistory *);
  // End of event: sums the hits per crystal and per decay branch and fills
  // the BranchColl (ntuple 0) and EventColl (ntuple 1) ntuples.
  virtual void EndOfEvent(G4HCofThisEvent *);

private:
  G4int evID;
  // G4PhysicsOrderedFreeVector *quEff;
  int fGeHitCollectionId;
  // ID of naiHitCollection in the event's hits collections.
  int fNaIHitCollectionId;
  // Hits of the current event. Owned by the event once added in Initialize.
  NaIHitCollection *fNaiHitCollection = nullptr;
  // Never created in this geometry (no Ge volume); always nullptr.
  GeHitCollection *fGeHitCollection = nullptr;
};

#endif
