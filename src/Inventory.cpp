#include "Inventory.h"

#include <algorithm>
#include <sstream>
#include <vector>

#include "Exceptions.h"
#include "Utils.h"

namespace ReliefOps {

std::string number(double value, int decimals) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(decimals) << value;
    return out.str();
}

namespace Inventory {

std::string toString(TriagePriority p) {
    switch (p) {
        case TriagePriority::Critical: return "CRITICAL";
        case TriagePriority::High: return "HIGH";
        default: return "ROUTINE";
    }
}

// ---------------- ReliefCargo ----------------

ReliefCargo::ReliefCargo()
    : name_("None"), units_(0), unitWeightKg_(0), unitVolumeM3_(0), medical_(false) {}

ReliefCargo::ReliefCargo(const std::string& name, int units, double unitWeightKg,
                         double unitVolumeM3, bool medical)
    : name_(name), units_(units), unitWeightKg_(unitWeightKg),
      unitVolumeM3_(unitVolumeM3), medical_(medical) {
    if (units < 0 || unitWeightKg < 0 || unitVolumeM3 < 0)
        throw ReliefException("Cargo values cannot be negative");
}

double ReliefCargo::totalWeightKg() const { return payloadKg(units_, unitWeightKg_); }

double ReliefCargo::totalVolumeM3() const { return units_ * unitVolumeM3_; }

ReliefCargo ReliefCargo::withUnits(int units) const {
    return ReliefCargo(name_, units, unitWeightKg_, unitVolumeM3_, medical_);
}

bool ReliefCargo::operator==(const ReliefCargo& other) const {
    return name_ == other.name_;
}

// Format: name units unitWeightKg unitVolumeM3 medical(0/1)
std::ostream& operator<<(std::ostream& os, const ReliefCargo& c) {
    os << c.name_ << ' ' << c.units_ << ' ' << c.unitWeightKg_ << ' '
       << c.unitVolumeM3_ << ' ' << (c.medical_ ? 1 : 0);
    return os;
}

std::istream& operator>>(std::istream& is, ReliefCargo& c) {
    std::string name;
    int units = 0, medical = 0;
    double weight = 0, volume = 0;
    if (is >> name >> units >> weight >> volume >> medical) {
        if (units < 0 || weight < 0 || volume < 0)
            is.setstate(std::ios::failbit);  // reject bad data
        else
            c = ReliefCargo(name, units, weight, volume, medical != 0);
    }
    return is;
}

// ---------------- Manifest ----------------

Manifest::Manifest(int capacity)
    : items_(nullptr), count_(0), capacity_(capacity > 0 ? capacity : 1) {
    items_ = new ReliefCargo[capacity_];
}

Manifest::Manifest(const Manifest& other)
    : items_(new ReliefCargo[other.capacity_]), count_(other.count_),
      capacity_(other.capacity_) {
    for (int i = 0; i < count_; ++i) items_[i] = other.items_[i];
}

Manifest& Manifest::operator=(const Manifest& other) {
    if (this != &other) {
        ReliefCargo* fresh = new ReliefCargo[other.capacity_];
        for (int i = 0; i < other.count_; ++i) fresh[i] = other.items_[i];
        delete[] items_;
        items_ = fresh;
        count_ = other.count_;
        capacity_ = other.capacity_;
    }
    return *this;
}

Manifest::~Manifest() { delete[] items_; }

void Manifest::grow() {
    const int bigger = capacity_ * 2;
    ReliefCargo* fresh = new ReliefCargo[bigger];
    for (int i = 0; i < count_; ++i) fresh[i] = items_[i];
    delete[] items_;
    items_ = fresh;
    capacity_ = bigger;
}

bool Manifest::add(const ReliefCargo& cargo) {
    if (contains(cargo)) return false;
    if (count_ == capacity_) grow();
    items_[count_++] = cargo;
    return true;
}

bool Manifest::contains(const ReliefCargo& cargo) const {
    for (int i = 0; i < count_; ++i)
        if (items_[i] == cargo) return true;
    return false;
}

const ReliefCargo& Manifest::at(int index) const {
    if (index < 0 || index >= count_) throw ReliefException("Manifest index out of range");
    return items_[index];
}

double Manifest::totalWeightKg() const {
    double total = 0;
    for (int i = 0; i < count_; ++i) total += items_[i].totalWeightKg();
    return total;
}

// Two manifests are identical if they hold the same items in the same quantity
bool Manifest::operator==(const Manifest& other) const {
    if (count_ != other.count_) return false;
    for (int i = 0; i < count_; ++i) {
        bool matched = false;
        for (int j = 0; j < other.count_; ++j)
            if (items_[i] == other.items_[j] && items_[i].units() == other.items_[j].units())
                matched = true;
        if (!matched) return false;
    }
    return true;
}

std::ostream& operator<<(std::ostream& os, const Manifest& m) {
    os << m.count_ << '\n';
    for (int i = 0; i < m.count_; ++i) os << m.items_[i] << '\n';
    return os;
}

std::istream& operator>>(std::istream& is, Manifest& m) {
    int count = 0;
    if (!(is >> count) || count < 0) {
        is.setstate(std::ios::failbit);
        return is;
    }
    Manifest temp;
    for (int i = 0; i < count; ++i) {
        ReliefCargo cargo;
        if (!(is >> cargo) || !temp.add(cargo)) {
            is.setstate(std::ios::failbit);
            return is;
        }
    }
    m = temp;  // change the target only after everything was read
    return is;
}

// ---------------- DistributionDepot ----------------

int DistributionDepot::totalUnitsRestocked_ = 0;

DistributionDepot::DistributionDepot(const std::string& name, double latitude, double longitude)
    : name_(name), latitude_(latitude), longitude_(longitude) {}

void DistributionDepot::addSupply(const ReliefCargo& cargo, int reserveUnits) {
    if (has(cargo.name())) throw ReliefException("Duplicate supply: " + cargo.name());
    Slot slot = {cargo, reserveUnits};
    stock_[cargo.name()] = slot;
}

bool DistributionDepot::has(const std::string& name) const {
    return stock_.count(name) > 0;
}

const ReliefCargo& DistributionDepot::find(const std::string& name) const {
    const auto it = stock_.find(name);
    if (it == stock_.end()) throw InsufficientStockException("No supply named " + name);
    return it->second.cargo;
}

int DistributionDepot::availableUnits(const std::string& name) const {
    const ReliefCargo& cargo = find(name);
    return std::max(0, cargo.units() - stock_.at(name).reserveUnits);
}

DistributionDepot& DistributionDepot::operator+=(const ReliefCargo& cargo) {
    const auto it = stock_.find(cargo.name());
    if (it == stock_.end()) {
        addSupply(cargo, 0);
    } else {
        ReliefCargo& current = it->second.cargo;
        current = current.withUnits(current.units() + cargo.units());
    }
    totalUnitsRestocked_ += cargo.units();
    return *this;
}

DistributionDepot& DistributionDepot::operator-=(const ReliefCargo& cargo) {
    const ReliefCargo& current = find(cargo.name());
    if (cargo.units() > current.units())
        throw InsufficientStockException("Not enough " + cargo.name() + " in depot");
    stock_.at(cargo.name()).cargo = current.withUnits(current.units() - cargo.units());
    return *this;
}

void DistributionDepot::print(std::ostream& os) const {
    std::vector<std::string> names;
    for (const auto& entry : stock_) names.push_back(entry.first);
    std::sort(names.begin(), names.end());

    os << "\nDEPOT STOCK: " << name_ << '\n' << tableRule;
    os << column("Supply", 22) << column("Units", 10) << column("Reserve", 10)
       << column("Kg/unit", 10) << column("m3/unit", 10) << "Medical\n" << tableRule;
    for (const std::string& n : names) {
        const Slot& s = stock_.at(n);
        os << column(n, 22) << column(std::to_string(s.cargo.units()), 10)
           << column(std::to_string(s.reserveUnits), 10)
           << column(number(s.cargo.unitWeightKg()), 10)
           << column(number(s.cargo.unitVolumeM3(), 2), 10)
           << (s.cargo.isMedical() ? "Yes" : "No") << '\n';
    }
    os << tableRule;
}

}  // namespace Inventory
}  // namespace ReliefOps
