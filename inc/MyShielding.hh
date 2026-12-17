// MyShielding.hh
//
// Variant of the Geant4 "Shielding" reference physics list with custom
// production cuts. Not used at present: sim.cc instantiates Shielding
// directly.
#include "G4SystemOfUnits.hh"
#include "Shielding.hh"

class MyShielding : public Shielding {
public:
  MyShielding() : Shielding() {}

  // Sets 0.1 mm production cuts for gamma, e- and e+.
  void SetCuts() override;
};
