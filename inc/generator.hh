/*In this header file we define the required functions for the generator file*/

/*First we include all the required header files like G4ParticleGun and
 * G4SystemOfUnits*/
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
/*We define the PrimaryGenerator class which will be used to construct our
 * ParticleGun*/

class MyPrimaryGenerator : public G4VUserPrimaryGeneratorAction {
public:
  MyPrimaryGenerator();
  MyPrimaryGenerator(MyDetectorConstruction *det);
  ~MyPrimaryGenerator();

  /*GeneratePrimaries function to generate the particle we desire*/
  virtual void GeneratePrimaries(G4Event *);
  void BoxSource(G4double halfLength);
  void BoxSource(const G4ThreeVector &halfSize);
  void CylinderVolumeSource(G4ThreeVector loc, G4double halfHt, G4double radius,
                            G4ThreeVector axis = G4ThreeVector(0., 0., 1.));
  G4String GetParticleName();
  static G4String GetSelectedGeneratorName();

private:
  void SetGeneratorType(G4String type);
  void SetDecaySource(G4String source);
  void SetPuckPosition(G4ThreeVector position);
  void SetPuckZ(G4int atomicNumber);
  void SetPuckA(G4int massNumber);
  void SetPuckRadius(G4double radius);
  void SetPuckHalfHeight(G4double halfHeight);
  void SetSpectrumFile(G4String fileName);
  void SetCryInputFile(G4String fileName);
  void GenerateDecaySource(G4Event *event);
  void GenerateExternalGamma(G4Event *event);
  void LoadSpectrum();
  G4ThreeVector SampleLeadPosition() const;
  G4ParticleDefinition *GetIon(G4int atomicNumber, G4int massNumber) const;

  MyDetectorConstruction *fDetector;
  G4ParticleGun *fParticleGun;
  G4ThreeVector position, direction;
  G4GenericMessenger *fMessenger;
  G4String fGeneratorType = "gun";
  G4String fDecaySource = "lead";
  G4String fSpectrumFile;
  G4ThreeVector fPuckPosition = G4ThreeVector(0., 0., 0.);
  G4double fPuckRadius = 1. * cm;
  G4double fPuckHalfHeight = 0.5 * cm;
  G4int fPuckZ = 27;
  G4int fPuckA = 60;
  std::vector<std::pair<G4double, G4double>> fSpectrum;
  G4String fLoadedSpectrumFile;
#ifdef USE_CRY
  void LoadCRY();
  G4String cryInputFile;
  G4String fLoadedCryInputFile;
  CRYGenerator *cryGen = nullptr;
  std::vector<CRYParticle *> cryParticles;
#endif
};

#endif
