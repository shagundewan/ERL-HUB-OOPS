#include "Vehicles.h"

#include "Exceptions.h"

namespace ReliefOps {
namespace Logistics {

std::string toString(CorridorStatus s) {
    switch (s) {
        case CorridorStatus::Collapsed: return "Collapsed";
        case CorridorStatus::Flooded: return "Flooded";
        default: return "Clear";
    }
}

int TransportVehicle::operationalVehicles_ = 0;
double TransportVehicle::dispatchedKg_ = 0.0;

TransportVehicle::TransportVehicle(const std::string& id, double capacityKg, double tankLitres,
                                   double litresPerKm, double speedKmph)
    : id_(id), capacityKg_(capacityKg), tank_(tankLitres), fuel_(tankLitres),
      litresPerKm_(litresPerKm), speed_(speedKmph) {
    ++operationalVehicles_;
}

TransportVehicle::TransportVehicle(const TransportVehicle& other)
    : id_(other.id_), capacityKg_(other.capacityKg_), tank_(other.tank_), fuel_(other.fuel_),
      litresPerKm_(other.litresPerKm_), speed_(other.speed_), manifest_(other.manifest_) {
    ++operationalVehicles_;
}

TransportVehicle::~TransportVehicle() { --operationalVehicles_; }

void TransportVehicle::load(const Inventory::Manifest& manifest) {
    if (manifest.totalWeightKg() > capacityKg_)
        throw CargoOverweightException(id_ + " can carry " + number(capacityKg_) +
                                       " kg but load is " + number(manifest.totalWeightKg()) + " kg");
    manifest_ = manifest;
}

void TransportVehicle::completeTrip(double fuelUsed) {
    if (fuelUsed > fuel_)
        throw FuelDepletionException(id_ + " needs " + number(fuelUsed) + " L but has " +
                                     number(fuel_) + " L");
    fuel_ -= fuelUsed;
    dispatchedKg_ += manifest_.totalWeightKg();
    manifest_.clear();
}

ReliefVehicle::ReliefVehicle(const std::string& id, double capacityKg, double tankLitres,
                             double litresPerKm, double speedKmph, const GeoPoint& base)
    : TransportVehicle(id, capacityKg, tankLitres, litresPerKm, speedKmph),
      beacon_("GPS-" + id, base) {}

RouteReport ReliefVehicle::evaluateRoute(const Route& route) const {
    RouteReport r;
    r.passable = canTravel(route.status);  // runtime polymorphism
    r.distance = distanceKm(beacon_.position(), route.point);
    r.hours = r.distance / speedKmph();
    r.fuelNeeded = 2 * r.distance * litresPerKm();
    return r;
}

// With virtual inheritance, the most derived class constructs ReliefVehicle.
AerialTransport::AerialTransport(const std::string& id, double capacityKg, double tankLitres,
                                 double litresPerKm, double speedKmph, const GeoPoint& base,
                                 int oxygenCylinders)
    : ReliefVehicle(id, capacityKg, tankLitres, litresPerKm, speedKmph, base),
      lifeSupport_(oxygenCylinders) {}

std::string AerialTransport::type() const {
    return lifeSupport_.oxygenCylinders() > 0 ? "Medical Helicopter" : "Rescue Drone";
}

GroundConvoy::GroundConvoy(const std::string& id, double capacityKg, double tankLitres,
                           double litresPerKm, double speedKmph, const GeoPoint& base)
    : ReliefVehicle(id, capacityKg, tankLitres, litresPerKm, speedKmph, base) {}

AmphibiousCraft::AmphibiousCraft(const std::string& id, double capacityKg, double tankLitres,
                                 double litresPerKm, double speedKmph, const GeoPoint& base)
    : ReliefVehicle(id, capacityKg, tankLitres, litresPerKm, speedKmph, base) {}

AmphibiousMedicalUnit::AmphibiousMedicalUnit(const std::string& id, double capacityKg,
                                             double tankLitres, double litresPerKm,
                                             double speedKmph, const GeoPoint& base,
                                             int oxygenCylinders)
    : ReliefVehicle(id, capacityKg, tankLitres, litresPerKm, speedKmph, base),
      GroundConvoy(id, capacityKg, tankLitres, litresPerKm, speedKmph, base),
      AmphibiousCraft(id, capacityKg, tankLitres, litresPerKm, speedKmph, base),
      lifeSupport_(oxygenCylinders) {}

}  // namespace Logistics
}  // namespace ReliefOps
