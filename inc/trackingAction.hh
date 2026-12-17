// trackingAction.hh
//
// Tracking action: attaches a trackInformation to every track so decay
// chains can be followed, and (with USE_CRY) records where radioactive
// decays happen in the DecayParticle ntuple.

#ifndef TRACKINGACTION_HH
#define TRACKINGACTION_HH

#include "G4UserTrackingAction.hh"
#include "G4SystemOfUnits.hh"
#include "G4AnalysisManager.hh"
#include "G4RunManager.hh"

class trackingAction : public G4UserTrackingAction
{
public:
    trackingAction();
    virtual ~trackingAction() {};

    // Before a track is transported: creates its trackInformation if it has
    // none (primaries) and fills branch ID, branch name and decay parent.
    virtual void PreUserTrackingAction(const G4Track *);
    // After a track is transported: gives each of its secondaries a
    // trackInformation, of Decay type for radioactive-decay products and of
    // Copy type otherwise.
    virtual void PostUserTrackingAction(const G4Track *);
};

#endif
