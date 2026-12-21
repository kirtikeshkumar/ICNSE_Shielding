// stepping.hh
//
// Stepping action. Not registered in MyActionInitialization::Build() and
// its body is commented out; kept for debugging and earlier studies.

#ifndef STEPPING_HH
#define STEPPING_HH

#include "G4UserSteppingAction.hh"
#include "G4Step.hh"
#include "G4RunManager.hh"
#include "G4SystemOfUnits.hh"
#include "construction.hh"
#include "event.hh"
#include "G4VProcess.hh"

class MySteppingAction : public G4UserSteppingAction
{
public:
	// eventAction : used to read the current event ID.
	MySteppingAction(MyEventAction* eventAction);
	~MySteppingAction();

	// Called for every step; currently only reads step information.
	virtual void UserSteppingAction(const G4Step*);

private:
	MyEventAction *fEventAction;
};

#endif
