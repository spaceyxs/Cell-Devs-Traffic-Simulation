#include "nlohmann/json.hpp"
#include <cadmium/simulation/logger/csv.hpp>
#include <cadmium/simulation/root_coordinator.hpp>
#include <string>
#include "include/top.hpp"

using namespace cadmium;

int main(int argc, char** argv) {
    if (argc < 2) {
		std::cout << "Program used with wrong parameters. The program must be invoked as follows:";
        std::cout<< argv[0] << " SCENARIO_CONFIG.json [MAX_SIMULATION_TIME (default 500)]\n";
        return -1;
    }

    std::string configFilePath = argv[1];
    double simTime = (argc > 2) ? std::stod(argv[2]) : 100;

    auto model = std::make_shared<TopCoupled>("top", configFilePath);

    // 1. Simülasyonu çalıştır ve BÜTÜN çıktıları intersection_out.csv'ye yaz (İstediğin gibi)
    auto rootCoordinator = RootCoordinator(model);
    rootCoordinator.setLogger<CSVLogger>("intersection_out.csv", ";");
    rootCoordinator.start();
    rootCoordinator.simulate(simTime);
    rootCoordinator.stop();
    
    // =========================================================================
    // 2. Log Parser
    // 
    {
        
        std::ifstream in("intersection_out.csv");
        std::ofstream grid_out("nasch_log.csv"); // Target file gor viewer
        std::string line;

        while (std::getline(in, line)) {
            
            // Ignore 'carOut' port messages to prevent the Web Viewer from crashing
            if (line.find(";carOut;") != std::string::npos) {
                continue; 
            }
            // Extract only the headers and cellular coordinate data for visualization
            if (line.rfind("sep=", 0) == 0 
                || line.rfind("time;", 0) == 0 
                || line.find(";(") != std::string::npos) {
                grid_out << line << "\n"; 
            }
        }
        
        in.close();
        grid_out.close();
        
        std::cout << "Cleaned nasch_log.csv for Cell-DEVS viewer\n";
    }

    return 0;
}