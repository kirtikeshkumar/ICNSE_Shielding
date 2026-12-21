// sim.cc
//
// Entry point of the NaI(Tl) low-threshold background simulation.
//
// Builds the Geant4 run manager (sequential, or multithreaded when compiled
// with -DUSE_MT=ON), registers the detector construction, the physics list
// and the user actions, then either opens an interactive session (no
// arguments) or executes a macro in batch mode.
//
// Usage:
//   ./sim            interactive session, executes vis.mac
//   ./sim run.mac    batch mode, executes run.mac

#include "G4ios.hh"
#include <fstream>
#include <iostream>
#include <math.h>

#include "G4MTRunManager.hh"
#include "G4RunManager.hh"
#include "G4UIExecutive.hh"
#include "G4UImanager.hh"
#include "G4VisExecutive.hh"
#include "G4VisManager.hh"

// #include "MyShielding.hh"
#include "Shielding.hh"
#include "action.hh"
#include "construction.hh"
#include "physics.hh"
// #include <G4OpticalPhysics.hh>
#include "G4RadioactiveDecayPhysics.hh"

// main
//
// argv[1] : macro to execute in batch mode (optional).
// argv[2], argv[3] : passed to MyDetectorConstruction(mat, th); left over
//                    from the shielding-scan version and ignored by the
//                    current geometry. Note that argc > 2 reads argv[3], so
//                    exactly two arguments must not be given.
int main(int argc, char **argv) {
  // Run manager: G4MTRunManager when built with USE_MT, otherwise the
  // sequential G4RunManager (/run/numberOfThreads is then ignored).
  /*
  #ifdef G4MULTITHREADED
    G4MTRunManager *runManager = new G4MTRunManager();
  #else
    G4RunManager *runManager = new G4RunManager();
  #endif
   */
#ifdef USE_MT
  G4MTRunManager *runManager = new G4MTRunManager();
#else
  G4RunManager *runManager = new G4RunManager();
#endif

  // G4RunManager *runManager = new G4RunManager();
  // runManager->SetVerboseLevel(0);

  // Detector construction (geometry, materials, sensitive detector).
  MyDetectorConstruction *detector = nullptr;
  if (argc > 2) {
    detector = new MyDetectorConstruction(argv[2], argv[3]);
    runManager->SetUserInitialization(detector);
  } else {
    std::cout << "NUMBEROFARG" << argc << std::endl;
    detector = new MyDetectorConstruction();
    runManager->SetUserInitialization(detector);
  }

  // Physics: Geant4 reference list "Shielding" plus radioactive decay, so
  // that ions created by the decay generators (Pb-210, K-40, pucks) decay.
  G4VModularPhysicsList *physicsList = new Shielding;
  physicsList->RegisterPhysics(new G4RadioactiveDecayPhysics);
  runManager->SetUserInitialization(physicsList);
// runManager->SetUserInitialization(new MyPhysicsList());

  // User actions (generator, run, event, tracking). The detector is passed
  // on so that the generator can sample positions inside the NaI crystals.
  runManager->SetUserInitialization(new MyActionInitialization(detector));

  // Interactive UI only when no macro is given.
  G4UIExecutive *ui = 0;

  if (argc == 1) {
    ui = new G4UIExecutive(argc, argv, "tcsh");
    // ui = new G4UIExecutive(argc, argv);
  }

  // Visualisation manager (used by vis.mac in interactive mode).
  G4VisManager *visManager = new G4VisExecutive();
  visManager->Initialize();

  G4UImanager *UImanager = G4UImanager::GetUIpointer();
  // runManager->Initialize();
  if (ui) {
    // Interactive: draw the geometry, then hand control to the user.
    UImanager->ApplyCommand("/control/execute vis.mac");
    ui->SessionStart();
  } else {
    // Batch: execute the macro given on the command line.
    G4String command = "/control/execute ";
    G4String fileName = argv[1];
    UImanager->ApplyCommand(command + fileName);
  }

  return 0;
}
