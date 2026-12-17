// event.cc
//
// Event action (see event.hh).
#include "event.hh"
#include "G4HCofThisEvent.hh"
#include "G4Exception.hh"
#include "HitCollections.hh"
#include "G4SDManager.hh"

MyEventAction::MyEventAction(MyRunAction *run) : fRun(run) {}

MyEventAction::~MyEventAction() {}

// Start of event: remember the event ID.
void MyEventAction::BeginOfEventAction(const G4Event *anEvent) {
  evID = anEvent->GetEventID();

  GetPrimaryParticle(anEvent);
}

// Intended to record the primary particle (name, energy, zenith angle) of
// CRY events. The code is commented out, so this does nothing.
void MyEventAction::GetPrimaryParticle(const G4Event *event) {
#ifdef USE_CRY
  // G4PrimaryVertex *vertex = event->GetPrimaryVertex();
  // if (!vertex) {
  //   G4cerr << "No primary vertex!" << G4endl;
  //   return;
  // }

  // // Get the primary particle from the vertex (assumes one primary per
  // vertex) G4PrimaryParticle *primary = vertex->GetPrimary(); if (!primary) {
  //   G4cerr << "No primary particle!" << G4endl;
  //   return;
  // }

  // // Get particle info
  // G4int pdgCode = primary->GetPDGcode();
  // G4ParticleDefinition *particleDef =
  //     G4ParticleTable::GetParticleTable()->FindParticle(pdgCode);
  // G4String name = (particleDef ? particleDef->GetParticleName() : "Unknown");

  // Get energy
  // G4double px = primary->GetPx();
  // G4double py = primary->GetPy();
  // G4double pz = primary->GetPz();
  // G4double p = std::sqrt(px * px + py * py + pz * pz);
  // G4double mass = particleDef ? particleDef->GetPDGMass() : 0.0;
  // G4double energy = std::sqrt(p * p + mass * mass);
  // G4double cosTheta = -1.0 * pz / p;
  // G4double thetaRad = std::acos(cosTheta);
  // G4double thetaDeg = thetaRad * (180.0 / CLHEP::pi);

  // std::cout << name << " " << mass << " " << energy << " " << thetaDeg
  //           << std::endl;

  // G4AnalysisManager *man = G4AnalysisManager::Instance();
  // man->FillNtupleIColumn(2, 0, evID);
  // man->FillNtupleSColumn(2, 1, name);
  // man->FillNtupleDColumn(2, 2, energy);
  // man->FillNtupleDColumn(2, 3, thetaDeg);
  // man->AddNtupleRow(2);
  // std::cout << name << " : " << energy << " : " << thetaDeg << std::endl;
#endif
}

// End of event: hand the NaI hits to the run action, which fills NaIEvent.
// Runs after MySensitiveDetector::EndOfEvent (BranchColl, EventColl).
void MyEventAction::EndOfEventAction(const G4Event *anEvent) {
  // Look up the collection ID once per thread.
  if (fNaIHitCollectionId < 0) {
    fNaIHitCollectionId =
        G4SDManager::GetSDMpointer()->GetCollectionID(
            "SensitiveDetector/naiHitCollection");
  }
  if (fNaIHitCollectionId < 0) {
    G4Exception("MyEventAction::EndOfEventAction", "Event001",
                FatalException, "NaI hit collection was not registered.");
  }
  auto *hce = anEvent->GetHCofThisEvent();
  auto *hits =
      hce ? static_cast<const NaIHitCollection *>(
                hce->GetHC(fNaIHitCollectionId))
          : nullptr;
  if (!hits) {
    G4Exception("MyEventAction::EndOfEventAction", "Event002",
                FatalException, "NaI hit collection is missing from event.");
  }
  fRun->RecordNaIEvent(evID, hits);

  // Progress report.
  if (evID % 10000 == 0) {
    std::cout << "Event: " << evID << std::endl;
  }
  // G4AnalysisManager *man = G4AnalysisManager::Instance();
}
