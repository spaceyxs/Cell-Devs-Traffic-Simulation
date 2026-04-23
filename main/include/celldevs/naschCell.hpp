#ifndef NASCHCELL_HPP_
#define NASCHCELL_HPP_

#include <cmath>
#include <algorithm>
#include <random>
#include <nlohmann/json.hpp>
#include <cadmium/modeling/celldevs/grid/cell.hpp>
#include <cadmium/modeling/celldevs/grid/config.hpp>
#include "cadmium/modeling/devs/atomic.hpp"
#include "naschState.hpp"
#include "../data_structures/cars.hpp"

using namespace cadmium;
using namespace cadmium::celldevs;

//! Nasch traffic cell.
class nasch : public GridCell<naschState, double> {
    
public:
    std::vector<int> myId;
    Port<Cars> carIn;
    Port<Cars> carOut;
    nasch(const std::vector<int>& id, 
          const std::shared_ptr<const GridCellConfig<naschState, double>>& config)
        : GridCell<naschState, double>(id, config), myId(id) {     
            
            if (id[0] == 0) {
                carIn = addInPort<Cars>("carIn");
            }
            if (id[0] >= 47) { // last indexes
                carOut = addOutPort<Cars>("carOut");
            }
        }
    
    // Accept new cars from generator   
    void externalTransition(double e) override {
        GridCell<naschState, double>::externalTransition(e);

        if (myId[0] != 0) return; 

        if (carIn->getBag().empty()) return; 

        Cars c = carIn->getBag().back();
        if (!state.hasVehicle) {
            state.hasVehicle = true;
            state.vehicleState.speed = c.speed;
            state.vehicleState.vehicleType = -1; 
        }
    }
    // Send cars to intersection
    void output() override { 
        GridCell<naschState, double>::output();

        
        if (myId[0] >= 47 && state.hasVehicle && state.vehicleState.vehicleType != -1) {
            
            int myPos = myId[0];
            int speed = state.vehicleState.speed;

            if (speed > 0 && (myPos + speed) > 49) {
                carOut->addMessage(Cars(state.vehicleState.vehicleType, speed));
            }
        }
    }

    [[nodiscard]] naschState localComputation(naschState state,
        const std::unordered_map<std::vector<int>, NeighborData<naschState, double>>& neighborhood) const override {
        if (state.hasVehicle && state.vehicleState.vehicleType == -1) {
            state.vehicleState.vehicleType = 0; 
            return state;
        }
        
        bool carLeaves = false;
        bool carArrives = false;
        int arrivingSpeed = -1;
        int arrivingType = 0;

        int myPos = myId[0];
        int myLane = myId[1];
        int otherLane = (myLane == 0) ? 1 : 0; 

        // 1. Pulling logic: empty cell checks for incoming cars
        if (!state.hasVehicle) {
            bool switchLane = false;

            // Try lane change from adjacent lane
            for (const auto& [nId, nData] : neighborhood) {
                int nPos = nId[0];
                int nLane = nId[1];

                if (nPos == myPos && nLane == otherLane && nData.state->hasVehicle) {
                    int nSpeed = nData.state->vehicleState.speed;
                    int frontCarPos = -1;
                    int frontCarSpeed = 0;
                    
                    //Find car ahead
                    for (const auto& [checkId, checkData] : neighborhood) {
                        int checkPos = checkId[0];
                        if (checkId[1] == otherLane && checkPos > myPos && checkData.state->hasVehicle) {
                            if (frontCarPos == -1 || checkPos < frontCarPos) { 
                                frontCarPos = checkPos; 
                                frontCarSpeed = checkData.state->vehicleState.speed; 
                            }
                        }
                    }
                    
                    int tempV = nSpeed;
                    if (frontCarPos != -1) {
                        if (myPos + tempV >= frontCarPos + frontCarSpeed) {
                            tempV = frontCarSpeed;
                        }
                        int gap = frontCarPos - myPos - 1;
                        if (tempV > gap){
                          tempV = gap;  
                        } 
                        if (tempV < 0){
                         tempV = 0;   
                        } 
                        
                    }
                    
                    // Pull car if blocked and target lane is clear
                    bool blocked = (frontCarPos != -1) && (tempV < nSpeed || tempV == 0);
                    if (blocked) {
                        bool myLaneClear = true;
                        for (const auto& [tId, tData] : neighborhood) {
                            if (tId[1] == myLane && tData.state->hasVehicle) {
                                if (tId[0] >= myPos - 3 && tId[0] <= myPos + nSpeed) {
                                    myLaneClear = false; 
                                    break;
                                }
                            }
                        }
                        
                        if (myLaneClear) {
                            carArrives = true;
                            arrivingSpeed = nSpeed; 
                            arrivingType = nData.state->vehicleState.vehicleType;
                            switchLane = true;
                            break;
                        }
                    }
                }
            }

            // B. Try to pull car from the same lane
            if (!switchLane) {
                int bestNeighborPos = -1;
                
                for (const auto& [nId, nData] : neighborhood) {
                    int nPos = nId[0];
                    int nLane = nId[1];

                    if (nLane == myLane && nPos < myPos && nData.state->hasVehicle) {
                        int nSpeed = nData.state->vehicleState.speed;
                        int frontCarPos = -1;
                        int frontCarSpeed = 0;
                        
                        // Check car ahead
                        for (const auto& [checkId, checkData] : neighborhood) {
                            int checkPos = checkId[0];
                            if (checkId[1] == myLane && checkPos > nPos && checkData.state->hasVehicle) {
                                if (frontCarPos == -1 || checkPos < frontCarPos) { 
                                    frontCarPos = checkPos; 
                                    frontCarSpeed = checkData.state->vehicleState.speed; 
                                }
                            }
                        }
                        
                        // Calculate temp speed 
                        int tempV = nSpeed;
                        if (frontCarPos != -1) {
                            if (nPos + tempV >= frontCarPos + frontCarSpeed) {
                                tempV = frontCarSpeed;
                            }
                            int gap = frontCarPos - nPos - 1;
                            if (tempV > gap) {
                              tempV = gap;  
                            }
                            if (tempV < 0){
                                tempV = 0;
                            }
                        }

                        // Klonlamayı Önleme: Araba şerit değiştirecekse onu yoksay
                        bool blocked = (frontCarPos != -1) && (tempV < nSpeed || tempV == 0);
                        bool willChangeLanes = false;
                        
                        if (blocked) {
                            bool otherLaneClear = true;
                            for (const auto& [tId, tData] : neighborhood) {
                                if (tId[1] == otherLane && tData.state->hasVehicle) {
                                    if (tId[0] >= nPos - 3 && tId[0] <= nPos + nSpeed) { 
                                        otherLaneClear = false; break; 
                                    }
                                }
                            }
                            if (otherLaneClear) willChangeLanes = true;
                        }

                        // Calc distance for the incoming car
                        int distance = myPos - nPos;
                        
                        // Does the car land exactly on this cell?
                        if (!willChangeLanes && tempV == distance && tempV > 0) {
                            if (nPos > bestNeighborPos) {
                                bestNeighborPos = nPos;
                                carArrives = true;
                                arrivingSpeed = tempV;
                                arrivingType = nData.state->vehicleState.vehicleType;
                            }
                        }
                    }
                }
            }
        } 
        
        // 2. Occupied-cell logic: If the cell has a vehicle, calculate its next move.
        else {
            int currentV = state.vehicleState.speed;
            int frontCarPos = -1;
            int frontCarSpeed = 0;
            
            // Finding closest car front of my car 
            for (const auto& [nId, nData] : neighborhood) {
                int neighborPos = nId[0];
                if (nId[1] == myLane && nData.state->hasVehicle && neighborPos > myPos) {
                    if (frontCarPos == -1 || neighborPos < frontCarPos) { 
                        frontCarPos = neighborPos; 
                        frontCarSpeed = nData.state->vehicleState.speed; 
                    }
                }
            }
            
            // Braking logic
            int tempV = currentV;
            if (frontCarPos != -1) {
                if (myPos + tempV >= frontCarPos + frontCarSpeed) {
                    tempV = frontCarSpeed;
                }
                int gap = frontCarPos - myPos - 1;
                if (tempV > gap){
                    tempV = gap;
                } 

                if (tempV < 0){
                   tempV = 0; 
                } 
            }

            // Check if blocked and can change lane
            bool blocked = (frontCarPos != -1) && (tempV < currentV || tempV == 0);
            bool changingLanes = false;

            if (blocked) {
                bool otherLaneClear = true;
                for (const auto& [tId, tData] : neighborhood) {
                    if (tId[1] == otherLane && tData.state->hasVehicle) {
                        if (tId[0] >= myPos - 3 && tId[0] <= myPos + currentV) { 
                            otherLaneClear = false; break; 
                        }
                    }
                }
                if (otherLaneClear) changingLanes = true;
            }

            if (changingLanes) {
                carLeaves = true;
            } else {
                state.vehicleState.speed = tempV;
                if (tempV > 0) carLeaves = true; 
            }
        }

        // Make cell empty if car leaves
        if (carLeaves) {
            state.hasVehicle = false;
            state.vehicleState.speed = -1;
            state.vehicleState.vehicleType = 0;
        }

        // Put new car in cell if one arrives
        if (carArrives) {
            state.hasVehicle = true;
            state.vehicleState.speed  = arrivingSpeed;
            state.vehicleState.vehicleType = arrivingType;
        }

        return state;
    }

    [[nodiscard]] double outputDelay(const naschState& state) const override {
        return 1.;
    }
};

#endif // NASCHCELL_HPP_