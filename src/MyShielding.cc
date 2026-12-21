// MyShielding.cc
//
// Shielding physics list with custom production cuts. Not used at present.
#include "MyShielding.hh"

// Sets 0.1 mm production cuts for gamma, e- and e+ (default is 0.7 mm), then
// lets the base class apply its own settings.
void MyShielding::SetCuts() {
  G4double cutForGamma = 0.1 * mm;
  G4double cutForElectron = 0.1 * mm;
  G4double cutForPositron = 0.1 * mm;

  SetCutValue(cutForGamma, "gamma");
  SetCutValue(cutForElectron, "e-");
  SetCutValue(cutForPositron, "e+");

  Shielding::SetCuts();
}
