#ifndef CAR_GENERATOR_HPP
#define CAR_GENERATOR_HPP

#include <iostream>
#include <random>
#include <string>
#include <cmath>
#include <algorithm>
#include "cadmium/modeling/devs/atomic.hpp"
#include "../data_structures/cars.hpp"


using namespace cadmium;
struct GeneratorState {
    int count;
    int nextSpeed;
    std::default_random_engine generator;
    std::exponential_distribution<double> distribution;
    std::uniform_int_distribution<int> speedDist;
    double sigma;
    
    explicit GeneratorState(double lambda)
    : count(0), nextSpeed(1), distribution(lambda), speedDist(0, 1), sigma(0.0) {}
};

#ifndef NO_LOGGING
std::ostream& operator<<(std::ostream &out, const GeneratorState& state) {
    out << "{car_count: " << state.count << ", next_speed: " << state.nextSpeed << "}";
    return out;
}
#endif

// Atomic Model: Car Generator that creates car with exponential distribution.
class CarGenerator : public Atomic<GeneratorState> {
public:
    Port<Cars> carExit;

    CarGenerator(const std::string& id, double lambda)
        : Atomic<GeneratorState>(id, GeneratorState(lambda)) {
        carExit = addOutPort<Cars>("carExit");
    }

    void internalTransition(GeneratorState& state) const override {
        state.count++;
        state.nextSpeed = (state.speedDist(state.generator) == 0) ? 1 : 3;
        //Set sigma with expo dist
        double raw = state.distribution(state.generator);
        state.sigma = std::ceil(raw);   // round
        if (state.sigma < 1.0) state.sigma = 1.0; 
        //state.sigma = state.distribution(state.generator);
        
    }

	void externalTransition(GeneratorState& state, double e) const override {}
    
    void output(const GeneratorState& state) const override {
        carExit->addMessage(Cars(state.count, state.nextSpeed));
    }

    [[nodiscard]] double timeAdvance(const GeneratorState& state) const override {     
        return state.sigma;
    }
};

#endif 