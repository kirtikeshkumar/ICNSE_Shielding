// HitCollections.hh
//
// Hits-collection types used by the sensitive detector and the event action.
// Both are collections of shielding_Hit; separate names keep the NaI and
// (currently unused) HPGe code paths readable.
//
// Original: 2025-06-03, rsehgal
#ifndef HitCollections_hh
#define HitCollections_hh

#include "G4THitsCollection.hh"
#include "shielding_Hit.hh"

// Hits recorded in the NaI(Tl) crystals ("naiHitCollection").
using NaIHitCollection = G4THitsCollection<shielding_Hit>;
// Hits in an HPGe crystal. No Ge volume exists in the current geometry.
using GeHitCollection = G4THitsCollection<shielding_Hit>;

#endif
