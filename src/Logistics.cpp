#include "Logistics.h"

#include <algorithm>
#include <iostream>

#include "Exceptions.h"

namespace ReliefOps {
namespace Logistics {

using Inventory::DistributionDepot;
using Inventory::Manifest;
using Inventory::ReliefCargo;
using Inventory::TriagePriority;

bool UrgentMedicalFirst::carriesMedicine(const Mission& m) {
    for (int i = 0; i < m.manifest.size(); ++i)
        if (m.manifest.at(i).isMedical()) return true;
    return false;
}

bool UrgentMedicalFirst::operator()(const Mission& a, const Mission& b) const {
    if (a.priority != b.priority) return a.priority > b.priority;
    if (carriesMedicine(a) != carriesMedicine(b)) return carriesMedicine(a);
    return a.number < b.number;  // first come, first served
}

Manifest& allocateSupply(const DistributionDepot& depot, const std::string& item,
                         double maxVolumeM3, Manifest& manifest) {
    const ReliefCargo& stock = depot.find(item);
    int units = depot.availableUnits(item);
    if (stock.unitVolumeM3() > 0) {
        const double fit = maxVolumeM3 / stock.unitVolumeM3() + 1e-9;
        if (fit < units) units = fit > 0 ? static_cast<int>(fit) : 0;
    }
    if (units <= 0) throw InsufficientStockException("No " + item + " fits or is available");
    if (!manifest.add(stock.withUnits(units)))
        throw ReliefException("Duplicate cargo in manifest: " + item);
    return manifest;
}

Manifest& allocateSupply(const DistributionDepot& depot, const std::string& item,
                         int requestedUnits, TriagePriority priority, Manifest& manifest) {
    if (requestedUnits <= 0) throw ReliefException("Requested units must be positive");
    int percent = 50;
    if (priority == TriagePriority::Critical) percent = 100;
    else if (priority == TriagePriority::High) percent = 75;

    // Round up, so a request for 1 unit still gets 1 unit
    const int units = static_cast<int>((static_cast<long long>(requestedUnits) * percent + 99) / 100);
    if (!manifest.add(depot.find(item).withUnits(units)))
        throw ReliefException("Duplicate cargo in manifest: " + item);
    return manifest;
}

void IncidentCommander::releaseReserve(DistributionDepot& depot, const std::string& item,
                                       int unitsNeeded) const {
    const int shortfall = unitsNeeded - depot.availableUnits(item);
    if (shortfall <= 0) return;  // normal stock is enough
    int& reserve = depot.stock_.at(item).reserveUnits;  // private member access
    reserve = std::max(0, reserve - shortfall);
}

void IncidentCommander::forceLoad(TransportVehicle& vehicle, const Manifest& manifest) const {
    const double limit = vehicle.capacityKg_ * 1.10;  // private member access
    if (manifest.totalWeightKg() > limit)
        throw CargoOverweightException("even the commander limit of " + number(limit) +
                                       " kg is exceeded by " + vehicle.id_);
    vehicle.manifest_ = manifest;
}

ReliefHub::ReliefHub(const std::string& logFile)
    : depot_("Field Hub Alpha", 30.3200, 78.0300), log_(logFile), nextMission_(1) {
    log_.restore();
    nextMission_ = log_.lastMission() + 1;
    TransportVehicle::restoreDispatchedKg(log_.totalWeightKg());
}

void ReliefHub::addVehicle(std::unique_ptr<ReliefVehicle> vehicle) {
    if (fleetIndex_.count(vehicle->id()))
        throw ReliefException("Duplicate vehicle id " + vehicle->id());
    fleetIndex_[vehicle->id()] = vehicle.get();
    fleet_.push_back(std::move(vehicle));
}

ReliefVehicle& ReliefHub::vehicle(const std::string& id) {
    const auto it = fleetIndex_.find(id);
    if (it == fleetIndex_.end()) throw ReliefException("No vehicle with id " + id);
    return *it->second;
}

int ReliefHub::queueMission(const std::string& vehicleId, const Route& route,
                            TriagePriority priority, const Manifest& manifest) {
    vehicle(vehicleId);  // validate the id
    if (manifest.size() == 0) throw ReliefException("Manifest is empty");
    Mission m = {nextMission_, vehicleId, route, priority, manifest};
    queue_.push(m);
    return nextMission_++;
}

void ReliefHub::dispatchNext(std::ostream& os, const IncidentCommander* commander) {
    const Mission mission = queue_.top();
    if (commander && mission.priority != TriagePriority::Critical)
        throw ReliefException("Override is allowed only for CRITICAL missions");

    ReliefVehicle* v = &vehicle(mission.vehicleId);  // base class pointer
    const RouteReport report = v->evaluateRoute(mission.route);

    // Step 1: check everything before changing anything
    if (!report.passable)
        throw DamagedCorridorException(v->type() + " " + v->id() + " cannot use the " +
                                       toString(mission.route.status) + " route to " +
                                       mission.route.destination);
    if (report.fuelNeeded > v->fuelLitres())
        throw FuelDepletionException(v->id() + " needs " + number(report.fuelNeeded) +
                                     " L but has " + number(v->fuelLitres()) + " L");
    for (int i = 0; i < mission.manifest.size(); ++i) {
        const ReliefCargo& line = mission.manifest.at(i);
        const int allowed = commander ? depot_.find(line.name()).units()
                                      : depot_.availableUnits(line.name());
        if (line.units() > allowed)
            throw InsufficientStockException(line.name() + ": need " +
                                             std::to_string(line.units()) + ", can issue " +
                                             std::to_string(allowed));
    }
    if (commander) commander->forceLoad(*v, mission.manifest);
    else v->load(mission.manifest);

    // Step 2: save the audit record (if saving fails, stock is untouched)
    std::vector<Persistence::TransitRecord> records;
    for (int i = 0; i < mission.manifest.size(); ++i) {
        const ReliefCargo& line = mission.manifest.at(i);
        records.push_back(Persistence::makeRecord(
            mission.number, v->id(), mission.route.destination, line.name(), line.units(),
            line.totalWeightKg(), static_cast<int>(mission.priority), commander != nullptr));
    }
    log_.append(records);

    // Step 3: commit
    for (int i = 0; i < mission.manifest.size(); ++i) {
        const ReliefCargo& line = mission.manifest.at(i);
        if (commander) commander->releaseReserve(depot_, line.name(), line.units());
        depot_ -= line;
    }
    v->completeTrip(report.fuelNeeded);  // vehicle returns to the hub
    queue_.pop();

    os << "Mission #" << mission.number << " dispatched: " << v->type() << ' ' << v->id()
       << " -> " << mission.route.destination << " (" << number(report.distance) << " km, "
       << number(report.hours * 60) << " min, " << number(report.fuelNeeded) << " L fuel)\n";
    if (commander) os << "Critical override authorised by " << commander->name() << '\n';
}

void ReliefHub::cancelNext(std::ostream& os) {
    const Mission m = queue_.pop();
    os << "Mission #" << m.number << " cancelled.\n";
}

void ReliefHub::printFleet(std::ostream& os) const {
    os << "\nVEHICLE FLEET\n" << tableRule;
    os << column("ID", 10) << column("Type", 22) << column("Capacity kg", 14)
       << column("Fuel L", 10) << column("Oxygen", 8) << "Beacon\n" << tableRule;
    for (const auto& v : fleet_)
        os << column(v->id(), 10) << column(v->type(), 22) << column(number(v->capacityKg()), 14)
           << column(number(v->fuelLitres()), 10)
           << column(std::to_string(v->oxygenCylinders()), 8) << v->beacon().id() << '\n';
    os << tableRule;
}

void ReliefHub::printRoutes(std::ostream& os) const {
    os << "\nROUTES FROM " << depot_.name() << '\n' << tableRule;
    for (std::size_t i = 0; i < routes_.size(); ++i) {
        const GeoPoint home = {depot_.latitude(), depot_.longitude()};
        os << column(std::to_string(i + 1), 4) << column(routes_[i].destination, 24)
           << column(toString(routes_[i].status), 12)
           << number(distanceKm(home, routes_[i].point)) << " km\n";
    }
    os << tableRule;
}

void ReliefHub::printQueue(std::ostream& os) const {
    os << "\nPENDING MISSIONS (most urgent first)\n" << tableRule;
    if (queue_.empty()) os << "No pending missions.\n";
    queue_.forEach([&os](const Mission& m) {  // lambda used with for_each
        os << '#' << column(std::to_string(m.number), 5)
           << column(Inventory::toString(m.priority), 10) << column(m.vehicleId, 9)
           << column(m.route.destination, 22) << number(m.manifest.totalWeightKg()) << " kg\n";
        for (int i = 0; i < m.manifest.size(); ++i)
            os << "       - " << m.manifest.at(i).name() << " x " << m.manifest.at(i).units() << '\n';
    });
    os << tableRule;
}

void ReliefHub::printHistory(std::ostream& os) const {
    os << "\nTRANSIT LOG (restored from binary file)\n" << tableRule;
    os << column("No.", 6) << column("Vehicle", 9) << column("Destination", 22)
       << column("Item", 22) << column("Units", 7) << "Override\n" << tableRule;
    if (log_.records().empty()) os << "No records yet.\n";
    for (const Persistence::TransitRecord& r : log_.records())
        os << column(std::to_string(r.mission), 6) << column(r.vehicle, 9)
           << column(r.destination, 22) << column(r.item, 22)
           << column(std::to_string(r.units), 7) << (r.commanderOverride ? "Yes" : "No") << '\n';
    os << tableRule;
}

void ReliefHub::printAnalytics(std::ostream& os) const {
    os << "\nLOGISTICS ANALYTICS\n" << tableRule
       << "Operational vehicles   : " << TransportVehicle::totalOperationalVehicles() << '\n'
       << "Total dispatched       : " << TransportVehicle::totalDispatchedTonnes()
       << " metric tonnes\n"
       << "Units restocked (run)  : " << DistributionDepot::totalUnitsRestocked() << '\n'
       << "Pending missions       : " << queue_.size() << '\n' << tableRule;
}

void ReliefHub::compareFleetOnRoute(const Route& route, std::ostream& os) const {
    os << "\nROUTE EVALUATION: " << route.destination << " (" << toString(route.status) << ")\n"
       << tableRule;
    for (const auto& v : fleet_) {
        const ReliefVehicle* base = v.get();  // ReliefVehicle* -> dynamic dispatch
        const RouteReport r = base->evaluateRoute(route);
        const std::string verdict = !r.passable ? "Cannot pass"
                                    : r.fuelNeeded > base->fuelLitres() ? "Low fuel"
                                                                        : "OK";
        os << column(base->id(), 10) << column(base->type(), 22) << column(verdict, 14)
           << (r.passable ? number(r.hours * 60) + " min" : std::string("-")) << '\n';
    }
    os << tableRule;
}

void ReliefHub::refuelAll() {
    std::for_each(fleet_.begin(), fleet_.end(),
                  [](std::unique_ptr<ReliefVehicle>& v) { v->refuel(); });
}

void loadSampleData(ReliefHub& hub) {
    DistributionDepot& d = hub.depot();
    //                       name            units  kg    m3   medical   reserve
    d.addSupply(ReliefCargo("Ration_Kit", 500, 10.0, 0.03), 50);
    d.addSupply(ReliefCargo("Trauma_Medicine", 120, 5.0, 0.02, true), 40);
    d.addSupply(ReliefCargo("Water_Tank", 40, 200.0, 0.25), 5);
    d.addSupply(ReliefCargo("Thermal_Blanket", 600, 1.5, 0.01), 60);

    const GeoPoint base = {d.latitude(), d.longitude()};
    typedef std::unique_ptr<ReliefVehicle> Ptr;
    //                                       id    capacity tank  L/km  speed
    hub.addVehicle(Ptr(new GroundConvoy("TRK-1", 5000, 200, 0.40, 40, base)));
    hub.addVehicle(Ptr(new AerialTransport("HEL-1", 1200, 800, 3.00, 220, base, 6)));
    hub.addVehicle(Ptr(new AerialTransport("DRN-1", 25, 10, 0.10, 80, base, 0)));
    hub.addVehicle(Ptr(new AmphibiousCraft("BOT-1", 900, 100, 0.80, 30, base)));
    hub.addVehicle(Ptr(new AmphibiousMedicalUnit("AMU-1", 1500, 150, 0.70, 35, base, 10)));

    const Route village = {"Rampur_Village", {30.4500, 78.1000}, CorridorStatus::Collapsed};
    const Route town = {"Sahaspur_Town", {30.3900, 77.8100}, CorridorStatus::Clear};
    const Route riverside = {"Riverside_Camp", {30.1100, 78.2900}, CorridorStatus::Flooded};
    hub.addRoute(village);
    hub.addRoute(town);
    hub.addRoute(riverside);
}

}  // namespace Logistics
}  // namespace ReliefOps
