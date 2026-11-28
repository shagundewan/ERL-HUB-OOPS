// ERL-HUB : Post-Earthquake Multi-Agency Emergency Relief Logistics Hub
// CIC-211 Object-Oriented Programming Using C++
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

#include "Exceptions.h"
#include "Logistics.h"

using namespace ReliefOps;
using namespace ReliefOps::Logistics;
using Inventory::Manifest;
using Inventory::ReliefCargo;
using Inventory::TriagePriority;

namespace {

std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        std::cout << "\nInput closed. Exiting.\n";
        std::exit(0);
    }
    if (!line.empty() && line[line.size() - 1] == '\r') line.erase(line.size() - 1);
    return line;
}

int readInt(const std::string& prompt, int low, int high) {
    while (true) {
        std::istringstream in(readLine(prompt));
        int value = 0;
        char extra = 0;
        if (in >> value && !(in >> extra) && value >= low && value <= high) return value;
        std::cout << "Enter a whole number from " << low << " to " << high << ".\n";
    }
}

const Route& chooseRoute(const ReliefHub& hub) {
    hub.printRoutes(std::cout);
    const int n = readInt("Route number: ", 1, static_cast<int>(hub.routes().size()));
    return hub.routes()[n - 1];
}

void newMission(ReliefHub& hub) {
    const Route route = chooseRoute(hub);
    hub.compareFleetOnRoute(route, std::cout);
    const std::string id = readLine("Vehicle ID (e.g. HEL-1): ");
    hub.vehicle(id);  // fail early on a wrong id
    const TriagePriority priority = static_cast<TriagePriority>(
        readInt("Priority (1=Routine, 2=High, 3=Critical): ", 1, 3));

    hub.depot().print(std::cout);
    Manifest manifest;
    do {
        try {
            const std::string item = readLine("Supply name: ");
            hub.depot().find(item);
            if (readInt("Allocate by (1=units for triage, 2=volume): ", 1, 2) == 1) {
                const int units = readInt("Units requested: ", 1, 100000);
                allocateSupply(hub.depot(), item, units, priority, manifest);
            } else {
                const int litres = readInt("Space available in litres: ", 1, 1000000);
                allocateSupply(hub.depot(), item, litres / 1000.0, manifest);
            }
            const ReliefCargo& added = manifest.at(manifest.size() - 1);
            std::cout << "Added " << added.units() << " x " << added.name() << '\n';
        } catch (const ReliefException& e) {
            std::cout << e.what() << '\n';
        }
    } while (readInt("Add another supply? (1=Yes, 0=No): ", 0, 1) == 1);

    const int number = hub.queueMission(id, route, priority, manifest);
    std::cout << "Mission #" << number << " added to the dispatch queue.\n";
}

void restock(ReliefHub& hub) {
    hub.depot().print(std::cout);
    std::cout << "Format: name units kgPerUnit m3PerUnit medical(0/1)\n"
              << "Example: Ration_Kit 100 10 0.03 0\n";
    std::istringstream in(readLine("> "));
    ReliefCargo cargo;
    if (!(in >> cargo)) {  // overloaded >>
        std::cout << "Invalid cargo line.\n";
        return;
    }
    if (hub.depot().has(cargo.name())) {
        // Keep the stored weight and volume for an existing supply
        cargo = hub.depot().find(cargo.name()).withUnits(cargo.units());
    }
    hub.depot() += cargo;  // overloaded +=
    std::cout << "Stock updated.\n";
}

// Scripted walk-through that shows every major feature
void runDemo() {
    const std::string demoLog = "demo_log.dat";
    std::remove(demoLog.c_str());
    ReliefHub hub(demoLog);
    loadSampleData(hub);

    auto attempt = [&hub](const IncidentCommander* commander) -> bool {
        try {
            hub.dispatchNext(std::cout, commander);
            return true;
        } catch (const ReliefException& e) {
            std::cout << "Caught -> " << e.what() << '\n';
            return false;
        }
    };

    std::cout << "\n=== 1. Depot and fleet ===";
    hub.depot().print(std::cout);
    hub.printFleet(std::cout);

    std::cout << "\n=== 2. Runtime polymorphism ===";
    const Route village = hub.routes()[0];
    const Route town = hub.routes()[1];
    const Route riverside = hub.routes()[2];
    hub.compareFleetOnRoute(village, std::cout);
    hub.compareFleetOnRoute(riverside, std::cout);

    std::cout << "\n=== 3. Operator overloading ===\n";
    hub.depot() += hub.depot().find("Ration_Kit").withUnits(100);
    std::cout << "After += : Ration_Kit units = " << hub.depot().find("Ration_Kit").units() << '\n';
    Manifest original;
    allocateSupply(hub.depot(), "Thermal_Blanket", 1.0, original);  // volume-based
    Manifest copy(original);                                        // deep copy
    std::cout << "Copy == original : " << (copy == original ? "true" : "false") << '\n';
    std::cout << "Duplicate cargo accepted : "
              << (copy.add(original.at(0)) ? "yes" : "no") << '\n';
    std::stringstream stream;
    stream << original;  // serialize
    Manifest restored;
    stream >> restored;  // deserialize
    std::cout << "Manifest restored through >> matches : "
              << (restored == original ? "true" : "false") << '\n';

    std::cout << "\n=== 4. Priority queue ===";
    Manifest food, medicine;
    allocateSupply(hub.depot(), "Ration_Kit", 100, TriagePriority::Routine, food);
    allocateSupply(hub.depot(), "Trauma_Medicine", 90, TriagePriority::Critical, medicine);
    hub.queueMission("TRK-1", town, TriagePriority::Routine, food);
    hub.queueMission("HEL-1", village, TriagePriority::Critical, medicine);
    hub.printQueue(std::cout);

    std::cout << "\n=== 5. Dispatch and commander override ===\n";
    const IncidentCommander commander("Commander_Sharma");
    std::cout << "Normal dispatch of the CRITICAL mission (needs reserve stock):\n";
    if (!attempt(nullptr)) {
        std::cout << "Retrying with the Incident Commander:\n";
        attempt(&commander);
    }
    std::cout << "Dispatching the routine mission:\n";
    attempt(nullptr);

    std::cout << "\n=== 6. Exception handling ===\n";
    Manifest water, blankets;
    allocateSupply(hub.depot(), "Water_Tank", 10, TriagePriority::Critical, water);
    allocateSupply(hub.depot(), "Thermal_Blanket", 10, TriagePriority::Critical, blankets);
    hub.queueMission("DRN-1", village, TriagePriority::High, water);
    if (!attempt(nullptr)) hub.cancelNext(std::cout);  // overweight
    hub.queueMission("TRK-1", village, TriagePriority::High, blankets);
    if (!attempt(nullptr)) hub.cancelNext(std::cout);  // damaged corridor
    hub.queueMission("DRN-1", riverside, TriagePriority::High, blankets);
    attempt(nullptr);  // first trip succeeds and uses most of the fuel
    hub.queueMission("DRN-1", riverside, TriagePriority::High, blankets);
    if (!attempt(nullptr)) hub.cancelNext(std::cout);  // fuel

    std::cout << "\n=== 7. Persistence and analytics ===";
    hub.printHistory(std::cout);
    ReliefHub reloaded(demoLog);  // read the binary file again
    std::cout << "Reloading the log from disk:";
    reloaded.printHistory(std::cout);
    hub.printAnalytics(std::cout);
    hub.depot().print(std::cout);
}

void menuLoop() {
    ReliefHub hub("transit_log.dat");
    loadSampleData(hub);

    while (true) {
        std::cout << "\n===== ERL-HUB : Emergency Relief Logistics Hub =====\n"
                     " 1. View depot stock        7. Cancel next mission\n"
                     " 2. View vehicle fleet      8. Commander override dispatch\n"
                     " 3. Restock supplies        9. Refuel all vehicles\n"
                     " 4. Evaluate a route       10. View transit log\n"
                     " 5. Create a mission       11. View analytics\n"
                     " 6. Dispatch next mission  12. View pending missions\n"
                     " 0. Exit\n";
        const int choice = readInt("Choice: ", 0, 12);
        try {
            switch (choice) {
                case 0: return;
                case 1: hub.depot().print(std::cout); break;
                case 2: hub.printFleet(std::cout); break;
                case 3: restock(hub); break;
                case 4: hub.compareFleetOnRoute(chooseRoute(hub), std::cout); break;
                case 5: newMission(hub); break;
                case 6: hub.dispatchNext(std::cout); break;
                case 7: hub.cancelNext(std::cout); break;
                case 8: {
                    const IncidentCommander commander(readLine("Commander name: "));
                    hub.dispatchNext(std::cout, &commander);
                    break;
                }
                case 9: hub.refuelAll(); std::cout << "All vehicles refuelled.\n"; break;
                case 10: hub.printHistory(std::cout); break;
                case 11: hub.printAnalytics(std::cout); break;
                case 12: hub.printQueue(std::cout); break;
            }
        } catch (const std::exception& e) {
            std::cout << e.what() << '\n';
        }
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        if (argc > 1 && std::string(argv[1]) == "--demo") runDemo();
        else menuLoop();
    } catch (const std::exception& e) {
        std::cerr << "Fatal: " << e.what() << '\n';
        return 1;
    }
    return 0;
}
