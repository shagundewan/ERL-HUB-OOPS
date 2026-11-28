# ERL-HUB: Post-Earthquake Multi-Agency Emergency Relief Logistics Hub

CIC-211 Object-Oriented Programming Using C++ - Project Assignment (Option 2)

A menu-driven console simulation of a field relief hub: it manages supplies and a mixed
vehicle fleet, dispatches missions in order of urgency, handles failures with custom
exceptions and keeps a binary transit log.

## Build and run

Needs a C++11 (or newer) compiler.

    g++ -std=c++11 -Iinclude src/main.cpp src/Inventory.cpp src/Vehicles.cpp src/Logistics.cpp src/Persistence.cpp -o erlhub

- Windows: `erlhub.exe --demo` (scripted demo) or `erlhub.exe` (menu)
- Linux/macOS: `./erlhub --demo` or `./erlhub`
- With make: `make` then `make demo`

The menu saves to `transit_log.dat`; the demo uses `demo_log.dat` and resets it each run.

## Folder structure

    include/   header files
    src/       source files

## Requirement map

| Unit | Requirement | Where |
|---|---|---|
| I | Namespaces `ReliefOps::Logistics`, `ReliefOps::Inventory` | all headers |
| I | Function overloading: `allocateSupply` (volume / triage) | Logistics.h, Logistics.cpp |
| I | Call and return by reference | `allocateSupply`, `DistributionDepot::find` |
| I | Inline functions: `distanceKm`, `payloadKg` | Utils.h |
| I | Friend class `IncidentCommander` | Inventory.h, Vehicles.h, Logistics.cpp |
| II | `ReliefCargo`, `DistributionDepot`, `TransportVehicle` | Inventory.h, Vehicles.h |
| II | Static members and functions | `TransportVehicle`, `DistributionDepot` |
| II | Dynamic, copy constructor, assignment, destructor | `Manifest` |
| II | Operators `+=`, `-=`, `==`, `<<`, `>>` | Inventory.h, Inventory.cpp |
| III | `ReliefVehicle` to Aerial / Ground / Amphibious | Vehicles.h |
| III | Virtual base class (diamond): `AmphibiousMedicalUnit` | Vehicles.h |
| III | Containership: `GPSBeacon`, `EmergencyLifeSupportUnit` | Vehicles.h |
| III | Runtime polymorphism, virtual destructor | `compareFleetOnRoute`, `unique_ptr<ReliefVehicle>` |
| IV | Custom exceptions | Exceptions.h |
| IV | Binary `fstream`, atomic update | Persistence.cpp |
| IV | Template `PriorityDispatchQueue<T>` | PriorityDispatchQueue.h |
| IV | `vector`, `unordered_map`, `sort`, `for_each` | Logistics, queue |
| IV | Functor `UrgentMedicalFirst` | Logistics.h |
| IV | Manipulators `column`, `tableRule` | Utils.h |

## Rules used in the simulation

- Ground trucks need a clear road, boats need a flooded route, aircraft can use any route,
  and the amphibious medical unit can use clear or flooded routes.
- Fuel is checked for the round trip.
- Each supply has an emergency reserve. Only an Incident Commander can use it, and only for
  CRITICAL missions. The commander may also allow up to 10% extra load.
- Triage allocation: Critical 100%, High 75%, Routine 50% of the units requested.

## Limitations

- Distances are approximate and all data is sample data.
- Only the transit log is saved. Depot stock and fuel reset when the program restarts.
- The binary log is meant to be read on the same kind of system that wrote it.
