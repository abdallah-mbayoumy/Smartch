# Smart Traffic Management System

A C++ simulation project that models a multi-intersection urban traffic control system. The system manages vehicle queues, traffic signals, accidents, road closures, and automatic vehicle promotions/cancellations using custom-built data structures.

---

## Project Structure

```
traffic-management/
├── main.cpp          # Entry point
├── simulator.h       # All class declarations and data structures
├── simulator.cpp     # Full implementation
├── test.cpp          # Earlier prototype (v1)
├── test2.cpp         # Intermediate prototype (v2)
└── README.md
```

---

## Features

- **Multi-intersection simulation** with configurable lanes per intersection
- **4 vehicle types** with different priority levels: EV, PT, NC, FV
- **5 event types**: Arrival, Promotion, Cancellation, Accident, Road Closure
- **3 simulation modes**: Interactive, Step-by-Step, Silent
- **Traffic light management** with configurable switching cost and cooldown
- **Auto-promotion** of PT vehicles that wait too long
- **Auto-cancellation** of NC vehicles that exceed waiting thresholds
- **Rerouting system** for redirecting vehicles when an intersection or lane is blocked
- **Statistics generation** with output file

---

## Data Structures

All data structures are implemented from scratch using templates — no STL containers are used.

| Structure | Used For |
|---|---|
| `Queue<T>` | PT, NC, FV vehicle queues; completed/cancelled vehicle tracking |
| `PriorityQueue<T>` | EV vehicle queue (sorted by priority); event scheduling |
| `LinkedList<T>` | Master vehicle registry (`allVehicles`) |
| `Node<T>` | Internal node for Queue and LinkedList |
| `PriorityNode<T>` | Internal node for PriorityQueue |

---

## Classes

### `Vehicle`
Represents a vehicle in the system. Stores arrival time, intersection ID, lane ID, crossing duration, waiting time, and crossing state.

**Types (VehicleType enum):**
- `EV` (0) — Emergency Vehicle. Highest priority; uses a priority queue sorted by `computePriority()`.
- `PT` (1) — Public Transport. FIFO queue; can be promoted to EV after waiting too long.
- `NC` (2) — Normal Car. FIFO queue; auto-cancelled if waiting time exceeds threshold.
- `FV` (3) — Freight Vehicle. FIFO queue; locks its lane while crossing.

### `Event`
Represents a simulation event loaded from the input file.

**Types (EventType enum):**
- `ARRIVAL` — Vehicle arrives and joins its queue.
- `PROMOTION` — PT vehicle is promoted to EV.
- `CANCELLATION` — Vehicle is removed from its queue.
- `ACCIDENT` — Closes a specific lane for a given duration.
- `ROAD_CLOSURE` — Closes an entire intersection for a given duration.

### `Lane`
Manages the four vehicle queues (EV, PT, NC, FV) for a single lane. Tracks closure state, lock state (for FV crossing), and the currently crossing vehicle.

**Service priority within a lane:** EV → PT → FV → NC

### `TrafficLight`
Controls which lane has the green signal at an intersection. Enforces a configurable switch cost (cooldown) between signal changes.

### `Intersection`
Groups multiple lanes under one traffic light. Handles:
- Selecting the next green lane based on queue priorities
- Starting service for the front vehicle of the active green lane
- Updating crossing timers and completing vehicles
- Incrementing waiting times for all queued vehicles

### `ReroutingSystem`
An adjacency-list graph (implemented without STL) that maps intersections to their neighbors. When a vehicle arrives at a closed intersection or lane, it is redirected to the nearest available adjacent intersection with a configurable waiting penalty applied.

### `TrafficControlCenter (TCC)`
The central controller. Owns all intersections and coordinates:
- Processing all event types
- Auto-promotion and auto-cancellation checks each timestep
- Statistics accumulation
- Output file generation

### `UI`
Handles all console I/O, including mode selection, file name prompts, per-timestep state display, and final statistics printing.

### `Simulator`
The top-level orchestrator. Owns the global event priority queue, calls `TCC` and `UI`, and drives the main simulation loop.

---

## Input File Format

```
<numIntersections> <switchingCost> <autoPromoteThreshold> <cancelThreshold>
<ON|OFF>              ← rerouting flag
[adjacency map if ON]
<numEvents>
A <TYPE> <arrivalTime> <id> <intersectionID> <laneID> <crossingDur> [priority if EV]
P <timestep> <vehicleID>
X <timestep> <vehicleID>
ACC <timestep> <intersectionID> <laneID> <duration>
RC <timestep> <intersectionID> <duration>
```

**Example:**
```
2 1 10 20
OFF
8
A EV 0 1 1 2 5
A PT 0 2 1 2 3
A NC 1 1 2 3
A FV 2 2 2 4
P 5 2
X 3 3
ACC 4 1 2 3
RC 6 2 5
```

---

## Output File Format

```
CT  ID  AT  WT  XD  TYPE  INT  LN
<completionTime> <id> <arrivalTime> <waitingTime> <crossingDuration> <type> <intersection> <lane>
...
-- <id> <arrivalTime> <waitingTime> <crossingDuration> <type> <int> <lane> CANCELED

Total Vehicles: ...
Average WT (all): ...
Signal Switches: ...
Peak Queue Length: ...
Most Delayed Vehicle: ...
```

---

## Simulation Loop (per timestep)

1. **Process events** in priority order: Cancellations → Promotions → Accidents/Road Closures → Arrivals
2. **Auto-promote** PT vehicles exceeding `autoPromoteThreshold`
3. **Auto-cancel** NC vehicles exceeding `cancelThreshold`
4. **Update intersections**: check closures, advance crossing timers, decrement signal cooldown
5. **Select green lane** and **start service** for the next eligible vehicle
6. **Increment waiting times** for all queued vehicles
7. **Print state** (if not Silent mode)
8. **Advance timestep**

Simulation ends when the event queue is empty and no vehicles remain in any intersection.

---

## How to Build and Run

```bash
# Compile
g++ -std=c++17 -o traffic main.cpp simulator.cpp

# Run
./traffic
```

You will be prompted to:
1. Select a simulation mode (Interactive / Step-by-Step / Silent)
2. Enter the input file name (default: `input.txt`)
3. Enter the output file name (default: `output.txt`)

---

## Simulation Modes

| Mode | Behavior |
|---|---|
| **Interactive** | Displays full intersection state each timestep; waits for Enter key before advancing |
| **Step-by-Step** | Displays full state each timestep; advances automatically |
| **Silent** | No per-timestep output; runs to completion and writes the output file |

---

## Configuration Parameters

| Parameter | Description |
|---|---|
| `numIntersections` | Number of intersections in the simulation (1–100) |
| `switchingCost` | Timesteps the traffic light must wait after switching (0–10) |
| `autoPromoteThreshold` | Waiting time after which a PT vehicle is promoted to EV |
| `cancelThreshold` | Waiting time after which an NC vehicle is auto-cancelled |
| `reroutingPenalty` | Extra waiting timesteps added to a rerouted vehicle (hardcoded: 2) |

---

## Statistics Tracked

- Total vehicles by type (EV, PT, NC, FV)
- Completed and cancelled vehicle counts
- Manual and auto promotions / cancellations
- Average waiting time (overall and per type)
- Average crossing duration
- Signal switch count
- Peak queue length
- Most delayed vehicle (ID and waiting time)
- Accident and road closure counts

---

## Design Notes

- All data structures (Queue, PriorityQueue, LinkedList) are generic templates with no STL dependency.
- The `ReroutingSystem` uses a hand-rolled singly-linked adjacency list instead of `std::map` or `std::vector`.
- Memory management is manual throughout; destructors clean up all heap-allocated nodes and objects.
- The simulation enforces a timeout at timestep 1000 to prevent infinite loops on malformed input.
- FV vehicles lock their lane for the entire duration of crossing to simulate wide-load behavior.
- EV priority is computed as `(priorityValue * 2) - waitingTime`, meaning higher-priority EVs are served first but waiting time gradually increases their urgency.
