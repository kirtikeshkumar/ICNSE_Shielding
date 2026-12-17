// action.hh
//
// Action initialization: creates the user actions for each thread.

#ifndef ACTION_HH
#define ACTION_HH

#include "G4VUserActionInitialization.hh"

#include "construction.hh"
#include "event.hh"
#include "generator.hh"
#include "run.hh"
#include "stepping.hh"
#include "trackingAction.hh"

// Registers the primary generator, run, event and tracking actions.
// In multithreaded mode Build() runs once per worker thread and
// BuildForMaster() once on the master thread.
class MyActionInitialization : public G4VUserActionInitialization
{
public:
  MyActionInitialization();
  // det : detector construction, passed to the generator so it can sample
  //       decay positions inside the NaI crystals.
  MyActionInitialization(MyDetectorConstruction *det);
  ~MyActionInitialization();

  // Worker (or sequential) thread: generator, run, event, tracking actions.
  virtual void Build() const;
  // Master thread (MT only): run action, which owns the merged output file.
  virtual void BuildForMaster() const;

private:
  MyDetectorConstruction *fDetector = nullptr;
};

#endif
