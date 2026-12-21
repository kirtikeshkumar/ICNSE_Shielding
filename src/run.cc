#include "run.hh"
#include "generator.hh"

#include "G4Exception.hh"
#include "Randomize.hh"
#include "G4SystemOfUnits.hh"
#include "G4ios.hh"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <limits>
#include <mutex>
#include <sstream>
#include <utility>

namespace
{
std::mutex gAnalysisSettingsMutex;
G4String gResolutionFile;
G4bool gUseResolution = true;

bool SolveSystem(G4double matrix[3][4], G4int size, G4double result[3])
{
  for (G4int column = 0; column < size; ++column)
  {
    G4int pivot = column;
    for (G4int row = column + 1; row < size; ++row)
      if (std::abs(matrix[row][column]) >
          std::abs(matrix[pivot][column]))
        pivot = row;
    if (std::abs(matrix[pivot][column]) < 1.e-12)
      return false;
    for (G4int entry = column; entry <= size; ++entry)
      std::swap(matrix[column][entry], matrix[pivot][entry]);

    const G4double divisor = matrix[column][column];
    for (G4int entry = column; entry <= size; ++entry)
      matrix[column][entry] /= divisor;
    for (G4int row = 0; row < size; ++row)
    {
      if (row == column)
        continue;
      const G4double factor = matrix[row][column];
      for (G4int entry = column; entry <= size; ++entry)
        matrix[row][entry] -= factor * matrix[column][entry];
    }
  }
  for (G4int index = 0; index < size; ++index)
    result[index] = matrix[index][size];
  return true;
}

std::string CurrentDate()
{
  const std::time_t now = std::time(nullptr);
  std::tm localTime{};
  localtime_r(&now, &localTime);
  std::ostringstream date;
  date << std::put_time(&localTime, "%Y%m%d");
  return date.str();
}
} // namespace

MyRunAction::MyRunAction()
{
  auto *man = G4AnalysisManager::Instance();
  man->SetDefaultFileType("root");
#ifdef USE_MT
  man->SetNtupleMerging(true);
#endif

  man->CreateNtuple("BranchColl", "BranchColl");
  man->CreateNtupleIColumn("EvNo");
  man->CreateNtupleIColumn("Copy");
  man->CreateNtupleSColumn("DetectorMat");
  man->CreateNtupleDColumn("EnergyDep");
  man->CreateNtupleSColumn("Branch");
  man->CreateNtupleDColumn("EDepTime");
  man->CreateNtupleDColumn("DecayTime");
  man->CreateNtupleDColumn("OrigDecayTime");
  man->CreateNtupleSColumn("OrigDecayParticle");
  man->FinishNtuple();

  man->CreateNtuple("EventColl", "EventColl");
  man->CreateNtupleIColumn("EvNo");
  man->CreateNtupleIColumn("Copy");
  man->CreateNtupleSColumn("DetectorMat");
  man->CreateNtupleDColumn("EnergyDep");
  man->CreateNtupleIColumn("NumHitPrimary");
  man->FinishNtuple();

  fEventNtupleId = man->CreateNtuple("NaIEvent", "NaI(Tl) event summary");
  man->CreateNtupleIColumn(fEventNtupleId, "EventID");
  man->CreateNtupleIColumn(fEventNtupleId, "CrystalCopyNumber");
  man->CreateNtupleDColumn(fEventNtupleId, "EnergyDeposit_keV");
  man->CreateNtupleDColumn(fEventNtupleId, "FirstDepositTime_ns");
  man->CreateNtupleDColumn(fEventNtupleId, "LastDepositTime_ns");
  man->CreateNtupleDColumn(fEventNtupleId, "DepositDuration_ns");
  man->CreateNtupleDColumn(fEventNtupleId, "SmearedEnergy_keV");
  man->CreateNtupleDColumn(fEventNtupleId, "ResolutionSigma_keV");
  man->CreateNtupleIColumn(fEventNtupleId, "HitCount");
  man->FinishNtuple(fEventNtupleId);

#ifdef USE_CRY
  man->CreateNtuple("DecayParticle", "DecayParticle");
  man->CreateNtupleIColumn("EvNo");
  man->CreateNtupleSColumn("ParticleName");
  man->CreateNtupleDColumn("locX");
  man->CreateNtupleDColumn("locY");
  man->CreateNtupleDColumn("locZ");
  man->FinishNtuple();
#endif

  fMessenger =
      new G4GenericMessenger(this, "/analysis/", "Analysis configuration");
  fMessenger->DeclareMethod("resolutionFile",
                            &MyRunAction::SetResolutionFile,
                            "Energy_keV sigma_keV data file to fit.");
  fMessenger->DeclareMethod("useResolution", &MyRunAction::SetUseResolution,
                            "Apply energy-dependent Gaussian smearing.");
}

MyRunAction::~MyRunAction()
{
  delete fMessenger;
}

void MyRunAction::SetResolutionFile(G4String fileName)
{
  std::lock_guard<std::mutex> lock(gAnalysisSettingsMutex);
  fResolutionFile = std::move(fileName);
  gResolutionFile = fResolutionFile;
}

void MyRunAction::SetUseResolution(G4bool useResolution)
{
  std::lock_guard<std::mutex> lock(gAnalysisSettingsMutex);
  fUseResolution = useResolution;
  gUseResolution = useResolution;
}

void MyRunAction::LoadResolution()
{
  if (fResolutionFile.empty())
    return;

  std::ifstream input(fResolutionFile);
  if (!input)
  {
    G4Exception("MyRunAction::LoadResolution", "Resolution001", FatalException,
                ("Cannot open resolution file: " + fResolutionFile).c_str());
  }

  std::vector<std::pair<G4double, G4double>> points;
  std::string line;
  while (std::getline(input, line))
  {
    const auto first = line.find_first_not_of(" \t\r\n");
    if (first == std::string::npos || line[first] == '#')
      continue;
    std::istringstream row(line);
    G4double energyKeV = 0.;
    G4double sigmaKeV = 0.;
    if (!(row >> energyKeV >> sigmaKeV) || !std::isfinite(energyKeV) ||
        !std::isfinite(sigmaKeV) || energyKeV <= 0. || sigmaKeV <= 0.)
    {
      G4Exception("MyRunAction::LoadResolution", "Resolution002",
                  FatalException,
                  "Resolution rows must contain positive energy_keV and "
                  "sigma_keV values.");
    }
    points.emplace_back(energyKeV / 1000., sigmaKeV);
  }
  if (points.size() < 3)
  {
    G4Exception("MyRunAction::LoadResolution", "Resolution003",
                FatalException,
                "Resolution fit requires at least three data points.");
  }

  // Fit sigma^2 = a^2 + b*E(MeV) + c*E(MeV)^2 using non-negative
  // least squares over the eight possible active coefficient sets.
  G4double best[3] = {0., 0., 0.};
  G4double bestError = std::numeric_limits<G4double>::infinity();
  for (G4int mask = 1; mask < 8; ++mask)
  {
    G4int indices[3] = {0, 0, 0};
    G4int count = 0;
    for (G4int i = 0; i < 3; ++i)
      if (mask & (1 << i))
        indices[count++] = i;

    G4double matrix[3][4] = {};
    for (const auto &[energyMeV, sigmaKeV] : points)
    {
      const G4double powers[3] = {1., energyMeV, energyMeV * energyMeV};
      const G4double value = sigmaKeV * sigmaKeV;
      for (G4int row = 0; row < count; ++row)
      {
        matrix[row][count] += powers[indices[row]] * value;
        for (G4int column = 0; column < count; ++column)
          matrix[row][column] +=
              powers[indices[row]] * powers[indices[column]];
      }
    }
    G4double coefficients[3] = {0., 0., 0.};
    if (!SolveSystem(matrix, count, coefficients))
      continue;
    G4double candidate[3] = {0., 0., 0.};
    bool nonNegative = true;
    for (G4int i = 0; i < count; ++i)
    {
      candidate[indices[i]] = coefficients[i];
      nonNegative = nonNegative && coefficients[i] >= 0.;
    }
    if (!nonNegative)
      continue;

    G4double error = 0.;
    for (const auto &[energyMeV, sigmaKeV] : points)
    {
      const G4double estimate =
          candidate[0] + candidate[1] * energyMeV +
          candidate[2] * energyMeV * energyMeV;
      const G4double residual = sigmaKeV * sigmaKeV - estimate;
      error += residual * residual;
    }
    if (error < bestError)
    {
      bestError = error;
      std::copy(candidate, candidate + 3, best);
    }
  }

  if (!std::isfinite(bestError))
  {
    G4Exception("MyRunAction::LoadResolution", "Resolution004",
                FatalException,
                "Could not fit a non-negative energy-resolution curve.");
  }
  fResolutionA = std::sqrt(best[0]);
  fResolutionB = best[1];
  fResolutionC = best[2];
  G4cout << "Fitted resolution: sigma^2 = " << best[0] << " + "
         << best[1] << "*E(MeV) + " << best[2] << "*E(MeV)^2 [keV^2]"
         << G4endl;
}

G4double MyRunAction::ResolutionSigma(G4double energyKeV) const
{
  const G4double energyMeV = energyKeV / 1000.;
  return std::sqrt(std::max(
      0., fResolutionA * fResolutionA + fResolutionB * energyMeV +
              fResolutionC * energyMeV * energyMeV));
}

void MyRunAction::BeginOfRunAction(const G4Run *run)
{
  {
    std::lock_guard<std::mutex> lock(gAnalysisSettingsMutex);
    fResolutionFile = gResolutionFile;
    fUseResolution = gUseResolution;
  }
  LoadResolution();
  const G4String generatorName = MyPrimaryGenerator::GetSelectedGeneratorName();
  std::ostringstream fileName;
  fileName << "output_" << run->GetNumberOfEventToBeProcessed() << "_"
           << generatorName << "_" << CurrentDate() << ".root";

  auto *man = G4AnalysisManager::Instance();
  if (!man->OpenFile(fileName.str()))
  {
    G4Exception("MyRunAction::BeginOfRunAction", "Output001", FatalException,
                ("Could not open output ROOT file: " + fileName.str())
                    .c_str());
  }
}

void MyRunAction::RecordNaIEvent(G4int eventId, const NaIHitCollection *hits)
{
  struct CrystalEvent
  {
    G4double energyKeV = 0.;
    G4double firstTimeNs = std::numeric_limits<G4double>::infinity();
    G4double lastTimeNs = -std::numeric_limits<G4double>::infinity();
    G4int hitCount = 0;
  };
  std::map<G4int, CrystalEvent> eventByCrystal;
  for (G4int copyNumber = 120; copyNumber <= 123; ++copyNumber)
    eventByCrystal.emplace(copyNumber, CrystalEvent{});

  if (hits)
  {
    for (G4int i = 0; i < hits->entries(); ++i)
    {
      const auto *hit = (*hits)[i];
      auto &crystal = eventByCrystal[hit->GetHitCopyNum()];
      crystal.energyKeV += hit->GetHitEDep();
      crystal.firstTimeNs =
          std::min(crystal.firstTimeNs, hit->GetGlobalTime() / ns);
      crystal.lastTimeNs =
          std::max(crystal.lastTimeNs, hit->GetGlobalTime() / ns);
      ++crystal.hitCount;
    }
  }

  auto *man = G4AnalysisManager::Instance();
  for (const auto &[copyNumber, crystal] : eventByCrystal)
  {
    const G4double firstTimeNs =
        crystal.hitCount == 0 ? 0. : crystal.firstTimeNs;
    const G4double lastTimeNs =
        crystal.hitCount == 0 ? 0. : crystal.lastTimeNs;
    const G4double durationNs =
        crystal.hitCount == 0
            ? 0.
            : std::max(0., lastTimeNs - firstTimeNs);
    G4double sigmaKeV = 0.;
    G4double smearedEnergyKeV = crystal.energyKeV;
    if (fUseResolution && crystal.energyKeV > 0.)
    {
      sigmaKeV = ResolutionSigma(crystal.energyKeV);
      smearedEnergyKeV =
          std::max(0., G4RandGauss::shoot(crystal.energyKeV, sigmaKeV));
    }

    man->FillNtupleIColumn(fEventNtupleId, 0, eventId);
    man->FillNtupleIColumn(fEventNtupleId, 1, copyNumber);
    man->FillNtupleDColumn(fEventNtupleId, 2, crystal.energyKeV);
    man->FillNtupleDColumn(fEventNtupleId, 3, firstTimeNs);
    man->FillNtupleDColumn(fEventNtupleId, 4, lastTimeNs);
    man->FillNtupleDColumn(fEventNtupleId, 5, durationNs);
    man->FillNtupleDColumn(fEventNtupleId, 6, smearedEnergyKeV);
    man->FillNtupleDColumn(fEventNtupleId, 7, sigmaKeV);
    man->FillNtupleIColumn(fEventNtupleId, 8, crystal.hitCount);
    man->AddNtupleRow(fEventNtupleId);
  }
}

void MyRunAction::EndOfRunAction(const G4Run *)
{
  auto *man = G4AnalysisManager::Instance();
  man->Write();
  man->CloseFile();
}
