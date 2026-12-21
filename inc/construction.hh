// construction.hh
//
// Detector construction: materials, world volume, the four NaI(Tl) crystals
// with aluminium cans, the lead pit with copper lining, and the borated-PE
// and lead lids. Also attaches the sensitive detector to the NaI crystals.
//
// Several members (shield sheets, HPGe, steel, HDPE, optical surface, ...)
// belong to earlier versions of the geometry and are not used by
// ConstructDetectorSetup().

#ifndef CONSTRUCTION_HH
#define CONSTRUCTION_HH

#include "G4Box.hh"
#include "G4GenericMessenger.hh"
#include "G4LogicalSkinSurface.hh"
#include "G4LogicalVolume.hh"
#include "G4NistManager.hh"
#include "G4OpticalSurface.hh"
#include "G4PVPlacement.hh"
#include "G4SDManager.hh"
#include "G4SubtractionSolid.hh"
#include "G4SystemOfUnits.hh"
#include "G4Tubs.hh"
#include "G4UnionSolid.hh"
#include "G4VPhysicalVolume.hh"
#include "G4PhysicalVolumeStore.hh"
#include "G4VSolid.hh"
#include "G4VUserDetectorConstruction.hh"
#include "detector.hh"

#include <sstream>
#include <string>

class MyDetectorConstruction : public G4VUserDetectorConstruction
{
public:
  // Defines the materials and sets the world half-size (10 m).
  MyDetectorConstruction();
  // Same as the default constructor. mat and th (shield materials and
  // thicknesses) were used by the shielding-scan geometry and are ignored.
  MyDetectorConstruction(std::string mat, std::string th);
  ~MyDetectorConstruction();

  // Sensitive-detector accessors. Not set by the current code (the SD is
  // created locally in ConstructSDandField); do not dereference.
  MySensitiveDetector *GetGeSD() const { return sensDetGe; }
  MySensitiveDetector *GetNaISD() const { return sensDetNaI; }

  // Scoring volume of earlier versions; not set by the current code.
  G4LogicalVolume *GetScoringVolume() const { return fScoringVolume; }
  // G4LogicalVolume *GetLeadLogical() { return logicShield; }
  // const std::vector<LeadVolumeInfo> &GetLeadVolumes() const { return fLeadVolumes; }

  // Logical volume(s) of the NaI crystals.
  const std::vector<G4LogicalVolume *> GetNaIVolumes() const
  {
    return fNaIVolumes;
  }
  // Physical placements of the four NaI crystals (copy numbers 120-123).
  // Used by the K-40 generator to pick a crystal and its position.
  const std::vector<G4VPhysicalVolume *> GetNaIPhysical() const
  {
    return fNaIPhysical;
  }

  // void FindLeadVolumes();
  // Declared but not implemented.
  void FindNaIVolumes();

  // Builds the world and the detector set-up; returns the world volume.
  virtual G4VPhysicalVolume *Construct();

private:
  // Solids, logical and physical volumes. Only the NaI, NaI cladding,
  // world and shield volumes are filled by the current geometry.
  G4Box *solidWorld, *solid;
  std::vector<G4Box *> solidSheet;
  G4VSolid *detVol, *cryostat, *GeCrystal, *solidNaI, *solidNaIClad;
  G4LogicalVolume *logicWorld, *logicdetVol, *logic;
  G4LogicalVolume *logicHPGe, *logicNaI, *logicCryostat, *logicNaIClad;
  std::vector<G4LogicalVolume *> logicSheet;
  G4VPhysicalVolume *physWorld, *physdetVol, *phys;
  std::vector<G4VPhysicalVolume *> physHPGe, physNaI, physCryo, physNaIClad,
      physSheet;

  // Materials, created in DefineMaterials().
  G4Material *worldMat, *myTolueneMat, *BoratedPE, *HDPE, *Lead, *Copper;
  G4Material *Vaccum, *Steel, *Mat_Ge, *NaI, *Mat_Al;
  G4Material *sheildMat;

  // Shield logical volumes.
  G4LogicalVolume *logicPb;
  G4LogicalVolume *logicSS;
  G4LogicalVolume *logicCu;
  G4LogicalVolume *logicHDPE;
  G4LogicalVolume *logicBP;

  // Shield physical volumes (only physPb1 and physCu are placed).
  G4VPhysicalVolume *physPb1, *physPb2, *physPb3;
  G4VPhysicalVolume *physSS1, *physSS2;
  G4VPhysicalVolume *physCu;
  G4VPhysicalVolume *physHDPE1, *physHDPE2;
  G4VPhysicalVolume *physBP1, *physBP2;

  // Material lookup and layer ordering of the shielding-scan version.
  std::map<G4String, G4Material *> MatMap;
  std::vector<G4Material *> LogicArrangement;

  // Creates all materials (NIST and custom) and their optical properties.
  void DefineMaterials();

  // Creates the sensitive detector and attaches it to the NaI crystals.
  // Called per thread after Construct().
  virtual void ConstructSDandField();

  // Messenger of the shielding-scan version (currently not created).
  G4GenericMessenger *fMessenger;

  G4LogicalVolume *fScoringVolume;
  // std::vector<LeadVolumeInfo> fLeadVolumes;

  // Places the NaI crystals, their cans, the lead pit, the copper lining
  // and the two lids inside the world.
  void ConstructDetectorSetup();
  // Hollow cylinder closed at both ends (a can). Inner radius rin, wall
  // thickness and inner half-height halfHtIn, all in cm.
  G4VSolid *ClosedHollowCylinder(double rin, double thickness, double halfHtIn);
  // HPGe detector of earlier versions. Declared but not implemented.
  G4LogicalVolume *ConstructHPGe();
  // NaI crystal: cylinder of radius 3.75 cm and half-height 3.75 cm.
  G4LogicalVolume *ConstructNaI();

  // Rectangular shell (box minus a smaller box) of outer size xsz*ysz*zsz
  // and wall thickness, in cm. offset shifts the cavity along -x. Unused.
  G4VSolid *ConstructShell(double xsz, double ysz, double zsz, double thickness,
                           double offset);

  // World half-sizes and parameters of the shielding-scan version.
  G4double xWorld, yWorld, zWorld, xloc, netWidth;
  std::vector<float> width;
  std::vector<G4String> shieldMats;
  std::map<int, G4ThreeVector> copyNoToPosition;

  G4String shieldmats, wdth;
  int ConfigNum;

  // Reflective surface for optical studies; defined but not applied.
  G4OpticalSurface *mirrorSurface;

  MySensitiveDetector *sensDetGe, *sensDetNaI;

  // Filled by ConstructDetectorSetup(); see the accessors above.
  std::vector<G4LogicalVolume *> fNaIVolumes;
  std::vector<G4VPhysicalVolume *> fNaIPhysical;
};

#endif
