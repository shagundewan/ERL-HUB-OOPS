// Inventory.h - ReliefOps::Inventory : cargo, manifest and depot
#ifndef RELIEF_INVENTORY_H
#define RELIEF_INVENTORY_H

#include <iostream>
#include <string>
#include <unordered_map>

namespace ReliefOps {

namespace Logistics {
class IncidentCommander;  // forward declaration for the friend class
}

namespace Inventory {

enum class TriagePriority { Routine = 1, High = 2, Critical = 3 };

std::string toString(TriagePriority p);

// One kind of supply and its quantity. Names are single words (use '_').
class ReliefCargo {
public:
    ReliefCargo();
    ReliefCargo(const std::string& name, int units, double unitWeightKg,
                double unitVolumeM3, bool medical = false);

    const std::string& name() const { return name_; }
    int units() const { return units_; }
    double unitWeightKg() const { return unitWeightKg_; }
    double unitVolumeM3() const { return unitVolumeM3_; }
    bool isMedical() const { return medical_; }
    double totalWeightKg() const;
    double totalVolumeM3() const;

    // Returns a copy of this cargo type with a different quantity
    ReliefCargo withUnits(int units) const;

    // Unit II: == checks cargo identity (used to find duplicates)
    bool operator==(const ReliefCargo& other) const;

    friend std::ostream& operator<<(std::ostream& os, const ReliefCargo& c);
    friend std::istream& operator>>(std::istream& is, ReliefCargo& c);

private:
    std::string name_;
    int units_;
    double unitWeightKg_;
    double unitVolumeM3_;
    bool medical_;
};

// Dynamically allocated list of cargo lines (Rule of Three)
class Manifest {
public:
    explicit Manifest(int capacity = 4);  // dynamic constructor
    Manifest(const Manifest& other);      // deep copy constructor
    Manifest& operator=(const Manifest& other);
    ~Manifest();                          // releases the dynamic array

    bool add(const ReliefCargo& cargo);   // false if duplicate
    bool contains(const ReliefCargo& cargo) const;
    void clear() { count_ = 0; }
    int size() const { return count_; }
    const ReliefCargo& at(int index) const;
    double totalWeightKg() const;

    bool operator==(const Manifest& other) const;

    friend std::ostream& operator<<(std::ostream& os, const Manifest& m);
    friend std::istream& operator>>(std::istream& is, Manifest& m);

private:
    void grow();

    ReliefCargo* items_;
    int count_;
    int capacity_;
};

class DistributionDepot {
public:
    DistributionDepot(const std::string& name, double latitude, double longitude);

    const std::string& name() const { return name_; }
    double latitude() const { return latitude_; }
    double longitude() const { return longitude_; }

    // Registers a supply and the units reserved for emergencies
    void addSupply(const ReliefCargo& cargo, int reserveUnits);

    // Unit I: return by reference, no copy is made
    const ReliefCargo& find(const std::string& name) const;
    bool has(const std::string& name) const;

    // Units that normal staff may use (stock minus emergency reserve)
    int availableUnits(const std::string& name) const;

    DistributionDepot& operator+=(const ReliefCargo& cargo);  // restock
    DistributionDepot& operator-=(const ReliefCargo& cargo);  // departure

    void print(std::ostream& os) const;

    static int totalUnitsRestocked() { return totalUnitsRestocked_; }

    // Unit I: friend class may override the emergency reserve
    friend class ReliefOps::Logistics::IncidentCommander;

private:
    struct Slot {
        ReliefCargo cargo;
        int reserveUnits;
    };

    std::string name_;
    double latitude_;
    double longitude_;
    std::unordered_map<std::string, Slot> stock_;  // Unit IV: STL container

    static int totalUnitsRestocked_;
};

}  // namespace Inventory
}  // namespace ReliefOps

#endif
