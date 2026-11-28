#include "Persistence.h"

#include <cstdio>
#include <cstring>
#include <fstream>

#include "Exceptions.h"

namespace ReliefOps {
namespace Persistence {

namespace {

const char MAGIC[4] = {'E', 'R', 'L', '1'};

template <std::size_t N>
void copyText(char (&target)[N], const std::string& source) {
    std::strncpy(target, source.c_str(), N - 1);
    target[N - 1] = '\0';
}

}  // namespace

TransitRecord makeRecord(int mission, const std::string& vehicle, const std::string& destination,
                         const std::string& item, int units, double weightKg, int priority,
                         bool commanderOverride) {
    TransitRecord r;
    std::memset(&r, 0, sizeof(r));
    r.mission = mission;
    copyText(r.vehicle, vehicle);
    copyText(r.destination, destination);
    copyText(r.item, item);
    r.units = units;
    r.weightKg = weightKg;
    r.priority = priority;
    r.commanderOverride = commanderOverride ? 1 : 0;
    return r;
}

TransitLog::TransitLog(const std::string& path) : path_(path) {}

void TransitLog::restore() {
    std::fstream in(path_.c_str(), std::ios::in | std::ios::binary);
    if (!in) return;  // first run: no log yet

    char magic[4];
    int count = 0;
    in.read(magic, sizeof(magic));
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    if (!in || std::memcmp(magic, MAGIC, sizeof(MAGIC)) != 0 || count < 0)
        throw PersistenceException(path_ + " is not a valid transit log");

    std::vector<TransitRecord> loaded;
    for (int i = 0; i < count; ++i) {
        TransitRecord r;
        in.read(reinterpret_cast<char*>(&r), sizeof(r));
        if (!in) throw PersistenceException(path_ + " is incomplete or damaged");
        r.vehicle[sizeof(r.vehicle) - 1] = '\0';
        r.destination[sizeof(r.destination) - 1] = '\0';
        r.item[sizeof(r.item) - 1] = '\0';
        loaded.push_back(r);
    }
    records_.swap(loaded);
}

void TransitLog::writeAtomically(const std::vector<TransitRecord>& all) const {
    const std::string temp = path_ + ".tmp";
    const std::string backup = path_ + ".bak";
    {
        std::fstream out(temp.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
        if (!out) throw PersistenceException("cannot create " + temp);
        const int count = static_cast<int>(all.size());
        out.write(MAGIC, sizeof(MAGIC));
        out.write(reinterpret_cast<const char*>(&count), sizeof(count));
        for (const TransitRecord& r : all)
            out.write(reinterpret_cast<const char*>(&r), sizeof(r));
        out.flush();
        if (!out) {
            out.close();
            std::remove(temp.c_str());
            throw PersistenceException("write failed for " + temp);
        }
    }

    // On Linux/macOS rename() replaces the old file in one atomic step
    if (std::rename(temp.c_str(), path_.c_str()) == 0) return;

    // Windows cannot rename over an existing file, so keep a backup meanwhile
    std::remove(backup.c_str());
    if (std::rename(path_.c_str(), backup.c_str()) != 0) {
        std::remove(temp.c_str());
        throw PersistenceException("cannot back up " + path_);
    }
    if (std::rename(temp.c_str(), path_.c_str()) != 0) {
        std::rename(backup.c_str(), path_.c_str());  // roll back
        throw PersistenceException("cannot update " + path_);
    }
    std::remove(backup.c_str());
}

void TransitLog::append(const std::vector<TransitRecord>& records) {
    std::vector<TransitRecord> all = records_;
    all.insert(all.end(), records.begin(), records.end());
    writeAtomically(all);  // if this throws, memory stays unchanged
    records_.swap(all);
}

int TransitLog::lastMission() const {
    int last = 0;
    for (const TransitRecord& r : records_)
        if (r.mission > last) last = r.mission;
    return last;
}

double TransitLog::totalWeightKg() const {
    double total = 0;
    for (const TransitRecord& r : records_) total += r.weightKg;
    return total;
}

}  // namespace Persistence
}  // namespace ReliefOps
