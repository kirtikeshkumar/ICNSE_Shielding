// event.hh
//
// Event action: at the end of each event passes the NaI hits collection to
// the run action, which writes the per-crystal NaIEvent summary.

#ifndef EVENT_HH
#define EVENT_HH

#include "G4Event.hh"
#include "G4RunManager.hh"
#include "G4SDManager.hh"
#include "G4UserEventAction.hh"
#include "construction.hh"
#include "detector.hh"

#include "G4AnalysisManager.hh"
// #include "g4root.hh"
#include "run.hh"
#include <vector>

class MyEventAction : public G4UserEventAction {
public:
  // run : run action of the same thread; receives the hits at end of event.
  MyEventAction(MyRunAction *run);
  ~MyEventAction();

  // Stores the event ID and calls GetPrimaryParticle().
  virtual void BeginOfEventAction(const G4Event *);
  // Looks up "SensitiveDetector/naiHitCollection", passes it to
  // MyRunAction::RecordNaIEvent and prints progress every 10000 events.
  virtual void EndOfEventAction(const G4Event *);
  // Placeholder for recording the primary particle; its body is commented
  // out, so it currently does nothing.
  void GetPrimaryParticle(const G4Event *event);
  // ID of the event being processed.
  G4int GetEvID() { return evID; }

private:
  MyRunAction *fRun;
  G4int evID;
  // Cached collection ID; looked up on the first event.
  G4int fNaIHitCollectionId = -1;
};

#endif
