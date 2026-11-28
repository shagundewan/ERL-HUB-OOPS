// Persistence.h - Unit IV: binary transit log with atomic file update
#ifndef RELIEF_PERSISTENCE_H
#define RELIEF_PERSISTENCE_H

#include <string>
#include <vector>

namespace ReliefOps {
namespace Persistence {

// Fixed-size record, one per cargo line of a dispatched mission
struct TransitRecord {
    int mission;
    char vehicle[16];
    char destination[32];
    char item[32];
    int units;
    double weightKg;
    int priority;
    int commanderOverride;
};

TransitRecord makeRecord(int mission, const std::string& vehicle, const std::string& destination,
                         const std::string& item, int units, double weightKg, int priority,
                         bool commanderOverride);

class TransitLog {
public:
    explicit TransitLog(const std::string& path);

    // Reads saved records. A missing file is fine; a damaged file throws.
    void restore();

    // Writes old + new records to a temporary file, then replaces the log
    void append(const std::vector<TransitRecord>& records);

    const std::vector<TransitRecord>& records() const { return records_; }
    int lastMission() const;
    double totalWeightKg() const;

private:
    void writeAtomically(const std::vector<TransitRecord>& all) const;

    std::string path_;
    std::vector<TransitRecord> records_;
};

}  // namespace Persistence
}  // namespace ReliefOps

#endif
