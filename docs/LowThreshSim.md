# LowThreshSim — Code Documentation

This document describes the `LowThreshSim` branch of ICNSE_Shielding: a Geant4
simulation of four NaI(Tl) crystals inside a lead/copper/borated-polyethylene
pit, built to study low-threshold backgrounds (cosmic muons, Pb-210 in the
lead, K-40 inside the NaI, calibration pucks and external gammas).

Contents

1. [Building and running](#1-building-and-running)
2. [Function of each file](#2-function-of-each-file)
3. [Flow of control during an event](#3-flow-of-control-during-an-event)
4. [How data is saved, and from where](#4-how-data-is-saved-and-from-where)
5. [How the generator options are handled](#5-how-the-generator-options-are-handled)
6. [Other options](#6-other-options)
7. [Known caveats](#7-known-caveats)

---

## 1. Building and running

```bash
mkdir build && cd build
cmake .. -DUSE_CRY=ON -DUSE_MT=OFF
make -j
```

CMake copies every `mac/*.mac`, `mac/*.sh` and `dat/*.txt` file into the build
directory, so macros are run from there:

```bash
./sim                 # interactive: opens the UI and executes vis.mac
./sim run.mac         # batch: executes the given macro
```

`sim` with one argument runs that macro in batch mode. With more than two
arguments it calls `MyDetectorConstruction(argv[2], argv[3])`, a leftover of
the shielding-scan version: both arguments are ignored by the current geometry
(see [caveats](#7-known-caveats)).

---

## 2. Function of each file

### Top level

| File | Function |
|---|---|
| `sim.cc` | `main()`. Creates `G4RunManager` (or `G4MTRunManager` with `USE_MT`), the detector construction, the physics list (Geant4's reference `Shielding` list plus `G4RadioactiveDecayPhysics`) and `MyActionInitialization`. Starts the interactive UI with `vis.mac` when run with no argument, otherwise runs the macro given as `argv[1]`. |
| `CMakeLists.txt` | Build definition. Options `USE_MT` (default OFF) and `USE_CRY` (default ON). With CRY it hard-codes `CRY_PATH=/home/kirtikesh/Softwares/cry_v1.7`, defines `USE_CRY`, `CRY_PATH`, `CRY_DATA_PATH` and links `libCRY.a`. Copies macros, shell scripts and `dat/*.txt` to the build directory. |
| `BranchColl.C` | ROOT macro (post-processing). Reads the `BranchColl` tree of `output_KInternalDecay.root`, sums per event and per crystal only the deposits from `e+`, `e-` and `gamma` branches, and writes the tree `EventColl(Event, Copy, Energy)` to `EventCollectedEdep_InternalKDecay.root`. File names are hard-coded. |
| `EventColl.C` | ROOT macro (post-processing). Reads that `EventColl` tree, smears each energy with a piecewise-quadratic resolution, and fills `hE1` (crystal 120), `hEO` (the other crystals) and the 2-D coincidence `hE1EO`. Writes `EventColl_Smeared_K.root`. |
| `ReadRoot.py` | PyROOT helpers: `read_tree` turns a `TTree` into Python lists, and `read_file(fname, ftree)` reads one named tree. (A first `read_file(fname)` is defined too but is overwritten by the second definition.) |
| `.gitignore` | Ignores `build/`, `build*/`, `outputs` and `.cache/`. |
| `.vscode/`, `.cache/clangd/` | Editor settings and clangd index files; not used by the build. |

### `inc/` and `src/` — simulation classes

| Files | Class | Function |
|---|---|---|
| `construction.hh/.cc` | `MyDetectorConstruction` | Defines materials (`DefineMaterials`) and builds the geometry (`Construct` → `ConstructDetectorSetup`). Attaches the sensitive detector to the NaI crystals in `ConstructSDandField`. Exposes `GetNaIPhysical()`, used by the K-40 generator. |
| `detector.hh/.cc` | `MySensitiveDetector` | The sensitive detector `"SensitiveDetector"` with the hits collection `naiHitCollection`. `ProcessHits` builds one `shielding_Hit` per energy-depositing step; `EndOfEvent` fills the `BranchColl` and `EventColl` ntuples. |
| `shielding_Hit.hh/.cc` | `shielding_Hit` | One hit: deposited energy (keV), copy number, branch ID and name, parent branch ID, times (time since latest decay, decay time, original decay time, global time) and decay parent name. |
| `HitCollections.hh` | — | Type aliases `NaIHitCollection` and `GeHitCollection` = `G4THitsCollection<shielding_Hit>`. |
| `generator.hh/.cc` | `MyPrimaryGenerator` | Primary generator with five modes: particle gun, CRY cosmics, three radioactive-decay sources and an external gamma spectrum. Owns the `/generator/` messenger. See [§5](#5-how-the-generator-options-are-handled). |
| `action.hh/.cc` | `MyActionInitialization` | `Build()` (sequential run or each worker thread) registers the generator, `MyRunAction`, `MyEventAction` and `trackingAction`. `BuildForMaster()` (MT master) registers only `MyRunAction`. The stepping action is commented out. |
| `run.hh/.cc` | `MyRunAction` | Creates all ntuples, opens and closes the ROOT file, owns the `/analysis/` messenger, fits the energy resolution and writes the per-crystal `NaIEvent` summary (`RecordNaIEvent`). |
| `event.hh/.cc` | `MyEventAction` | At begin of event it stores the event ID. At end of event it fetches the `naiHitCollection` and passes it to `MyRunAction::RecordNaIEvent`. Prints progress every 10 000 events. `GetPrimaryParticle` is entirely commented out. |
| `trackingAction.hh/.cc` | `trackingAction` | Attaches a `trackInformation` object to every track. Before tracking it creates one for primaries and fills in branch ID, branch name and decay parent if missing. After tracking it gives each secondary a `Decay`-type info (if created by `RadioactiveDecay`/`Radioactivation`) or a `Copy`-type info. With `USE_CRY` it also fills the `DecayParticle` ntuple for every radioactive decay. |
| `trackInfo.hh/.cc` | `trackInformation` | User track information that follows decay chains: `DecayID` (depth in the chain), `BranchID`/`ParentBranchID`, `DecayTime` (ms, accumulated along the chain), `origDecayTime` (s, first decay), `timeFromDecay` (ns since the latest decay), `DecayParent` and `BranchName`. Uses a thread-local `G4Allocator`. |
| `stepping.hh/.cc` | `MySteppingAction` | Present but **not registered**; its body is commented out. |
| `physics.hh/.cc` | `MyPhysicsList` | Alternative modular list (Livermore EM, decay, radioactive decay, ions). **Not used**: `sim.cc` uses `Shielding`. |
| `MyShielding.hh/.cc` | `MyShielding` | `Shielding` with 0.1 mm production cuts for γ/e⁻/e⁺. **Not used** (commented out in `sim.cc`). |

### `mac/` — macros and scripts

| File | Function |
|---|---|
| `vis.mac` | OpenGL visualisation: draws the geometry, smooth trajectories, scale, axes and event ID, and accumulates events. Run automatically in interactive mode. |
| `run.mac` | Default batch macro: 100 000 events of 1 MeV gammas from the particle gun. Comments list every `/generator/` and `/analysis/` option. |
| `run.muon.mac` | 100 000 CRY events using `cry_input.txt`. |
| `run.muon.mt.mac` | As above with 5 threads and 500 000 events (needs `USE_MT=ON`). |
| `run_Decay.mac` | 100 000 Pb-210 decays in the lead. Sets `/process/had/rdm/thresholdForVeryLongDecayTime 1.0e+10 year` so long-lived nuclides are allowed to decay. |
| `run.template.mac`, `run.template_mt.mac` | Templates with `PARTICLE`, `ENERGY`, `NUMOFEVENTS` (`NUMOFTHREADS`) placeholders for the scan scripts. |
| `run.sh`, `run_energy.sh` | Energy scans: substitute the template with `sed`, run `./sim run.mac`, then `hadd` the output into `../outputs/...`. They still look for `output0*.root`, the old output name (see [caveats](#7-known-caveats)). |
| `det.mac`, `scandet.mac` | Loop over `/detector/nCols`. Legacy: that command no longer exists. |
| `plot_energy_deposition.C` | ROOT macro (not copied by CMake, which copies only `.mac`/`.sh`): reads the `NaIEvent` tree and draws, per crystal 120–123, raw and smeared energy spectra on a full range and a low-energy range. Saves `<prefix>.root`, `<prefix>_full.png` and `<prefix>_low_energy.png`. Run with `root -l 'plot_energy_deposition.C("output_....root","prefix")'`. |

### `dat/` — data files

| File | Function |
|---|---|
| `cry_input.txt` | CRY setup: muons only, latitude 21.3°, altitude 0 m, date 4-6-2026, `subboxLength 0.7` (m). Copied to the build directory. |
| `eff.dat`, `normalized_hist.dat`, `BC408_emission.csv` | Data from earlier studies (efficiency table, normalised histogram, BC408 emission spectrum). Not read by the current code, and not copied by CMake (only `*.txt` is). |

---

## 3. Flow of control during an event

### Set-up (once)

1. `main()` creates the run manager, `MyDetectorConstruction` (materials are
   defined in the constructor), the `Shielding` + radioactive-decay physics
   list and `MyActionInitialization`.
2. `MyActionInitialization::Build()` creates, per thread:
   `MyPrimaryGenerator` (registers `/generator/…`), `MyRunAction` (creates the
   ntuples, registers `/analysis/…`), `MyEventAction` and `trackingAction`.
   In MT mode the master gets only its own `MyRunAction`.
3. `/run/initialize` → `Construct()` builds the world and the setup, then
   `ConstructSDandField()` creates `MySensitiveDetector("SensitiveDetector")`
   and attaches it to `logicNaI`.
4. `/run/beamOn N` → `MyRunAction::BeginOfRunAction`:
   copies the shared `/analysis/` settings, fits the resolution file if one is
   set, builds the file name from the generator name and opens the ROOT file.

### Per event

```
G4RunManager::BeamOn
 └─ for each event
    ├─ MyPrimaryGenerator::GeneratePrimaries(event)
    │    copy shared /generator/ settings → choose mode → place primary vertex(es)
    ├─ MyEventAction::BeginOfEventAction          store evID
    ├─ MySensitiveDetector::Initialize            new naiHitCollection, add to HCE
    ├─ tracking loop (stack of tracks)
    │    ├─ trackingAction::PreUserTrackingAction
    │    │     attach/complete trackInformation (Init for primaries)
    │    ├─ stepping … for each step inside logicNaI:
    │    │     MySensitiveDetector::ProcessHits
    │    │       skip if Edep ≤ 1e-5 keV
    │    │       build shielding_Hit from step + trackInformation
    │    │       insert in naiHitCollection
    │    └─ trackingAction::PostUserTrackingAction
    │          give every secondary a trackInformation
    │          (Decay type for radioactive-decay products → new branch;
    │           Copy type otherwise → inherits branch)
    │          [USE_CRY] fill DecayParticle ntuple for each decay product
    ├─ MySensitiveDetector::EndOfEvent            fill BranchColl and EventColl
    └─ MyEventAction::EndOfEventAction
         get naiHitCollection → MyRunAction::RecordNaIEvent → fill NaIEvent
         print "Event: N" every 10 000 events
```

### End of run

`MyRunAction::EndOfRunAction` calls `Write()` and `CloseFile()` on the
analysis manager. In MT mode the worker ntuples are merged into the master's
file (`SetNtupleMerging(true)`).

### Decay-chain bookkeeping

`trackInformation` is what lets the hits be split by decay branch:

- A primary gets `Type::Init`: `BranchID` = its track ID, `ParentBranchID` = 0,
  no decay parent. In `PreUserTrackingAction` its `BranchName` and
  `DecayParent` are set to the primary's own particle (e.g. `Pb210`).
- A product of a radioactive decay gets `Type::Decay`: a new branch
  (`BranchID` = its own track ID, `ParentBranchID` = parent's branch,
  `DecayID` + 1), `DecayParent` = the nucleus that decayed, `BranchName` = its
  own particle, `DecayTime` accumulated in ms, `origDecayTime` = time of the
  first decay in s, `timeFromDecay` reset to the track's local time in ns.
- Any other secondary gets `Type::Copy`: it inherits the branch of its parent
  and adds the elapsed local time to `timeFromDecay`.

So all deposits caused by, say, the β⁻ of Bi-210 and its showers carry the
branch name `e-` and the decay parent `Bi210`.

---

## 4. How data is saved, and from where

### Output file

- Written by `G4AnalysisManager` (ROOT format) in **the current working
  directory** — normally the build directory.
- Opened in `MyRunAction::BeginOfRunAction`, closed in `EndOfRunAction`.
  One file per `/run/beamOn`.
- Name: `output_<NumberOfEvents>_<Generator>_<YYYYMMDD>.root`, e.g.
  `output_500000_CRY_20261217.root`. `<Generator>` comes from
  `MyPrimaryGenerator::GetSelectedGeneratorName()`: `ParticleGun`, `CRY`,
  `LeadDecay`, `NaIK40`, `PuckDecay` or `ExternalGamma`. Two runs with the same
  generator, event count and date overwrite each other.

### Ntuples (trees)

Ntuple IDs follow creation order in the `MyRunAction` constructor.

| ID | Tree | Filled from | Granularity | Columns |
|---|---|---|---|---|
| 0 | `BranchColl` | `MySensitiveDetector::EndOfEvent` | one row per (event, crystal, branch) with a deposit | `EvNo`, `Copy`, `DetectorMat` (`"NaI"`), `EnergyDep` (keV, summed over the branch), `Branch` (`"<branch particle> <decay parent>"`, e.g. `"e- Bi210"`), `EDepTime` (ns since the latest decay), `DecayTime` (ms), `OrigDecayTime` (s), `OrigDecayParticle` (decay parent) |
| 1 | `EventColl` | `MySensitiveDetector::EndOfEvent` | one row per (event, crystal) with a deposit | `EvNo`, `Copy`, `DetectorMat`, `EnergyDep` (keV), `NumHitPrimary` |
| 2 | `NaIEvent` | `MyEventAction::EndOfEventAction` → `MyRunAction::RecordNaIEvent` | **four rows per event**, one per crystal 120–123, including crystals with no deposit | `EventID`, `CrystalCopyNumber`, `EnergyDeposit_keV`, `FirstDepositTime_ns`, `LastDepositTime_ns`, `DepositDuration_ns` (global times; 0 if no hit), `SmearedEnergy_keV`, `ResolutionSigma_keV`, `HitCount` |
| 3 | `DecayParticle` | `trackingAction::PostUserTrackingAction` (only built with `USE_CRY`) | one row per radioactive-decay product | `EvNo`, `ParticleName` (the decaying track's particle), `locX`, `locY`, `locZ` (mm, where it decayed) |

### What goes into a hit

`MySensitiveDetector::ProcessHits` is called for every step in a volume
carrying the sensitive detector (only `logicNaI`). It:

1. Takes `GetTotalEnergyDeposit()` in keV and drops steps below 1e-5 keV.
2. (A Ge dead-layer weighting is applied if the material is `Ge`; there is no
   Ge volume in this geometry, so this never runs.)
3. Reads the track's `trackInformation` and stores branch ID, parent branch,
   time since decay, decay times, decay parent and branch name; for a track
   with no info it falls back to track ID / parent ID / global time.
4. Stores the post-step global time (ns) separately for `NaIEvent` timing.
5. Inserts the hit into `naiHitCollection` if the logical volume is
   `logicNaI`; otherwise the hit is deleted.

### Energy resolution (NaIEvent only)

`RecordNaIEvent` smears the summed energy of each crystal with a Gaussian of

σ² = a² + b·E + c·E²  (σ in keV, E in MeV)

- Defaults: a = 0.5 keV, b = 100 keV²/MeV, c = 700 keV²/MeV².
- With `/analysis/resolutionFile`, the file (`energy_keV sigma_keV` per line,
  `#` comments allowed, ≥ 3 rows) is fitted at the start of each run by a
  non-negative least-squares fit of σ² on {1, E, E²}, and the fitted
  coefficients are printed.
- Negative smeared energies are clipped to 0. With
  `/analysis/useResolution false`, `SmearedEnergy_keV` equals the raw energy
  and `ResolutionSigma_keV` is 0.

`BranchColl` and `EventColl` are not smeared; `EventColl.C` applies its own
resolution in post-processing.

---

## 5. How the generator options are handled

### Commands

All commands live under `/generator/` and are declared in the
`MyPrimaryGenerator` constructor with a `G4GenericMessenger`. Use them
**after** `/run/initialize` (the generator, and its messenger, are created when
the run manager initialises).

| Command | Argument | Default | Used by |
|---|---|---|---|
| `/generator/type` | `gun`, `cry`, `decay`, `externalGamma` (case-insensitive) | `gun` | all |
| `/generator/decaySource` | `lead`, `naiK40`, `puck` (case-insensitive) | `lead` | `decay` |
| `/generator/puckPosition` | x y z in mm (no unit; e.g. `0 0 50`) | (0,0,0) | `decay`/`puck` |
| `/generator/puckRadius` | value [cm] | 1 cm | `decay`/`puck` |
| `/generator/puckHalfHeight` | value [cm] | 0.5 cm | `decay`/`puck` |
| `/generator/puckZ` | atomic number | 27 | `decay`/`puck` |
| `/generator/puckA` | mass number | 60 | `decay`/`puck` |
| `/generator/spectrumFile` | path | none | `externalGamma` |
| `/generator/cryInputFile` | path (only with `USE_CRY`) | none | `cry` |

Invalid values (unknown type or source, non-positive Z/A/radius/half-height)
raise a fatal `G4Exception`.

### Shared settings

Every setter does two things under a mutex:

1. stores the value in the generator object, and
2. stores it in a file-static `GeneratorSettings gGeneratorSettings` and, for
   `type`/`decaySource`, updates the static generator name used for the
   output file name.

At the start of each `GeneratePrimaries` the generator copies
`gGeneratorSettings` back into its members. This keeps all worker threads in
MT mode (each with its own `MyPrimaryGenerator`) on the same configuration,
and lets the master's run action read the selected generator name.

Files are loaded lazily: the spectrum on the first `externalGamma` event and
CRY on the first `cry` event. Changing `spectrumFile` or `cryInputFile`
clears the cached copy so it is reloaded on the next event.

### The modes

**`gun`** — `G4ParticleGun` with the standard `/gun/` commands. The
constructor sets 1 MeV gammas; position and direction are the gun defaults
(origin, +x) unless `/gun/position` and `/gun/direction` are given.

**`cry`** (needs `USE_CRY`) — on first use `LoadCRY()` reads the
`cryInputFile`, drops empty and `#` lines, joins the rest into one setup string
and creates `CRYSetup`/`CRYGenerator` with Geant4's random engine. Each event
calls `genEvent`; every CRY particle becomes one primary with CRY's PDG ID,
direction (u, v, w), kinetic energy (MeV) and time (s). CRY's own position is
**not** used: each particle starts at a random point on the plane
z = 33 cm, |x| ≤ 26 cm, |y| ≤ 36 cm (52 × 72 cm, just above the lead lid).
Without `USE_CRY` the `cry` type aborts with `CRY003`.

**`decay`** — one radioactive ion at rest (0 keV, charge 0, random direction),
left to decay by `G4RadioactiveDecayPhysics`:

| `decaySource` | Ion | Where |
|---|---|---|
| `lead` | Pb-210 (Z=82, A=210) | Uniform in material `Pb` by rejection sampling: points in the box \|x\|≤25, \|y\|≤35, \|z\|≤22.5 cm are kept if the navigator finds a `Pb` volume there (up to 100 000 tries). This box covers the lead pit only; the lead lid at z = 27.5–32.5 cm is outside it. |
| `naiK40` | K-40 (Z=19, A=40) | A random NaI crystal, then uniform in its cylinder (radius and half-height read from its `G4Tubs`). |
| `puck` | Z = `puckZ`, A = `puckA` (default Co-60) | Uniform in a cylinder (axis z) of `puckRadius`, `puckHalfHeight` at `puckPosition`. |

Use `run_Decay.mac`'s `/process/had/rdm/thresholdForVeryLongDecayTime` line
with these sources, otherwise Geant4 may skip long-lived decays.

**`externalGamma`** — gammas from a spectrum file of `energy_keV weight` rows
(`#` comments allowed; zero-weight rows skipped; negative weights or
non-positive energies are fatal). Energies are drawn from the cumulative
weights, so only the listed energies are produced (no interpolation). Each
gamma starts on the surface of a 52 × 72 × 66 cm box centred on the origin
(face chosen by area) and points inward, with cos θ to the inward normal
drawn uniformly (isotropic over the inward hemisphere). Note that an
isotropic external field crossing a surface has cos θ distributed as √u, so
this source gives somewhat too many grazing angles for that case.

---

## 6. Other options

### Build-time (CMake)

| Option | Default | Effect |
|---|---|---|
| `USE_MT` | OFF | Use `G4MTRunManager`; enables ntuple merging. Requires a multithreaded Geant4. Set threads with `/run/numberOfThreads N` before `/run/initialize`. |
| `USE_CRY` | ON | Compile the CRY generator, the `/generator/cryInputFile` command and the `DecayParticle` ntuple. Edit `CRY_PATH` in `CMakeLists.txt` for your machine. |

### Run-time (macro)

| Command | Default | Effect |
|---|---|---|
| `/analysis/resolutionFile <path>` | none (built-in coefficients) | Fit σ(E) from a data file at the start of each run. |
| `/analysis/useResolution <bool>` | true | Turn smearing in `NaIEvent` on or off. |
| `/gun/particle`, `/gun/energy`, `/gun/position`, `/gun/direction`, … | gamma, 1 MeV | Standard Geant4 gun commands (mode `gun`). |
| `/process/had/rdm/thresholdForVeryLongDecayTime` | Geant4 default | Allow decay of long-lived nuclides (needed for Pb-210, K-40). |
| `/run/numberOfThreads`, `/run/beamOn`, `/vis/...`, `/control/...` | — | Standard Geant4 commands. |

### Geometry (fixed in code)

- World: 20 m air cube.
- Four NaI crystals (radius 3.75 cm, half-height 3.75 cm), copy numbers
  **120–123**, at (0,−4,0), (0,4,0), (7,0,0), (−7,0,0) cm relative to the
  set-up point (0, −10, −13.4) cm. Each sits in a 1.5 mm aluminium can,
  copy numbers 140–143.
- Lead pit: 50 × 70 × 45 cm outer, 25 × 50 × 40 cm cavity (cavity shifted
  +2.5 cm in z so the pit is open at the top).
- 0.5 mm copper lining inside the cavity (open at the top).
- Lids: 5 cm borated polyethylene (centre z = 25 cm), then 5 cm lead
  (centre z = 30 cm).
- Materials defined but unused here: HDPE, steel, Ge, vinyltoluene with
  scintillation properties, a mirror optical surface.

The geometry has no messenger; change dimensions in
`MyDetectorConstruction::ConstructDetectorSetup`.

---

## 7. Known caveats

- `NumHitPrimary` in `EventColl` is not reliable: the hit `Set()` overload used
  by `ProcessHits` does not set the parent ID that `isHitPrimary()` reads.
- In `BranchColl`, `EDepTime`/`DecayTime`/`OrigDecayTime` are taken from the
  **last** hit of each branch, not the first.
- `sim` with exactly two arguments reads `argv[3]`, which is out of range;
  use one argument (the macro) or none.
- `run.sh`/`run_energy.sh` expect `output0*.root`, but files are now named
  `output_<N>_<Generator>_<date>.root`; `run.sh` also substitutes
  `NUMOFTHREADS` into the sequential template. `det.mac`/`scandet.mac` use a
  `/detector/nCols` command that no longer exists.
- `run.mac` refers to `../dat/gamma_spectrum.dat` and `../dat/resolution.dat`,
  which are not in the repository.
- In MT mode the output file name is built on the master from the shared
  generator name, which worker threads set when they execute the broadcast
  `/generator/` commands; if a file is named with the wrong generator, check
  the order of commands in the macro.
- `MySteppingAction`, `MyPhysicsList` and `MyShielding` are compiled but not
  used; `GetNaISD()`/`GetGeSD()` return pointers that are never set.
