// action.cc
//
// Creates the user actions for each thread (see action.hh).

#include "action.hh"

MyActionInitialization::MyActionInitialization() {}

MyActionInitialization::MyActionInitialization(MyDetectorConstruction *det)
    : fDetector(det) {}

MyActionInitialization::~MyActionInitialization() {}

// Worker thread (or the only thread in sequential mode). The order matters:
// the event action needs the run action it reports to.
void MyActionInitialization::Build() const
{
  // Primary generator; gets the detector to sample positions in the NaI.
  MyPrimaryGenerator *generator = new MyPrimaryGenerator(fDetector);
  SetUserAction(generator);
  // Run action: books ntuples and owns the output file.
  MyRunAction *runAction = new MyRunAction();
  SetUserAction(runAction);

  // Event action: forwards the NaI hits to the run action.
  MyEventAction *eventAction = new MyEventAction(runAction);
  SetUserAction(eventAction);

  // Tracking action: decay-chain bookkeeping (trackInformation).
  SetUserAction(new trackingAction);

  // MySteppingAction *steppingAction = new MySteppingAction(eventAction);
  // SetUserAction(steppingAction);
}

// Master thread in MT mode: only a run action, which books the same
// ntuples and writes the merged output file.
void MyActionInitialization::BuildForMaster() const
{
  MyRunAction *runAction = new MyRunAction();
  SetUserAction(runAction);
}
