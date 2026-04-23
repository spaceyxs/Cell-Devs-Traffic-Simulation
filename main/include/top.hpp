#ifndef TOP_HPP
#define TOP_HPP

#include <string>
#include <memory>
#include "cadmium/modeling/devs/coupled.hpp"

// Kendi Modellerimiz
#include "generatorCellCoupled.hpp"
#include "atomics/traffic_light.hpp"
#include "atomics/intersection.hpp"

using namespace cadmium;

struct TopCoupled : public Coupled {
    Port<Cars> topOut;

    TopCoupled(const std::string& id, const std::string& configFilePath) : Coupled(id) {
        
        topOut = addOutPort<Cars>("top_out");

        auto road_system = addComponent<generatorCellCoupled>("road_system", configFilePath);
        auto light = addComponent<TrafficLight>("traffic_light");
        auto intersection = addComponent<Intersection>("intersection");

        addCoupling(road_system->carExit, intersection->inCar);
        addCoupling(light->outColor, intersection->inColor);
        addCoupling(intersection->outCar, topOut);
    
    }
};

#endif // TOP_HPP