# Two-Lane Nagel–Schreckenberg Traffic System

This project implements an integrated traffic system based on a two-lane Nagel–Schreckenberg model, combined with atomic DEVS components for vehicle generation, traffic-light control, and intersection handling.

## Overview

This project models and simulates a **two-lane traffic system** using the **Nagel–Schreckenberg (NaSch) model** within the **Cell-DEVS** formalism of the **Cadmium** simulation framework, integrated with atomic DEVS components.

Traffic congestion is an important issue in transportation systems, especially on roads where many vehicles move in the same direction and must respond to the available space ahead. This project focuses on representing how vehicles accelerate, brake, change lanes, and interact with each other along a two-lane road, and how they are then processed by a signalized intersection.

The road is modeled as a two-dimensional cell space (two lanes × N positions), where each cell represents a position on the road. Each cell may either be empty or occupied by a vehicle. Vehicles follow NaSch-style update rules based on their speed, the distance to the vehicle ahead, and the availability of the adjacent lane. Vehicles reaching the end of the road are passed to an atomic **Intersection** model, whose behavior is driven by an atomic **Traffic Light** model.

## Objective

The objective of this project is to simulate two-lane traffic behavior and to observe how the vehicle arrival rate affects flow, lane-change behavior, and intersection performance under two conditions:

- **Low-demand traffic** (λ = 0.2 vehicles/s)
- **High-demand traffic** (λ = 0.8 vehicles/s)

## Model Description

The system combines a Cell-DEVS road with atomic DEVS components:

- **Car Generator (atomic DEVS):** generates vehicles at rate λ and feeds them into the road.
- **Cell-DEVS road (two-lane NaSch):** handles vehicle movement and lane changes.
- **Intersection (atomic DEVS):** processes vehicles exiting the road.
- **Traffic Light (atomic DEVS):** provides phase (color) information to the Intersection.

In the two-lane NaSch model:

- The road is divided into discrete cells arranged in two parallel lanes.
- Each cell can contain at most one vehicle.
- Each vehicle has a discrete speed and a maximum allowed speed.
- Each cell updates its state based on a Moore neighborhood of range η = 5.
- A **pulling logic** is used: each empty cell checks whether a vehicle from a neighboring position (same lane or adjacent lane) should move into it, which prevents collisions, illegal overtaking, and duplication.

At each simulation step, a vehicle follows these rules:

1. **Acceleration:** A vehicle increases its velocity by 1 unit, up to its maximum allowed velocity.
2. **Deceleration (gap check):** If the distance to the next vehicle ahead is smaller than the current velocity, the vehicle slows down to avoid collision.
3. **Lane change:** If the vehicle is blocked and the adjacent lane is clear (both ahead and alongside), it changes lanes; otherwise it stays in its current lane at the reduced speed.
4. **Movement:** Each vehicle moves forward according to its updated velocity.

When a vehicle moves beyond the end of the grid (x ≥ 47), it is passed through the `carExit` port to the Intersection, which processes it according to the current traffic-light phase.

Although the rules are simple, the model captures important traffic behaviors such as:

- Traffic density effects
- Smooth traffic flow in low demand
- Lane-change dynamics
- Congestion formation and stop-and-go waves in high demand


## Requirements

- Cadmium / C++
- nlohmann/json

## How to Run

To build the project, run:

```bash
source build_sim.sh
```

To run the scenario:

```bash
./bin/nasch_model config/example_few/naschVisualization_config.json
```


**Note:** To switch between scenarios, make sure that the parameters of the other scenario are commented out in the code in generatorCellCoupled.hpp before running.

## Output Files

After running the simulation, `main.cpp` parses the raw simulation log and produces two separate output files:

- `nasch_log.csv` — Cell-DEVS grid updates, used by the Web Viewer for visualization.
- `intersection_log.csv` — Intersection output data (vehicles leaving the system), used for analysis.

## Visualization Notes

Open: https://devssim.carleton.ca/cell-devs-viewer/

To observe the simulation step by step, place the `nasch_log.csv` file and the `naschVisualization_config.json` file of the scenario you want to view from the `config` folder into the visualization tool.

To see the vehicle movement more smoothly, instead of pressing the **Play** button, drag the slider bar manually.

This makes the vehicle flow appear more realistic and allows you to better observe how the cars move through the road, change lanes, and reach the intersection.