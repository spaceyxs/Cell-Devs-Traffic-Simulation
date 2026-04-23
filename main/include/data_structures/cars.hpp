#ifndef CARS_HPP
#define CARS_HPP
 
#include <iostream>
 
struct Cars {
    int model_id;
    int speed;
 
    Cars() : model_id(0), speed(1) {}
    explicit Cars(int id, int spd) : model_id(id), speed(spd) {}
 
    friend std::ostream& operator<<(std::ostream& os, const Cars& car) {
        os << "{id:" << car.model_id << ", speed:" << car.speed << "}";
        return os;
    }
};
 
#endif