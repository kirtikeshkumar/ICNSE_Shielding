// trackInfo.hh
//
// User track information that follows radioactive decay chains.
//
// Every track carries a trackInformation. Each particle emitted by a
// radioactive decay starts a new "branch"; all secondaries it produces
// (showers, ionisation electrons, ...) inherit that branch. Hits can then
// be grouped by branch (e.g. "e- Bi210": deposits caused by the beta of
// Bi-210). DecayID counts how deep in the chain the branch is.
//
// Spontaneous-fission decays are not handled properly.

#ifndef TRACKINFO_HH
#define TRACKINFO_HH

#include "G4Allocator.hh"
#include "G4ParticleDefinition.hh"
#include "G4ThreeVector.hh"
#include "G4Track.hh"
#include "G4VUserTrackInformation.hh"
#include "G4VProcess.hh"

class trackInformation : public G4VUserTrackInformation
{
public:
  // How a new trackInformation is initialised.
  enum class Type
  {
    Init, // Primary track / beginning of a decay chain
    Copy, // Ordinary secondary: inherit parent information
    Decay // Daughter produced by radioactive decay
  };

  // Empty information (all IDs and times -1).
  trackInformation();
  // Information for currentTrack, derived from parentTrack according to
  // type (parentTrack may be nullptr for Type::Init).
  trackInformation(const G4Track *parentTrack, const G4Track *currentTrack,
                   Type type = Type::Copy);
  // Copy of another track's information.
  trackInformation(const trackInformation *aTrackInfo);
  virtual ~trackInformation();

  // Allocation through a thread-local G4Allocator pool (many objects are
  // created and deleted per event).
  inline void *operator new(size_t);
  inline void operator delete(void *aTrackInfo);
  trackInformation &operator=(const trackInformation &right);

  // Increase the decay depth by one.
  void incrementDecayID();
  // Declared but not implemented.
  void incrementBranchID();
  // Set BranchID to aTrack's track ID and mark the info as assigned.
  void SetBranchID(const G4Track *aTrack);
  // Set the branch name to aTrack's particle.
  void SetBranch(const G4Track *aTrack);
  // Set the decay parent to aTrack's particle.
  void SetDecayParent(const G4Track *aTrack);
  // Print all fields to G4cout.
  void Print();

  int GetDecayID();
  int GetBranchID();
  int GetParentBranchID();
  double GetDecayTime();      // ms
  double GetTimeFromDecay();  // ns
  double GetOrigDecayTime();  // s
  const G4ParticleDefinition *GetDecayParent() const;
  //   double GetTrackEndTime();
  const G4ParticleDefinition *GetBranch();
  bool GetAssignmentFlag();

  void UpdateTrackEndTime(double TET);

private:
  // following are to be shared to all daughters
  int DecayID;                                 // Depth in the decay chain (-1: no decay yet)
  int BranchID;                                // Track ID of the particle that started the branch
  int ParentBranchID;                          // BranchID of the parent decay
  double origDecayTime;                        // Time of the first decay in the chain (s)
  double DecayTime;                            // Accumulated time of the latest decay (ms)
  double timeFromDecay;                        // Time since the latest decay (ns)
  const G4ParticleDefinition *DecayParent;     // The decaying nucleus
  const G4ParticleDefinition *origDecayParent; // The first decaying nucleus
  double trackEndTime;                         // End time of track (unused)
  G4String creatorProcess;                     // Process that created the branch
  bool AssignmentFlag;                         // Set once branch/parent IDs are assigned
  const G4ParticleDefinition *BranchName;      // Particle that started the branch
};

// Thread-local memory pool for trackInformation objects.
extern G4ThreadLocal G4Allocator<trackInformation> *aTrackInformationAllocator;

inline void *trackInformation::operator new(size_t)
{
  if (!aTrackInformationAllocator)
    aTrackInformationAllocator = new G4Allocator<trackInformation>;
  return (void *)aTrackInformationAllocator->MallocSingle();
}

inline void trackInformation::operator delete(void *aTrackInfo)
{
  aTrackInformationAllocator->FreeSingle((trackInformation *)aTrackInfo);
}

#endif
