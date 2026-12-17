// generator.hh
//
// Primary generator with five modes, selected with /generator/type:
//   gun           - G4ParticleGun, configured with the /gun/ commands
//   cry           - cosmic-ray showers from CRY (needs USE_CRY)
//   decay         - a radioactive ion at rest; /generator/decaySource picks
//                   lead (Pb-210 in the lead), naiK40 (K-40 in the NaI) or
//                   puck (any Z, A in a cylindrical puck)
//   externalGamma - gammas from a spectrum file, entering from a box surface
//
// Settings made through the messenger are copied to a shared, mutex-guarded
// structure (see generator.cc) so that all worker threads use the same
// configuration.

#ifndef GENERATOR_HH
#define GENERATOR_HH

#include "G4VUserPrimaryGeneratorAction.hh"

#include "G4GenericMessenger.hh"
#include "G4IonTable.hh"
#include "G4ParticleGun.hh"
#include "G4SystemOfUnits.hh"
#include "G4ThreeVector.hh"
#include "construction.hh"
#include <utility>
#include <vector>

#ifdef USE_CRY
#include "CRYGenerator.h"
#include "CRYParticle.h"
#include "CRYSetup.h"
#endif

class MyPrimaryGenerator : public G4VUserPrimaryGeneratorAction {
public:
  // Without a detector the decay modes cannot be used.
  MyPrimaryGenerator();
  // Creates the particle gun (1 MeV gamma) and the /generator/ messenger.
  MyPrimaryGenerator(MyDetectorConstruction *det);
  ~MyPrimaryGenerator();

  // Called once per event: reads the shared settings and generates the
  // primary vertex (or vertices, for CRY) of the selected mode.
  virtual void GeneratePrimaries(G4Event *);
  // Sets position/direction for a particle entering a cube of half-length
  // halfLength through its surface (see the G4ThreeVector overload).
  void BoxSource(G4double halfLength);
  // Picks a point on the surface of a box of half-sizes halfSize (face
  // chosen in proportion to its area) and an inward direction, isotropic
  // over the inward hemisphere. Results go to position and direction.
  void BoxSource(const G4ThreeVector &halfSize);
  // Picks a point uniformly inside a cylinder centred at loc, with the given
  // half-height and radius, whose axis is x, y or z. Result in position.
  void CylinderVolumeSource(G4ThreeVector loc, G4double halfHt, G4double radius,
                            G4ThreeVector axis = G4ThreeVector(0., 0., 1.));
  // Name of the particle currently set on the gun.
  G4String GetParticleName();
  // Generator name used in the output file name: ParticleGun, CRY,
  // LeadDecay, NaIK40, PuckDecay or ExternalGamma.
  static G4String GetSelectedGeneratorName();

private:
  // Messenger callbacks. Each validates its argument, stores it in this
  // object and in the shared settings.
  void SetGeneratorType(G4String type);         // /generator/type
  void SetDecaySource(G4String source);         // /generator/decaySource
  void SetPuckPosition(G4ThreeVector position); // /generator/puckPosition
  void SetPuckZ(G4int atomicNumber);            // /generator/puckZ
  void SetPuckA(G4int massNumber);              // /generator/puckA
  void SetPuckRadius(G4double radius);          // /generator/puckRadius
  void SetPuckHalfHeight(G4double halfHeight);  // /generator/puckHalfHeight
  void SetSpectrumFile(G4String fileName);      // /generator/spectrumFile
  void SetCryInputFile(G4String fileName);      // /generator/cryInputFile

  // Places one ion of the selected decay source at rest.
  void GenerateDecaySource(G4Event *event);
  // Samples one gamma from the spectrum and fires it from the box surface.
  void GenerateExternalGamma(G4Event *event);
  // Reads the spectrum file into the cumulative table fSpectrum.
  void LoadSpectrum();
  // Uniform random point inside material "Pb" (rejection sampling).
  G4ThreeVector SampleLeadPosition() const;
  // Ground-state ion of the given Z and A from the ion table.
  G4ParticleDefinition *GetIon(G4int atomicNumber, G4int massNumber) const;

  MyDetectorConstruction *fDetector;
  G4ParticleGun *fParticleGun;
  // Position and direction filled by BoxSource / CylinderVolumeSource.
  G4ThreeVector position, direction;
  G4GenericMessenger *fMessenger;

  // Per-thread copy of the settings, refreshed in GeneratePrimaries.
  G4String fGeneratorType = "gun";
  G4String fDecaySource = "lead";
  G4String fSpectrumFile;
  G4ThreeVector fPuckPosition = G4ThreeVector(0., 0., 0.);
  G4double fPuckRadius = 1. * cm;
  G4double fPuckHalfHeight = 0.5 * cm;
  G4int fPuckZ = 27;  // Co-60 by default
  G4int fPuckA = 60;

  // Spectrum as (energy, cumulative weight) pairs, and the file it came from.
  std::vector<std::pair<G4double, G4double>> fSpectrum;
  G4String fLoadedSpectrumFile;
#ifdef USE_CRY
  // Reads cryInputFile and creates the CRY generator.
  void LoadCRY();
  G4String cryInputFile;
  G4String fLoadedCryInputFile;
  CRYGenerator *cryGen = nullptr;
  std::vector<CRYParticle *> cryParticles;
#endif
};

#endif
