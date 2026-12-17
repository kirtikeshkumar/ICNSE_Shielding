// construction.cc
//
// Geometry and materials of the low-threshold set-up (see construction.hh).
//
// Layout (world coordinates, cm):
//   - 4 NaI(Tl) crystals, r = 3.75, half-height 3.75, copy numbers 120-123,
//     at (0,-14,-13.4), (0,-6,-13.4), (7,-10,-13.4), (-7,-10,-13.4),
//     each in a 1.5 mm aluminium can (copy numbers 140-143)
//   - lead pit 50 x 70 x 45 with a 25 x 50 x 40 cavity open at the top
//   - 0.5 mm copper lining in the cavity
//   - 5 cm borated-PE lid (centre z = 25) and 5 cm lead lid (centre z = 30)
#include "construction.hh"
#include "G4Exception.hh"
#include <G4LogicalVolume.hh>
#include <algorithm>
#include <string>

// Defines the materials and the world half-size (10 m per axis). The
// commented-out messenger belongs to the shielding-scan version.
MyDetectorConstruction::MyDetectorConstruction() {
  DefineMaterials();
  std::cout << "***********************************" << std::endl;
  std::cout << "Constructor Called" << std::endl;
  // width.push_back(2.0 * cm);
  // shieldmats = "HDPE";

  // fMessenger =
  //     new G4GenericMessenger(this, "/detector/", "Shield Layer
  //     Construction");

  // fMessenger->DeclareProperty("width", wdth, "Thickness of Shield");
  // fMessenger->DeclareProperty("shieldMat", shieldmats, "Shield Material");

  // fMessenger->DeclareProperty("Configuration", ConfigNum, "Configuration of
  // Detectors");

  xWorld = 10. * m;
  yWorld = 10. * m;
  zWorld = 10. * m;

  // xloc = 0.09 * m;

  // MatMap["HDPE"] = HDPE;
  // MatMap["BP"] = BoratedPE;
  // MatMap["Pb"] = Lead;
  // MatMap["Cu"] = Copper;
  // MatMap["SS"] = Steel;
}

// Same as the default constructor. mat and th (shield materials and
// thicknesses) are ignored; their parsing is commented out.
MyDetectorConstruction::MyDetectorConstruction(std::string mat,
                                               std::string th) {
  DefineMaterials();

  xWorld = 10. * m;
  yWorld = 10. * m;
  zWorld = 10. * m;

  // xloc = 0.09 * m;

  // MatMap["H"] = HDPE;
  // MatMap["B"] = BoratedPE;
  // MatMap["L"] = Lead;
  // MatMap["C"] = Copper;

  // shieldmats += mat;
  // for (int ijk = 0; ijk < shieldmats.length(); ijk++) {
  //   G4String key(1, shieldmats[ijk]);
  //   shieldMats.push_back(key);
  // }

  // std::istringstream iss(th);
  // std::string token;
  // netWidth = 0;
  // while (std::getline(iss, token, ' ')) {
  //   width.push_back(std::stof(token)); // convert to float
  //   netWidth += std::stof(token);
  // }
}

// Volumes and materials are owned by the Geant4 stores.
MyDetectorConstruction::~MyDetectorConstruction() {}

// Creates all materials. Used in this geometry: air (world), NaI, Al,
// Pb, Cu and borated PE. HDPE, steel, Ge, vacuum and the plastic
// scintillator (with optical properties) are left from earlier versions.
void MyDetectorConstruction::DefineMaterials() {
  G4NistManager *nist = G4NistManager::Instance();

  // NIST materials: air, vinyltoluene plastic scintillator, vacuum.
  worldMat = nist->FindOrBuildMaterial("G4_AIR");
  myTolueneMat = nist->FindOrBuildMaterial("G4_PLASTIC_SC_VINYLTOLUENE");
  Vaccum = nist->FindOrBuildMaterial("G4_Galactic");

  G4double fractionmass;
  // Borated polyethylene: 95% polyethylene + 5% boron by mass.
  BoratedPE = new G4Material("BoratedPE", 1.04 * g / cm3, 2);
  BoratedPE->AddMaterial(nist->FindOrBuildMaterial("G4_POLYETHYLENE"),
                         fractionmass = 95. * perCent);
  BoratedPE->AddElement(nist->FindOrBuildElement("B"),
                        fractionmass = 5. * perCent);

  // High-density polyethylene, NaI, lead, copper, germanium, aluminium.
  HDPE = new G4Material("HDPE", 0.97 * g / cm3, 1);
  HDPE->AddMaterial(nist->FindOrBuildMaterial("G4_POLYETHYLENE"),
                    100. * perCent);
  NaI = new G4Material("NaI", 3.667 * g / cm3, 1);
  NaI->AddMaterial(nist->FindOrBuildMaterial("G4_SODIUM_IODIDE"),
                   100. * perCent);

  Lead = new G4Material("Pb", 11.4 * g / cm3, 1);
  Lead->AddElement(nist->FindOrBuildElement("Pb"), 100. * perCent);
  //   G4Isotope *Pb210 = new G4Isotope("Pb210", 82, 210, 209.984 * g / mole);
  //   G4Element *elPb210 = new G4Element("Lead210", "Pb210", 1);
  //   elPb210->AddIsotope(Pb210, 100. * perCent);
  //   Lead->AddElement(elPb210, 10. * perCent);

  Copper = new G4Material("Cu", 8.96 * g / cm3, 1);
  Copper->AddMaterial(nist->FindOrBuildMaterial("G4_Cu"), 100. * perCent);
  Mat_Ge = new G4Material("Ge", 5.323 * g / cm3, 1);
  Mat_Ge->AddMaterial(nist->FindOrBuildMaterial("G4_Ge"), 100. * perCent);
  Mat_Al = new G4Material("Al", 2.7 * g / cm3, 1);
  Mat_Al->AddMaterial(nist->FindOrBuildMaterial("G4_Al"), 100. * perCent);
  Steel = nist->FindOrBuildMaterial("G4_STAINLESS-STEEL");

  // Optical properties (only relevant if optical physics is enabled, which
  // it is not): refractive indices for air and the plastic scintillator,
  // the scintillator emission spectrum, and a perfectly reflecting surface.
  // Photon energies span 0.2-0.9 um wavelengths.
  G4double energy[2] = {1.239841939 * eV / 0.9, 1.239841939 * eV / 0.2};
  G4double rindexWorld[2] = {1.0, 1.0};
  G4double rindexPVT[2] = {1.58, 1.58};

  G4double reflectivity[2] = {1.0, 1.0};

  G4double energy_spectrum[31] = {
      2.3884 * eV, 2.4523 * eV, 2.5240 * eV, 2.5945 * eV, 2.6358 * eV,
      2.6664 * eV, 2.7058 * eV, 2.7528 * eV, 2.7948 * eV, 2.8122 * eV,
      2.8337 * eV, 2.8414 * eV, 2.8491 * eV, 2.8743 * eV, 2.8995 * eV,
      2.9227 * eV, 2.9604 * eV, 2.9873 * eV, 3.0093 * eV, 3.0254 * eV,
      3.0494 * eV, 3.0995 * eV, 3.1235 * eV, 3.1503 * eV, 3.1862 * eV,
      3.2275 * eV, 3.2700 * eV, 3.3184 * eV, 3.3538 * eV, 3.4048 * eV,
      3.4474 * eV};
  G4double energy_fraction[31] = {
      0.0225734, 0.0539278, 0.0985471, 0.171136,  0.229339,  0.296938,
      0.395068,  0.489164,  0.579315,  0.641705,  0.745296,  0.82371,
      0.898134,  0.971118,  0.992241,  0.972151,  0.877506,  0.761649,
      0.676411,  0.56328,   0.427499,  0.249022,  0.18772,   0.146354,
      0.112922,  0.0821281, 0.0659618, 0.0484438, 0.0376407, 0.0281014,
      0.0279145};

  G4MaterialPropertiesTable *mptWorld = new G4MaterialPropertiesTable();
  mptWorld->AddProperty("RINDEX", energy, rindexWorld, 2);
  worldMat->SetMaterialPropertiesTable(mptWorld);

  G4double fraction[2] = {1.0, 1.0};
  G4double absorption[2] = {2.1 * m, 2.1 * m};

  G4MaterialPropertiesTable *mptPVT = new G4MaterialPropertiesTable();
  mptPVT->AddProperty("RINDEX", energy, rindexPVT, 2);
  mptPVT->AddProperty("SCINTILLATIONCOMPONENT1", energy_spectrum,
                      energy_fraction, 31);
  mptPVT->AddConstProperty("SCINTILLATIONYIELD", 11136 / MeV);
  mptPVT->AddConstProperty("RESOLUTIONSCALE", 1.0);
  mptPVT->AddConstProperty("SCINTILLATIONTIMECONSTANT1", 2.1 * ns);
  mptPVT->AddConstProperty("SCINTILLATIONYIELD1", 1.);
  mptPVT->AddProperty("ABSLENGTH", energy, absorption, 2);

  myTolueneMat->SetMaterialPropertiesTable(mptPVT);

  mirrorSurface = new G4OpticalSurface("mirrorSurface");

  mirrorSurface->SetType(dielectric_metal);
  mirrorSurface->SetFinish(ground);
  mirrorSurface->SetModel(unified);

  G4MaterialPropertiesTable *mptMirror = new G4MaterialPropertiesTable();
  mptMirror->AddProperty("REFLECTIVITY", energy, reflectivity, 2);
  mirrorSurface->SetMaterialPropertiesTable(mptMirror);
}

// Hollow cylinder closed by a disc at each end (a detector can).
// rin: inner radius, thickness: wall and cap thickness, halfHtIn: inner
// half-height; all in cm. The caps are added outside the inner height.
G4VSolid *MyDetectorConstruction::ClosedHollowCylinder(double rin,
                                                       double thickness,
                                                       double halfHtIn) {
  double rout = rin + thickness;
  G4VSolid *cylinder = new G4Tubs("Cylinder", rin * cm, rout * cm,
                                  halfHtIn * cm, 0 * deg, 360 * deg);
  G4VSolid *TopCap = new G4Tubs("TopCap", 0 * cm, rout * cm,
                                (thickness / 2.0) * cm, 0 * deg, 360 * deg);
  G4VSolid *BotCap = new G4Tubs("BotCap", 0 * cm, rout * cm,
                                (thickness / 2.0) * cm, 0 * deg, 360 * deg);
  G4VSolid *UnionTopCap = new G4UnionSolid(
      "UnionTopCap", cylinder, TopCap, 0,
      G4ThreeVector(0., 0., (halfHtIn + thickness / 2.0) * cm));
  G4VSolid *ClosedCyl = new G4UnionSolid(
      "ClosedCyl", UnionTopCap, BotCap, 0,
      G4ThreeVector(0., 0., -1.0 * (halfHtIn + thickness / 2.0) * cm));
  return ClosedCyl;
}

// NaI crystal: solid cylinder, radius 3.75 cm, half-height 3.75 cm.
G4LogicalVolume *MyDetectorConstruction::ConstructNaI() {
  solidNaI = new G4Tubs("NaICrystal", 0 * cm, 3.75 * cm, 3.75 * cm, 0 * deg,
                        360 * deg);
  G4LogicalVolume *logicNaI = new G4LogicalVolume(solidNaI, NaI, "logicNaI");
  return logicNaI;
}

// Places the crystals, their cans and the shield in the world.
void MyDetectorConstruction::ConstructDetectorSetup() {
  // logicHPGe = ConstructHPGe();
  // Aluminium can: inner radius 3.85 cm, 1.5 mm walls, inner half-height
  // 3.85 cm (0.1 cm gap around the crystal).
  solidNaIClad = ClosedHollowCylinder(3.85, 0.15, 3.85);
  logicNaI = ConstructNaI();
  logicNaIClad = new G4LogicalVolume(solidNaIClad, Mat_Al, "logicNaIClad");
  fNaIVolumes.push_back(logicNaI);

  // Crystal positions relative to the set-up centre locSetup: two crystals
  // 8 cm apart along y, two 14 cm apart along x.
  std::vector<G4ThreeVector> posNaI;
  posNaI.push_back(G4ThreeVector(0., -4. * cm, 0.));
  posNaI.push_back(G4ThreeVector(0., 4. * cm, 0.));
  posNaI.push_back(G4ThreeVector(7. * cm, 0., 0.));
  posNaI.push_back(G4ThreeVector(-7. * cm, 0., 0.));

  G4ThreeVector locSetup = G4ThreeVector(0., -10.0 * cm, -13.4 * cm);

  // Place the crystals with copy numbers 120-123 (overlap check on).
  for (int iter = 0; iter < posNaI.size(); iter++) {
    std::string name = "physNaI_" + std::to_string(iter);
    int copy = 120 + iter;
    physNaI.push_back(new G4PVPlacement(0, posNaI[iter] + locSetup, logicNaI,
                                        name, logicWorld, true, copy, true));
    std::cout << copy << " Placed at: " << posNaI[iter] + locSetup << std::endl;
  }

  // Kept for the K-40 generator.
  fNaIPhysical = physNaI;

  // Place a can at each crystal position, copy numbers 140-143.

  for (int iter = 0; iter < physNaI.size(); iter++) {
    int copy = 140 + iter;
    G4ThreeVector pos = physNaI[iter]->GetTranslation();
    std::string name = "physNaI_Clad_" + std::to_string(iter);
    physNaIClad.push_back(
        new G4PVPlacement(0, G4ThreeVector(pos.x(), pos.y(), pos.z()),
                          logicNaIClad, name, logicWorld, true, copy, true));
  }

  // Lead pit: 50 x 70 x 45 cm box minus a 25 x 50 x 40 cm cavity shifted
  // 2.5 cm up, so the cavity is open at the top.
  G4VSolid *boxout =
      new G4Box("Boxout", 0.5 * 50. * cm, 0.5 * 70. * cm, 0.5 * 45. * cm);
  G4VSolid *boxin =
      new G4Box("Boxin", 0.5 * 25. * cm, 0.5 * 50. * cm, 0.5 * 40. * cm);
  G4VSolid *Pb1 = new G4SubtractionSolid("physPb1", boxout, boxin, 0,
                                         G4ThreeVector(0., 0., 2.5 * cm));
  logicPb = new G4LogicalVolume(Pb1, Lead, "logicPb1");
  physPb1 = new G4PVPlacement(0, G4ThreeVector(0., 0., 0.), logicPb, "physPb1",
                              logicWorld, false, 0, true);

  // Copper lining: 0.5 mm walls inside the cavity, open at the top.
  G4VSolid *boxout2 =
      new G4Box("Boxout2", 0.5 * 25. * cm, 0.5 * 50. * cm, 0.5 * 40. * cm);
  G4VSolid *boxin2 =
      new G4Box("Boxin2", 0.5 * 24.9 * cm, 0.5 * 49.9 * cm, 0.5 * 39.9 * cm);
  G4VSolid *Cu = new G4SubtractionSolid("physCu", boxout2, boxin2, 0,
                                        G4ThreeVector(0., 0., 0.25 * mm));
  logicCu = new G4LogicalVolume(Cu, Copper, "logicCu");
  physCu = new G4PVPlacement(0, G4ThreeVector(0., 0., 2.5 * cm), logicCu,
                             "physCu", logicWorld, false, 0, true);

  // Borated-PE lid, 5 cm thick, on top of the pit (z = 22.5 to 27.5 cm).
  G4Box *bpLid =
      new G4Box("Boxout", 0.5 * 25. * cm, 0.5 * 50. * cm, 0.5 * 5. * cm);
  G4LogicalVolume *logicBPLid =
      new G4LogicalVolume(bpLid, BoratedPE, "logicBPLid");
  G4VPhysicalVolume *physBPLid =
      new G4PVPlacement(0, G4ThreeVector(0., 0., 25. * cm), logicBPLid,
                        "physBPLid", logicWorld, false, 0, true);

  // Lead lid, 5 cm thick, above the BP lid (z = 27.5 to 32.5 cm).
  G4Box *pbLid =
      new G4Box("Boxout", 0.5 * 25. * cm, 0.5 * 50. * cm, 0.5 * 5. * cm);
  G4LogicalVolume *logicPbLid = new G4LogicalVolume(pbLid, Lead, "logicPbLid");
  G4VPhysicalVolume *physPbLid =
      new G4PVPlacement(0, G4ThreeVector(0., 0., 30. * cm), logicPbLid,
                        "physPbLid", logicWorld, false, 0, true);
}

// Rectangular shell: box of outer size xsz*ysz*zsz minus an inner box
// smaller by thickness on every side (cm). offset shifts the cavity along
// -x. Not used by the current geometry.
G4VSolid *MyDetectorConstruction::ConstructShell(double xsz, double ysz,
                                                 double zsz, double thickness,
                                                 double offset = 0.0) {
  G4VSolid *boxout =
      new G4Box("Boxout", 0.5 * xsz * cm, 0.5 * ysz * cm, 0.5 * zsz * cm);
  G4VSolid *boxin =
      new G4Box("Boxin", (0.5 * xsz - thickness) * cm,
                (0.5 * ysz - thickness) * cm, (0.5 * zsz - thickness) * cm);
  G4VSolid *shell =
      new G4SubtractionSolid("BoxOut-BoxIn", boxout, boxin, 0,
                             G4ThreeVector(-1.0 * offset * cm, 0., 0.));
  return shell;
}

// Builds the geometry and returns the world. The commented-out block parsed
// the material/thickness lists of the shielding-scan version.
G4VPhysicalVolume *MyDetectorConstruction::Construct() {

  // The following part is for parsing the run.mac to get material and
  // thickness for singleSheets
  //
  // std::istringstream iss(wdth);
  // std::string token;
  // netWidth = 0;
  // width.clear();
  // shieldMats.clear();
  // while (std::getline(iss, token, '_')) {
  //   width.push_back(std::stof(token)); // convert to float
  //   netWidth += std::stof(token);
  // }
  // std::istringstream ist(shieldmats);
  // while (std::getline(ist, token, '_')) {
  //   shieldMats.push_back(token);
  // }
  // if (shieldMats.size() != width.size()) {
  //   G4Exception("MyDetectorConstruction::Construct()", "ConstructionError",
  //               FatalException,
  //               "Size of Material List and Widhts not same. Aborting.");
  // }

  // World: 20 m air cube (half-size 10 m), copy number 100.
  solidWorld = new G4Box("solidWorld", xWorld, yWorld, zWorld);
  logicWorld = new G4LogicalVolume(solidWorld, worldMat, "logicWorld");
  // logicWorld= new G4LogicalVolume(solidWorld,Vaccum,"logicWorld");
  physWorld = new G4PVPlacement(0, G4ThreeVector(0., 0., 0.), logicWorld,
                                "physWorld", 0, false, 100, true);

  // ConstructSingleSheet();
  ConstructDetectorSetup();

  return physWorld;
}

// void MyDetectorConstruction::FindLeadVolumes()
// {
//     fLeadVolumes.clear();
//     fLeadThickness.clear();
//     if (!LogicArrangement.empty())
//     {
//         // fLeadVolumes.clear();
//         // const auto *physStore = G4PhysicalVolumeStore::GetInstance();

//         // for (auto *pv : *physStore) {
//         //   if (!pv)
//         //     continue;
//         //   auto *lv = pv->GetLogicalVolume();
//         //   if (!lv || !lv->GetMaterial())
//         //     continue;

//         //   auto matName = lv->GetMaterial()->GetName();
//         //   if (matName.contains("Pb") || matName.contains("Lead")) {
//         //     LeadVolumeInfo info;
//         //     info.name = pv->GetName();
//         //     info.position = pv->GetTranslation();
//         //     info.solid = lv->GetSolid();
//         //     info.logical = lv;
//         //     info.volume = lv->GetSolid()->GetCubicVolume();
//         //     fLeadVolumes.push_back(info);
//         //   }
//         // }
//     }
//     else
//     {
//         for (int ij = 0; ij < shieldMats.size(); ij++)
//         {
//             if (shieldMats[ij] == "Pb" || shieldMats[ij] == "L")
//             {
//                 fLeadVolumes.push_back(logicVols[ij]);
//                 fLeadThickness.push_back(width[ij]);
//                 fLeadPhysical.push_back(physVols[ij]);
//                 std::cout << "Layer: " << ij << " with thickness: " <<
//                 width[ij] / cm
//                           << " is made of Lead";
//             }
//         }
//     }
// }

// Called per thread. Creates the sensitive detector "SensitiveDetector",
// registers it with the SD manager and attaches it to the NaI crystals.
void MyDetectorConstruction::ConstructSDandField() {
  //   G4cout << "G4WT" << G4Threading::G4GetThreadId() << " >
  //   ConstructSDandField"
  //          << G4endl;
  MySensitiveDetector *sensDet = new MySensitiveDetector("SensitiveDetector");
  //   G4cout << "G4WT" << G4Threading::G4GetThreadId()
  //          << " > SD created: " << sensDet << G4endl;
  G4SDManager::GetSDMpointer()->AddNewDetector(sensDet);
  logicNaI->SetSensitiveDetector(sensDet);
  //   G4cout << "G4WT" << G4Threading::G4GetThreadId()
  //          << " > SD attached to logicNaI" << G4endl;
}
