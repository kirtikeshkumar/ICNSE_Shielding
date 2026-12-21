// physics.cc
//
// Custom physics list. Not used at present (see physics.hh).
#include "physics.hh"

// Registers Livermore low-energy EM, decay, radioactive decay and ion physics.
MyPhysicsList::MyPhysicsList() {
  RegisterPhysics(new G4EmLivermorePhysics());
  // RegisterPhysics (new G4OpticalPhysics());
  RegisterPhysics(new G4DecayPhysics());
  RegisterPhysics(new G4RadioactiveDecayPhysics());
  RegisterPhysics(new G4IonPhysics());
  //   RegisterPhysics(new Shielding());
  //   G4VModularPhysicsList *physicsList = new MyShielding;
}

MyPhysicsList::~MyPhysicsList() {}
