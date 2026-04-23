#ifndef GENERATOR_CELL_COUPLED_HPP
#define GENERATOR_CELL_COUPLED_HPP

#include <cadmium/modeling/celldevs/grid/coupled.hpp>
#include "atomics/car_generator.hpp"
#include "celldevs/naschCell.hpp"

using namespace cadmium;
using namespace cadmium::celldevs;


// Helper function to instantiate 'nasch' cells from the configuration (from )
inline std::shared_ptr<GridCell<naschState, double>> addGridCell(
    const coordinates& cellId,
    const std::shared_ptr<const GridCellConfig<naschState, double>>& cellConfig)
{
    if (cellConfig->cellModel == "nasch"){
        return std::make_shared<nasch>(cellId, cellConfig);
    }
        
    throw std::bad_typeid();
}

// Coupled model with the grid and the external car generator
struct generatorCellCoupled : public GridCellDEVSCoupled<naschState, double> {
    Port<Cars> carExit;
    generatorCellCoupled(const std::string& id, const std::string& configFilePath)
        : GridCellDEVSCoupled<naschState, double>(id, addGridCell, configFilePath)
    {
        carExit = addOutPort<Cars>("carExit");
        buildModel();
        //auto carGen = addComponent<CarGenerator>("car_generator", 0.2);
        auto carGen = addComponent<CarGenerator>("car_generator", 0.8);

   
        for (const auto& comp : this->getComponents()) {
            
            if (auto nCell = std::dynamic_pointer_cast<nasch>(comp.second)) {
             
                if (nCell->myId[0] == 0 && nCell->myId[1] == 0) {
                    addCoupling(carGen->carExit, nCell->carIn);
                }
                
               
                if (nCell->myId[0] >= 47) {
                    addCoupling(nCell->carOut, carExit);
                }
            }
        }
    }
};

#endif