// Logistics.h - missions, supply allocation, commander and dispatch hub
#ifndef RELIEF_LOGISTICS_H
#define RELIEF_LOGISTICS_H

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "Inventory.h"
#include "Persistence.h"
#include "PriorityDispatchQueue.h"
#include "Vehicles.h"

namespace ReliefOps {
namespace Logistics {

struct Mission {
    int number;
    std::string vehicleId;
    Route route;
    Inventory::TriagePriority priority;
    Inventory::Manifest manifest;
};

// Unit IV: functor - urgent medical needs are served first
struct UrgentMedicalFirst {
    static bool carriesMedicine(const Mission& m);
    bool operator()(const Mission& a, const Mission& b) const;
};

// Unit I: overloaded allocation routines (same name, different parameters).
// Both add a cargo line to 'manifest' (passed by reference) and return it.

// 1) Volume-based: as many units as fit into the given volume
Inventory::Manifest& allocateSupply(const Inventory::DistributionDepot& depot,
                                    const std::string& item, double maxVolumeM3,
                                    Inventory::Manifest& manifest);

// 2) Triage-based: Critical gets all requested units, High 75%, Routine 50%
Inventory::Manifest& allocateSupply(const Inventory::DistributionDepot& depot,
                                    const std::string& item, int requestedUnits,
                                    Inventory::TriagePriority priority,
                                    Inventory::Manifest& manifest);

// Unit I: friend of DistributionDepot and TransportVehicle
class IncidentCommander {
public:
    explicit IncidentCommander(const std::string& name) : name_(name) {}
    const std::string& name() const { return name_; }

    // Releases just enough of the private reserve to issue 'unitsNeeded'
    void releaseReserve(Inventory::DistributionDepot& depot, const std::string& item,
                        int unitsNeeded) const;

    // Allows up to 10% extra load by writing the private manifest directly
    void forceLoad(TransportVehicle& vehicle, const Inventory::Manifest& manifest) const;

private:
    std::string name_;
};

class ReliefHub {
public:
    ReliefHub(const std::string& logFile);

    Inventory::DistributionDepot& depot() { return depot_; }

    void addVehicle(std::unique_ptr<ReliefVehicle> vehicle);
    ReliefVehicle& vehicle(const std::string& id);
    void addRoute(const Route& route) { routes_.push_back(route); }
    const std::vector<Route>& routes() const { return routes_; }

    int queueMission(const std::string& vehicleId, const Route& route,
                     Inventory::TriagePriority priority, const Inventory::Manifest& manifest);
    bool hasPending() const { return !queue_.empty(); }

    // Dispatches the most urgent mission. If a check fails, an exception is
    // thrown, nothing is changed and the mission stays in the queue.
    // A non-null commander applies the critical triage override.
    void dispatchNext(std::ostream& os, const IncidentCommander* commander = nullptr);
    void cancelNext(std::ostream& os);

    void printFleet(std::ostream& os) const;
    void printRoutes(std::ostream& os) const;
    void printQueue(std::ostream& os) const;
    void printHistory(std::ostream& os) const;
    void printAnalytics(std::ostream& os) const;
    void compareFleetOnRoute(const Route& route, std::ostream& os) const;
    void refuelAll();

private:
    Inventory::DistributionDepot depot_;
    std::vector<std::unique_ptr<ReliefVehicle> > fleet_;
    std::unordered_map<std::string, ReliefVehicle*> fleetIndex_;
    std::vector<Route> routes_;
    PriorityDispatchQueue<Mission, UrgentMedicalFirst> queue_;
    Persistence::TransitLog log_;
    int nextMission_;
};

// Fills a hub with sample depot stock, vehicles and routes
void loadSampleData(ReliefHub& hub);

}  // namespace Logistics
}  // namespace ReliefOps

#endif
