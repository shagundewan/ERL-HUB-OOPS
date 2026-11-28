// Vehicles.h - ReliefOps::Logistics : vehicle hierarchy (Unit II and Unit III)
#ifndef RELIEF_VEHICLES_H
#define RELIEF_VEHICLES_H

#include <string>

#include "Inventory.h"
#include "Utils.h"

namespace ReliefOps {
namespace Logistics {

enum class CorridorStatus { Clear = 1, Collapsed = 2, Flooded = 3 };

std::string toString(CorridorStatus s);

struct Route {
    std::string destination;
    GeoPoint point;
    CorridorStatus status;
};

struct RouteReport {
    bool passable;
    double distance;    // one way, km
    double hours;       // one way
    double fuelNeeded;  // round trip, litres
};

// Unit III: contained (composed) component
class GPSBeacon {
public:
    GPSBeacon(const std::string& id, const GeoPoint& start) : id_(id), position_(start) {}
    const GeoPoint& position() const { return position_; }
    const std::string& id() const { return id_; }

private:
    std::string id_;
    GeoPoint position_;
};

// Unit III: contained (composed) component
class EmergencyLifeSupportUnit {
public:
    explicit EmergencyLifeSupportUnit(int oxygenCylinders) : oxygen_(oxygenCylinders) {}
    int oxygenCylinders() const { return oxygen_; }

private:
    int oxygen_;
};

// Unit II: abstract data type with private state and static analytics
class TransportVehicle {
public:
    TransportVehicle(const std::string& id, double capacityKg, double tankLitres,
                     double litresPerKm, double speedKmph);
    TransportVehicle(const TransportVehicle& other);
    virtual ~TransportVehicle();

    const std::string& id() const { return id_; }
    double capacityKg() const { return capacityKg_; }
    double fuelLitres() const { return fuel_; }
    double tankLitres() const { return tank_; }
    const Inventory::Manifest& manifest() const { return manifest_; }

    void load(const Inventory::Manifest& manifest);  // may throw overweight
    void completeTrip(double fuelUsed);              // may throw fuel error
    void refuel() { fuel_ = tank_; }

    static int totalOperationalVehicles() { return operationalVehicles_; }
    static double totalDispatchedTonnes() { return dispatchedKg_ / 1000.0; }
    static void restoreDispatchedKg(double kg) { dispatchedKg_ = kg; }

    friend class IncidentCommander;

protected:
    double litresPerKm() const { return litresPerKm_; }
    double speedKmph() const { return speed_; }

private:
    std::string id_;
    double capacityKg_;
    double tank_;
    double fuel_;
    double litresPerKm_;
    double speed_;
    Inventory::Manifest manifest_;

    static int operationalVehicles_;
    static double dispatchedKg_;
};

// Unit III: abstract base class of every vehicle in the fleet
class ReliefVehicle : public TransportVehicle {
public:
    ReliefVehicle(const std::string& id, double capacityKg, double tankLitres,
                  double litresPerKm, double speedKmph, const GeoPoint& base);
    ~ReliefVehicle() override {}  // virtual destructor

    virtual std::string type() const = 0;
    virtual bool canTravel(CorridorStatus status) const = 0;
    virtual int oxygenCylinders() const { return 0; }

    // Uses the virtual canTravel(), so the result depends on the real object
    RouteReport evaluateRoute(const Route& route) const;

    GPSBeacon& beacon() { return beacon_; }
    const GPSBeacon& beacon() const { return beacon_; }

private:
    GPSBeacon beacon_;  // containership: a vehicle HAS-A GPS beacon
};

class AerialTransport : public virtual ReliefVehicle {
public:
    AerialTransport(const std::string& id, double capacityKg, double tankLitres,
                    double litresPerKm, double speedKmph, const GeoPoint& base,
                    int oxygenCylinders);
    std::string type() const override;
    bool canTravel(CorridorStatus) const override { return true; }  // flies over damage
    int oxygenCylinders() const override { return lifeSupport_.oxygenCylinders(); }

private:
    EmergencyLifeSupportUnit lifeSupport_;  // containership
};

class GroundConvoy : public virtual ReliefVehicle {
public:
    GroundConvoy(const std::string& id, double capacityKg, double tankLitres,
                 double litresPerKm, double speedKmph, const GeoPoint& base);
    std::string type() const override { return "Ground Truck"; }
    bool canTravel(CorridorStatus s) const override { return s == CorridorStatus::Clear; }
};

class AmphibiousCraft : public virtual ReliefVehicle {
public:
    AmphibiousCraft(const std::string& id, double capacityKg, double tankLitres,
                    double litresPerKm, double speedKmph, const GeoPoint& base);
    std::string type() const override { return "Rescue Boat"; }
    bool canTravel(CorridorStatus s) const override { return s == CorridorStatus::Flooded; }
};

// Unit III: hybrid vehicle - the diamond problem solved by virtual inheritance
//
//              ReliefVehicle
//             /             \      (both inherit virtually)
//      GroundConvoy     AmphibiousCraft
//             \             /
//          AmphibiousMedicalUnit
class AmphibiousMedicalUnit : public GroundConvoy, public AmphibiousCraft {
public:
    AmphibiousMedicalUnit(const std::string& id, double capacityKg, double tankLitres,
                          double litresPerKm, double speedKmph, const GeoPoint& base,
                          int oxygenCylinders);
    std::string type() const override { return "Amphibious Medical"; }
    bool canTravel(CorridorStatus s) const override {
        return GroundConvoy::canTravel(s) || AmphibiousCraft::canTravel(s);
    }
    int oxygenCylinders() const override { return lifeSupport_.oxygenCylinders(); }

private:
    EmergencyLifeSupportUnit lifeSupport_;  // containership
};

}  // namespace Logistics
}  // namespace ReliefOps

#endif
