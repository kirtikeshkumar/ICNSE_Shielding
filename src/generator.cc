// generator.cc
//
// Primary generator (see generator.hh for the list of modes).
//
// Thread model: every worker thread owns a MyPrimaryGenerator. The
// /generator/ commands are executed on each of them; the setters store the
// value in the object and in gGeneratorSettings (guarded by a mutex), and
// GeneratePrimaries copies gGeneratorSettings back at the start of every
// event. All threads therefore use the same, latest settings, and the
// master's run action can read the generator name for the file name.
#include "generator.hh"

#include "G4Exception.hh"
#include "G4Navigator.hh"
#include "G4ParticleDefinition.hh"
#include "G4ParticleTable.hh"
#include "G4RandomTools.hh"
#include "G4SystemOfUnits.hh"
#include "G4TransportationManager.hh"
#include "G4VPhysicalVolume.hh"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <fstream>
#include <mutex>
#include <sstream>

namespace
{
// Name of the selected generator, used in the output file name.
G4String gSelectedGeneratorName = "ParticleGun";
// Guards gSelectedGeneratorName and gGeneratorSettings.
std::mutex gGeneratorSettingsMutex;

// Generator settings shared by all threads (same defaults as the members).
struct GeneratorSettings
{
  G4String type = "gun";
  G4String decaySource = "lead";
  G4String spectrumFile;
  G4String cryInputFile;
  G4ThreeVector puckPosition;
  G4double puckRadius = 1. * cm;
  G4double puckHalfHeight = 0.5 * cm;
  G4int puckZ = 27;
  G4int puckA = 60;
};

GeneratorSettings gGeneratorSettings;

// Random-number function handed to CRY, so that CRY uses Geant4's engine
// and its seeds.
double CRYRandom()
{
  return G4UniformRand();
}

// Lower-case copy of value, for case-insensitive command arguments.
G4String LowerCase(G4String value)
{
  std::transform(value.begin(), value.end(), value.begin(),
                 [](unsigned char ch) { return std::tolower(ch); });
  return value;
}

// Maps (type, decaySource) to the name used in the output file name.
// Caller must hold gGeneratorSettingsMutex.
void UpdateSelectedGeneratorName(const G4String &type,
                                 const G4String &decaySource)
{
  if (type == "cry")
    gSelectedGeneratorName = "CRY";
  else if (type == "decay")
  {
    if (decaySource == "lead")
      gSelectedGeneratorName = "LeadDecay";
    else if (decaySource == "naik40")
      gSelectedGeneratorName = "NaIK40";
    else
      gSelectedGeneratorName = "PuckDecay";
  }
  else if (type == "externalgamma")
    gSelectedGeneratorName = "ExternalGamma";
  else
    gSelectedGeneratorName = "ParticleGun";
}
} // namespace

// Generator without a detector; the decay modes then fail.
MyPrimaryGenerator::MyPrimaryGenerator() : MyPrimaryGenerator(nullptr) {}

// Creates a one-particle gun (1 MeV gamma; /gun/ commands can change it)
// and declares the /generator/ commands.
MyPrimaryGenerator::MyPrimaryGenerator(MyDetectorConstruction *det)
    : fDetector(det), fParticleGun(new G4ParticleGun(1)),
      fMessenger(new G4GenericMessenger(this, "/generator/",
                                        "Primary generator configuration"))
{
  auto *gamma = G4ParticleTable::GetParticleTable()->FindParticle("gamma");
  fParticleGun->SetParticleDefinition(gamma);
  fParticleGun->SetParticleEnergy(1.0 * MeV);

  fMessenger->DeclareMethod("type", &MyPrimaryGenerator::SetGeneratorType,
                            "Select gun, cry, decay, or externalGamma.");
  fMessenger->DeclareMethod("decaySource", &MyPrimaryGenerator::SetDecaySource,
                            "Select lead, naiK40, or puck for decay mode.");
  fMessenger->DeclareMethod("spectrumFile",
                            &MyPrimaryGenerator::SetSpectrumFile,
                            "Two-column gamma spectrum: energy_keV weight.");
  fMessenger->DeclareMethod("puckPosition",
                            &MyPrimaryGenerator::SetPuckPosition,
                            "Puck source centre in the world.");
  fMessenger->DeclareMethod("puckZ", &MyPrimaryGenerator::SetPuckZ,
                            "Puck isotope atomic number.");
  fMessenger->DeclareMethod("puckA", &MyPrimaryGenerator::SetPuckA,
                            "Puck isotope mass number.");
  fMessenger->DeclareMethodWithUnit("puckRadius", "cm",
                                    &MyPrimaryGenerator::SetPuckRadius,
                                    "Puck source radius.");
  fMessenger->DeclareMethodWithUnit("puckHalfHeight", "cm",
                                    &MyPrimaryGenerator::SetPuckHalfHeight,
                                    "Puck source half-height.");
#ifdef USE_CRY
  fMessenger->DeclareMethod("cryInputFile",
                            &MyPrimaryGenerator::SetCryInputFile,
                            "CRY setup file.");
#endif
}

// Deletes the gun, the messenger and the CRY generator.
MyPrimaryGenerator::~MyPrimaryGenerator()
{
  delete fParticleGun;
  delete fMessenger;
#ifdef USE_CRY
  delete cryGen;
#endif
}

// /generator/type: gun, cry, decay or externalGamma (case-insensitive).
// Anything else is a fatal error.
void MyPrimaryGenerator::SetGeneratorType(G4String type)
{
  const G4String selected = LowerCase(type);
  if (selected != "gun" && selected != "cry" &&
      selected != "decay" && selected != "externalgamma")
  {
    G4Exception("MyPrimaryGenerator::SetGeneratorType", "Generator001",
                FatalErrorInArgument,
                "Choose generator type: gun, cry, decay, or externalGamma.");
  }
  std::lock_guard<std::mutex> lock(gGeneratorSettingsMutex);
  fGeneratorType = selected;
  gGeneratorSettings.type = selected;
  UpdateSelectedGeneratorName(gGeneratorSettings.type,
                              gGeneratorSettings.decaySource);
}

// /generator/decaySource: lead, naiK40 or puck (case-insensitive).
void MyPrimaryGenerator::SetDecaySource(G4String source)
{
  const G4String selected = LowerCase(source);
  if (selected != "lead" && selected != "naik40" && selected != "puck")
  {
    G4Exception("MyPrimaryGenerator::SetDecaySource", "Generator002",
                FatalErrorInArgument,
                "Choose decay source: lead, naiK40, or puck.");
  }
  std::lock_guard<std::mutex> lock(gGeneratorSettingsMutex);
  fDecaySource = selected;
  gGeneratorSettings.decaySource = selected;
  UpdateSelectedGeneratorName(gGeneratorSettings.type,
                              gGeneratorSettings.decaySource);
}

// /generator/puckPosition: centre of the puck (x y z, in mm).
void MyPrimaryGenerator::SetPuckPosition(G4ThreeVector sourcePosition)
{
  std::lock_guard<std::mutex> lock(gGeneratorSettingsMutex);
  fPuckPosition = sourcePosition;
  gGeneratorSettings.puckPosition = sourcePosition;
}

// /generator/puckZ: atomic number of the puck isotope (> 0).
void MyPrimaryGenerator::SetPuckZ(G4int atomicNumber)
{
  if (atomicNumber <= 0)
  {
    G4Exception("MyPrimaryGenerator::SetPuckZ", "Generator008",
                FatalErrorInArgument, "Puck atomic number must be positive.");
  }
  std::lock_guard<std::mutex> lock(gGeneratorSettingsMutex);
  fPuckZ = atomicNumber;
  gGeneratorSettings.puckZ = atomicNumber;
}

// /generator/puckA: mass number of the puck isotope (> 0).
void MyPrimaryGenerator::SetPuckA(G4int massNumber)
{
  if (massNumber <= 0)
  {
    G4Exception("MyPrimaryGenerator::SetPuckA", "Generator009",
                FatalErrorInArgument, "Puck mass number must be positive.");
  }
  std::lock_guard<std::mutex> lock(gGeneratorSettingsMutex);
  fPuckA = massNumber;
  gGeneratorSettings.puckA = massNumber;
}

// /generator/puckRadius: puck radius (> 0, default unit cm).
void MyPrimaryGenerator::SetPuckRadius(G4double radius)
{
  if (radius <= 0.)
  {
    G4Exception("MyPrimaryGenerator::SetPuckRadius", "Generator010",
                FatalErrorInArgument, "Puck radius must be positive.");
  }
  std::lock_guard<std::mutex> lock(gGeneratorSettingsMutex);
  fPuckRadius = radius;
  gGeneratorSettings.puckRadius = radius;
}

// /generator/puckHalfHeight: puck half-height (> 0, default unit cm).
void MyPrimaryGenerator::SetPuckHalfHeight(G4double halfHeight)
{
  if (halfHeight <= 0.)
  {
    G4Exception("MyPrimaryGenerator::SetPuckHalfHeight", "Generator011",
                FatalErrorInArgument,
                "Puck half-height must be positive.");
  }
  std::lock_guard<std::mutex> lock(gGeneratorSettingsMutex);
  fPuckHalfHeight = halfHeight;
  gGeneratorSettings.puckHalfHeight = halfHeight;
}

// /generator/spectrumFile: gamma spectrum for externalGamma. Clears the
// loaded spectrum so the file is read on the next event.
void MyPrimaryGenerator::SetSpectrumFile(G4String fileName)
{
  std::lock_guard<std::mutex> lock(gGeneratorSettingsMutex);
  fSpectrumFile = std::move(fileName);
  gGeneratorSettings.spectrumFile = fSpectrumFile;
  fSpectrum.clear();
  fLoadedSpectrumFile.clear();
}

#ifdef USE_CRY
// /generator/cryInputFile: CRY setup file. Deletes the current CRY
// generator so it is rebuilt from the new file on the next event.
void MyPrimaryGenerator::SetCryInputFile(G4String fileName)
{
  std::lock_guard<std::mutex> lock(gGeneratorSettingsMutex);
  cryInputFile = std::move(fileName);
  gGeneratorSettings.cryInputFile = cryInputFile;
  delete cryGen;
  cryGen = nullptr;
  fLoadedCryInputFile.clear();
}

// Reads cryInputFile (one CRY keyword and value per line; blank lines and
// lines starting with # are skipped), joins it into one setup string and
// creates the CRY generator with the data in CRY_DATA_PATH.
void MyPrimaryGenerator::LoadCRY()
{
  std::ifstream input(cryInputFile);
  if (!input)
  {
    G4Exception("MyPrimaryGenerator::LoadCRY", "CRY001", FatalException,
                ("Cannot open CRY input file: " + cryInputFile).c_str());
  }

  std::string line;
  std::string setup;
  while (std::getline(input, line))
  {
    const auto first = line.find_first_not_of(" \t\r\n");
    if (first == std::string::npos || line[first] == '#')
      continue;
    const auto last = line.find_last_not_of(" \t\r\n");
    setup += line.substr(first, last - first + 1) + " ";
  }
  auto *crySetup = new CRYSetup(setup, CRY_DATA_PATH);
  crySetup->setRandomFunction(&CRYRandom);
  cryGen = new CRYGenerator(crySetup);
  fLoadedCryInputFile = cryInputFile;
}
#endif

// Particle currently set on the gun, or "Unknown".
G4String MyPrimaryGenerator::GetParticleName()
{
  auto *particle = fParticleGun->GetParticleDefinition();
  return particle ? particle->GetParticleName() : "Unknown";
}

// Thread-safe read of the generator name (used by MyRunAction).
G4String MyPrimaryGenerator::GetSelectedGeneratorName()
{
  std::lock_guard<std::mutex> lock(gGeneratorSettingsMutex);
  return gSelectedGeneratorName;
}

// Cube version of BoxSource.
void MyPrimaryGenerator::BoxSource(G4double halfLength)
{
  BoxSource(G4ThreeVector(halfLength, halfLength, halfLength));
}

// Particle entering a box: picks a face with probability proportional to
// its area, a uniform point on it, and a direction with cos(theta) to the
// inward normal drawn uniformly in [0, 1), i.e. isotropic over the inward
// hemisphere. (An isotropic external field crossing the surface would
// instead need cos(theta) = sqrt(u).) Sets the members position and
// direction.
void MyPrimaryGenerator::BoxSource(const G4ThreeVector &halfSize)
{
  const G4double areas[3] = {4. * halfSize.y() * halfSize.z(),
                             4. * halfSize.x() * halfSize.z(),
                             4. * halfSize.x() * halfSize.y()};
  const G4double totalArea = 2. * (areas[0] + areas[1] + areas[2]);
  G4double faceChoice = G4UniformRand() * totalArea;
  G4ThreeVector normal;

  if (faceChoice < 2. * areas[0])
  {
    const G4double sign = faceChoice < areas[0] ? 1. : -1.;
    position.set(sign * halfSize.x(),
                 (2. * G4UniformRand() - 1.) * halfSize.y(),
                 (2. * G4UniformRand() - 1.) * halfSize.z());
    normal.set(-sign, 0., 0.);
  }
  else if ((faceChoice -= 2. * areas[0]) < 2. * areas[1])
  {
    const G4double sign = faceChoice < areas[1] ? 1. : -1.;
    position.set((2. * G4UniformRand() - 1.) * halfSize.x(),
                 sign * halfSize.y(),
                 (2. * G4UniformRand() - 1.) * halfSize.z());
    normal.set(0., -sign, 0.);
  }
  else
  {
    faceChoice -= 2. * areas[1];
    const G4double sign = faceChoice < areas[2] ? 1. : -1.;
    position.set((2. * G4UniformRand() - 1.) * halfSize.x(),
                 (2. * G4UniformRand() - 1.) * halfSize.y(),
                 sign * halfSize.z());
    normal.set(0., 0., -sign);
  }

  const G4ThreeVector tangent1 = normal.orthogonal().unit();
  const G4ThreeVector tangent2 = normal.cross(tangent1);
  const G4double cosTheta = G4UniformRand();
  const G4double sinTheta = std::sqrt(1. - cosTheta * cosTheta);
  const G4double phi = CLHEP::twopi * G4UniformRand();
  direction = (cosTheta * normal +
               sinTheta * (std::cos(phi) * tangent1 +
                           std::sin(phi) * tangent2))
                  .unit();
}

// Uniform point inside a cylinder centred at loc: r = R*sqrt(u) gives a
// uniform density over the disc. axis selects the cylinder axis (x, y or
// z; any other vector is treated as z). Sets the member position.
void MyPrimaryGenerator::CylinderVolumeSource(G4ThreeVector loc,
                                              G4double halfHt,
                                              G4double radius,
                                              G4ThreeVector axis)
{
  const G4double r = radius * std::sqrt(G4UniformRand());
  const G4double phi = CLHEP::twopi * G4UniformRand();
  const G4double z = (2. * G4UniformRand() - 1.) * halfHt;
  const G4double x = r * std::cos(phi);
  const G4double y = r * std::sin(phi);
  const G4ThreeVector local = axis == G4ThreeVector(0., 1., 0.)
                                  ? G4ThreeVector(x, z, y)
                              : axis == G4ThreeVector(1., 0., 0.)
                                  ? G4ThreeVector(z, x, y)
                                  : G4ThreeVector(x, y, z);
  position = loc + local;
}

// Uniform point inside material "Pb": draws points in the box |x| < 25,
// |y| < 35, |z| < 22.5 cm (the lead pit) and keeps the first whose volume
// is made of Pb. The lead lid lies outside this box and is never sampled.
// Fatal error after 100000 failed tries.
G4ThreeVector MyPrimaryGenerator::SampleLeadPosition() const
{
  auto *navigator =
      G4TransportationManager::GetTransportationManager()
          ->GetNavigatorForTracking();
  for (G4int attempt = 0; attempt < 100000; ++attempt)
  {
    const G4ThreeVector candidate((2. * G4UniformRand() - 1.) * 25. * cm,
                                  (2. * G4UniformRand() - 1.) * 35. * cm,
                                  (2. * G4UniformRand() - 1.) * 22.5 * cm);
    auto *volume = navigator->LocateGlobalPointAndSetup(candidate, nullptr,
                                                        false);
    if (volume && volume->GetLogicalVolume()->GetMaterial()->GetName() == "Pb")
      return candidate;
  }
  G4Exception("MyPrimaryGenerator::SampleLeadPosition", "Generator003",
              FatalException, "Could not sample a point inside the lead.");
  return {};
}

// Ground-state ion (excitation 0) of the given Z and A; fatal if missing.
G4ParticleDefinition *MyPrimaryGenerator::GetIon(G4int atomicNumber,
                                                  G4int massNumber) const
{
  auto *ion = G4IonTable::GetIonTable()->GetIon(atomicNumber, massNumber, 0.);
  if (!ion)
  {
    G4Exception("MyPrimaryGenerator::GetIon", "Generator004", FatalException,
                "Could not create the requested radioactive ion.");
  }
  return ion;
}

// One radioactive ion at rest, left to decay by the radioactive-decay
// physics:
//   lead   : Pb-210, uniform in the lead pit
//   naik40 : K-40, uniform in a randomly chosen NaI crystal
//   puck   : (puckZ, puckA), uniform in the puck cylinder
void MyPrimaryGenerator::GenerateDecaySource(G4Event *event)
{
  if (!fDetector)
  {
    G4Exception("MyPrimaryGenerator::GenerateDecaySource", "Generator005",
                FatalException,
                "Decay sources require detector construction.");
  }

  G4ParticleDefinition *ion = nullptr;
  if (fDecaySource == "lead")
  {
    ion = GetIon(82, 210);
    position = SampleLeadPosition();
  }
  else if (fDecaySource == "naik40")
  {
    ion = GetIon(19, 40);
    const auto crystals = fDetector->GetNaIPhysical();
    if (crystals.empty())
    {
      G4Exception("MyPrimaryGenerator::GenerateDecaySource", "Generator006",
                  FatalException, "No NaI crystals are available.");
    }
    const auto *crystal = crystals[static_cast<std::size_t>(
        G4UniformRand() * crystals.size())];
    auto *solid = dynamic_cast<G4Tubs *>(
        crystal->GetLogicalVolume()->GetSolid());
    if (!solid)
    {
      G4Exception("MyPrimaryGenerator::GenerateDecaySource", "Generator007",
                  FatalException, "NaI crystal is not a cylindrical volume.");
    }
    CylinderVolumeSource(crystal->GetTranslation(), solid->GetZHalfLength(),
                         solid->GetOuterRadius());
  }
  else
  {
    ion = GetIon(fPuckZ, fPuckA);
    CylinderVolumeSource(fPuckPosition, fPuckHalfHeight, fPuckRadius);
  }

  // Neutral ion with zero kinetic energy; the direction is irrelevant.
  fParticleGun->SetParticleDefinition(ion);
  fParticleGun->SetParticleCharge(0. * eplus);
  fParticleGun->SetParticleEnergy(0. * keV);
  fParticleGun->SetParticlePosition(position);
  fParticleGun->SetParticleMomentumDirection(G4RandomDirection());
  fParticleGun->GeneratePrimaryVertex(event);
}

// Reads fSpectrumFile: rows of "energy_keV weight" (blank lines and lines
// starting with # are skipped; zero weights are dropped). Stores
// (energy, cumulative weight) pairs in fSpectrum for inverse-CDF sampling.
// Fatal error on a missing file, a malformed row or no positive weight.
void MyPrimaryGenerator::LoadSpectrum()
{
  if (fSpectrumFile.empty())
  {
    G4Exception("MyPrimaryGenerator::LoadSpectrum", "Spectrum001",
                FatalException,
                "Set /generator/spectrumFile before selecting externalGamma.");
  }

  std::ifstream input(fSpectrumFile);
  if (!input)
  {
    G4Exception("MyPrimaryGenerator::LoadSpectrum", "Spectrum002",
                FatalException,
                ("Cannot open gamma spectrum: " + fSpectrumFile).c_str());
  }

  std::vector<std::pair<G4double, G4double>> points;
  std::string line;
  G4double cumulative = 0.;
  while (std::getline(input, line))
  {
    const auto first = line.find_first_not_of(" \t\r\n");
    if (first == std::string::npos || line[first] == '#')
      continue;
    std::istringstream row(line);
    G4double energyKeV = 0.;
    G4double weight = 0.;
    if (!(row >> energyKeV >> weight) || !std::isfinite(energyKeV) ||
        !std::isfinite(weight) || energyKeV <= 0. || weight < 0.)
    {
      G4Exception("MyPrimaryGenerator::LoadSpectrum", "Spectrum003",
                  FatalException,
                  "Spectrum rows must contain positive energy_keV and "
                  "non-negative weight.");
    }
    if (weight == 0.)
      continue;
    cumulative += weight;
    points.emplace_back(energyKeV * keV, cumulative);
  }
  if (points.empty() || cumulative <= 0.)
  {
    G4Exception("MyPrimaryGenerator::LoadSpectrum", "Spectrum004",
                FatalException,
                "Gamma spectrum has no positive sampling weights.");
  }
  fSpectrum = std::move(points);
  fLoadedSpectrumFile = fSpectrumFile;
}

// One gamma whose energy is drawn from the spectrum (only the listed
// energies, no interpolation), starting on the surface of a 52 x 72 x 66 cm
// box around the shield and pointing inward.
void MyPrimaryGenerator::GenerateExternalGamma(G4Event *event)
{
  if (fSpectrum.empty())
    LoadSpectrum();

  // First entry whose cumulative weight reaches a uniform sample.
  const G4double totalWeight = fSpectrum.back().second;
  const G4double sample = G4UniformRand() * totalWeight;
  const auto point = std::lower_bound(
      fSpectrum.begin(), fSpectrum.end(), sample,
      [](const auto &entry, G4double value) { return entry.second < value; });
  auto *gamma = G4ParticleTable::GetParticleTable()->FindParticle("gamma");
  fParticleGun->SetParticleDefinition(gamma);
  fParticleGun->SetParticleEnergy(point->first);
  BoxSource(G4ThreeVector(26. * cm, 36. * cm, 33. * cm));
  fParticleGun->SetParticlePosition(position);
  fParticleGun->SetParticleMomentumDirection(direction);
  fParticleGun->GeneratePrimaryVertex(event);
}

// Called once per event. Copies the shared settings, then dispatches to
// the selected mode. Falls through to the plain particle gun for "gun".
void MyPrimaryGenerator::GeneratePrimaries(G4Event *event)
{
  // Take this thread's copy of the shared settings.
  {
    std::lock_guard<std::mutex> lock(gGeneratorSettingsMutex);
    fGeneratorType = gGeneratorSettings.type;
    fDecaySource = gGeneratorSettings.decaySource;
    fSpectrumFile = gGeneratorSettings.spectrumFile;
    fPuckPosition = gGeneratorSettings.puckPosition;
    fPuckRadius = gGeneratorSettings.puckRadius;
    fPuckHalfHeight = gGeneratorSettings.puckHalfHeight;
    fPuckZ = gGeneratorSettings.puckZ;
    fPuckA = gGeneratorSettings.puckA;
#ifdef USE_CRY
    cryInputFile = gGeneratorSettings.cryInputFile;
#endif
  }
  // Reload the spectrum if the file name changed.
  if (fSpectrumFile != fLoadedSpectrumFile)
    fSpectrum.clear();

  if (fGeneratorType == "decay")
  {
    GenerateDecaySource(event);
    return;
  }
  if (fGeneratorType == "externalgamma")
  {
    GenerateExternalGamma(event);
    return;
  }
  // CRY: one shower per event. Each CRY particle becomes a primary with
  // CRY's type, direction, kinetic energy and time; its position is drawn
  // uniformly on the plane z = 33 cm, |x| < 26 cm, |y| < 36 cm (above the
  // lead lid). CRY's own x, y are not used.
  if (fGeneratorType == "cry")
  {
#ifdef USE_CRY
    if (cryInputFile != fLoadedCryInputFile)
    {
      delete cryGen;
      cryGen = nullptr;
    }
    if (!cryGen)
    {
      if (cryInputFile.empty())
      {
        G4Exception("MyPrimaryGenerator::GeneratePrimaries", "CRY002",
                    FatalException,
                    "Set /generator/cryInputFile before selecting CRY.");
      }
      LoadCRY();
    }
    // Free anything left from a previous event, then generate a shower.
    for (auto *particle : cryParticles)
      delete particle;
    cryParticles.clear();
    cryGen->genEvent(&cryParticles);
    auto *table = G4ParticleTable::GetParticleTable();
    for (auto *particle : cryParticles)
    {
      auto *definition = table->FindParticle(particle->PDGid());
      if (!definition)
      {
        G4Exception("MyPrimaryGenerator::GeneratePrimaries", "CRY004",
                    FatalException,
                    "CRY generated a particle absent from the particle table.");
      }
      fParticleGun->SetParticleDefinition(definition);
      fParticleGun->SetParticlePosition(
          G4ThreeVector((2. * G4UniformRand() - 1.) * 26. * cm,
                        (2. * G4UniformRand() - 1.) * 36. * cm,
                        33. * cm));
      fParticleGun->SetParticleMomentumDirection(
          G4ThreeVector(particle->u(), particle->v(), particle->w()));
      fParticleGun->SetParticleEnergy(particle->ke() * MeV);
      fParticleGun->SetParticleTime(particle->t() * s);
      fParticleGun->GeneratePrimaryVertex(event);
      delete particle;
    }
    cryParticles.clear();
    return;
#else
    G4Exception("MyPrimaryGenerator::GeneratePrimaries", "CRY003",
                FatalException,
                "CRY was not enabled when this executable was built.");
#endif
  }

  // "gun": fire the particle gun as configured by /gun/ commands.
  fParticleGun->GeneratePrimaryVertex(event);
}
