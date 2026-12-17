// detector.cc
//
// Sensitive detector of the NaI(Tl) crystals (see detector.hh).
#include "detector.hh"
#include "G4SystemOfUnits.hh"
#include <cmath>
#include <map>
#include <vector>

// Registers the single hits collection "naiHitCollection".
MySensitiveDetector::MySensitiveDetector(G4String name)
    : G4VSensitiveDetector(name), fNaIHitCollectionId(-1),
      fNaiHitCollection(nullptr)
{
  collectionName.insert("naiHitCollection");
}

MySensitiveDetector::~MySensitiveDetector() = default;

// Start of event: new, empty hits collection owned by the event.
void MySensitiveDetector::Initialize(G4HCofThisEvent *hce)
{
  fNaiHitCollection =
      new NaIHitCollection(SensitiveDetectorName, collectionName[0]);
  fNaIHitCollectionId = GetCollectionID(0);
  hce->AddHitsCollection(fNaIHitCollectionId, fNaiHitCollection);
}

// One call per step inside a sensitive volume. Creates a hit carrying the
// deposited energy (keV), copy number, decay-chain information and global
// time, and stores it in the NaI collection.
G4bool MySensitiveDetector::ProcessHits(G4Step *step,
                                        G4TouchableHistory *)
{
  auto *track = step->GetTrack();
  auto *postStep = step->GetPostStepPoint();
  const auto *touchable = postStep->GetTouchable();
  auto *physicalVolume = touchable->GetVolume();
  const G4int copyNo = postStep->GetTouchableHandle()->GetCopyNumber();
  G4double energyKeV = step->GetTotalEnergyDeposit() / keV;

  // Ignore steps that deposit (almost) nothing.
  if (energyKeV <= 0.00001)
    return true;

  // HPGe dead-layer weighting: deposits beyond r = 4.19 cm or z = 3.94 cm
  // (local coordinates) are suppressed by a steep sigmoid. There is no Ge
  // volume in the current geometry, so this block never runs.
  if (postStep->GetMaterial()->GetName() == "Ge")
  {
    const G4ThreeVector local =
        touchable->GetHistory()->GetTopTransform().TransformPoint(
            postStep->GetPosition());
    const G4double radius =
        std::sqrt(std::pow(local.x() / cm, 2) + std::pow(local.y() / cm, 2));
    const G4double z = local.z() / cm;
    const G4double radialProbability =
        1. - 1. / (1. + std::exp(-700. * (radius - 4.19)));
    const G4double axialProbability =
        z > 0. ? 1. - 1. / (1. + std::exp(-700. * (z - 3.94))) : 1.;
    energyKeV *= radialProbability * axialProbability;
  }

  // Decay-chain information of the depositing track. Tracks without it
  // (should not happen) fall back to track ID / parent ID / global time.
  auto *hit = new shielding_Hit;
  auto *info =
      static_cast<trackInformation *>(track->GetUserInformation());
  const G4String branch =
      info && info->GetBranch()
          ? info->GetBranch()->GetParticleName()
          : "Primary";
  const G4String parent =
      info && info->GetDecayParent()
          ? info->GetDecayParent()->GetParticleName()
          : "Primary";
  const G4double globalTimeNs = postStep->GetGlobalTime() / ns;
  hit->Set(energyKeV, copyNo,
           info ? info->GetBranchID() : track->GetTrackID(),
           info ? info->GetParentBranchID() : track->GetParentID(),
           info ? info->GetTimeFromDecay() : globalTimeNs,
           info ? info->GetDecayTime() : 0.,
           info ? info->GetOrigDecayTime() : 0., parent, branch);
  // Global time is used for the timing columns of NaIEvent.
  hit->SetGlobalTime(globalTimeNs);

  // Store the hit in the collection of its detector type.
  const G4String volumeName =
      physicalVolume->GetLogicalVolume()->GetName();
  if (volumeName == "logicNaI")
    fNaiHitCollection->insert(hit);
  else if (volumeName == "logicHPGe" && fGeHitCollection)
    fGeHitCollection->insert(hit);
  else
    delete hit;
  return true;
}

// End of event: aggregate the hits and fill two ntuples.
//   EventColl  (ntuple 1): one row per crystal with a deposit.
//   BranchColl (ntuple 0): one row per crystal and decay branch, where a
//                          branch is "<branch particle> <decay parent>".
// The times stored for a branch are those of its last hit.
void MySensitiveDetector::EndOfEvent(G4HCofThisEvent *)
{
  auto *man = G4AnalysisManager::Instance();
  std::map<G4int, G4double> energyByCrystal;
  std::map<G4int, G4int> primaryHitsByCrystal;
  std::map<G4int, std::map<G4String, G4double>> energyByBranch;
  std::map<G4int, std::map<G4String, std::vector<G4double>>> timesByBranch;
  std::map<G4int, std::map<G4String, G4String>> parentByBranch;

  // Sum energy per crystal and per (crystal, branch).
  for (G4int i = 0; i < fNaiHitCollection->entries(); ++i)
  {
    auto *hit = (*fNaiHitCollection)[i];
    const G4int copy = hit->GetHitCopyNum();
    const G4String branch =
        hit->GetHitBranchName() + " " + hit->GetDecayParticle();
    energyByCrystal[copy] += hit->GetHitEDep();
    energyByBranch[copy][branch] += hit->GetHitEDep();
    timesByBranch[copy][branch] = {hit->GetHitTime(), hit->GetDecayTime(),
                                   hit->GetOrigDecayTime()};
    parentByBranch[copy][branch] = hit->GetDecayParticle();
    if (hit->isHitPrimary())
      ++primaryHitsByCrystal[copy];
  }

  // EventColl: EvNo, Copy, DetectorMat, EnergyDep (keV), NumHitPrimary.
  const G4int eventId =
      G4RunManager::GetRunManager()->GetCurrentEvent()->GetEventID();
  for (const auto &[copy, energy] : energyByCrystal)
  {
    man->FillNtupleIColumn(1, 0, eventId);
    man->FillNtupleIColumn(1, 1, copy);
    man->FillNtupleSColumn(1, 2, "NaI");
    man->FillNtupleDColumn(1, 3, energy);
    man->FillNtupleIColumn(1, 4, primaryHitsByCrystal[copy]);
    man->AddNtupleRow(1);
  }

  // BranchColl: EvNo, Copy, DetectorMat, EnergyDep (keV), Branch,
  // EDepTime (ns), DecayTime (ms), OrigDecayTime (s), OrigDecayParticle.
  for (const auto &[copy, branches] : energyByBranch)
  {
    for (const auto &[branch, energy] : branches)
    {
      man->FillNtupleIColumn(0, 0, eventId);
      man->FillNtupleIColumn(0, 1, copy);
      man->FillNtupleSColumn(0, 2, "NaI");
      man->FillNtupleDColumn(0, 3, energy);
      man->FillNtupleSColumn(0, 4, branch);
      man->FillNtupleDColumn(0, 5, timesByBranch[copy][branch][0]);
      man->FillNtupleDColumn(0, 6, timesByBranch[copy][branch][1]);
      man->FillNtupleDColumn(0, 7, timesByBranch[copy][branch][2]);
      man->FillNtupleSColumn(0, 8, parentByBranch[copy][branch]);
      man->AddNtupleRow(0);
    }
  }
}
