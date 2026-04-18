/**#include "simulator.h"

// Vehicle Implementation
Vehicle::Vehicle(int vid, VehicleType vtype, int aTime, int iID, int lID, int cDur,
    bool cargo)
    : id(vid), type(vtype), arrivalTime(aTime), intersectionID(iID),
    laneID(lID), crossingDuration(cDur), waitingTime(0), cargoFlag(cargo),
    startServiceTime(-1), finishTime(-1) {
}

int Vehicle::getID() const { return id; }
VehicleType Vehicle::getType() const { return type; }
int Vehicle::getArrivalTime() const { return arrivalTime; }
int Vehicle::getIntersectionID() const { return intersectionID; }
int Vehicle::getLaneID() const { return laneID; }
int Vehicle::getCrossingDuration() const { return crossingDuration; }
int Vehicle::getWaitingTime() const { return waitingTime; }
bool Vehicle::hasCargoFlag() const { return cargoFlag; }
void Vehicle::incrementWaitingTime() { waitingTime++; }
void Vehicle::setType(VehicleType t) { type = t; }
void Vehicle::setStartServiceTime(int t) { startServiceTime = t; }
void Vehicle::setFinishTime(int t) { finishTime = t; }

const char* Vehicle::getTypeString() const {
    switch (type) {
    case EV:
        return "EV";
    case PT:
        return "PT";
    case NC:
        return "NC";
    case FV:
        return "FV";
    default:
        return "UNKNOWN";
    }
}

void Vehicle::print() const {
    std::cout << "V" << id << "(" << getTypeString() << ")";
}

// Event Implementation
Event::Event(EventType etype, int ts, int vid, VehicleType nt)
    : type(etype), timestep(ts), vehicleID(vid), newType(nt) {
}

EventType Event::getType() const { return type; }
int Event::getTimestep() const { return timestep; }
int Event::getVehicleID() const { return vehicleID; }
VehicleType Event::getNewType() const { return newType; }

const char* Event::getTypeString() const {
    switch (type) {
    case ARRIVAL:
        return "ARRIVAL";
    case PROMOTION:
        return "PROMOTION";
    case CANCELLATION:
        return "CANCELLATION";
    default:
        return "UNKNOWN";
    }
}

void Event::print() const {
    cout << getTypeString() << "at T" << timestep << "for V" << vehicleID;
}

// Simulator Implementation
Simulator::Simulator() : currentTimestep(0) {}

Simulator::~Simulator() {
    while (!eventQueue.isEmpty()) {
        Event* e;
        eventQueue.dequeue(e);
        delete e;
    }
}

bool Simulator::loadFromFile(const char* filename) {
    ifstream inFile(filename);
    if (!inFile.is_open()) {
        cout << "Fen el file:((((" << filename << endl;
        return false;
    }
    int numVehicles, numEvents;
    inFile >> numVehicles;
    for (int i = 0; i < numVehicles; i++) {
        int id, type, arrivalTime, intersectionID, laneID, crossingDur;
        bool cargoFlag = false;

        inFile >> id >> type >> arrivalTime >> intersectionID >> laneID >>
            crossingDur;

        if (type == 3) {
            int cargo;
            inFile >> cargo;
            cargoFlag = (cargo == 1);
        }
        Vehicle* v = new Vehicle(id, static_cast<VehicleType>(type), arrivalTime,
            intersectionID, laneID, crossingDur, cargoFlag);
        allVehicles.add(v);

        Event* arrivalEvent = new Event(ARRIVAL, arrivalTime, id);
        eventQueue.enqueue(arrivalEvent, arrivalTime);
    }
    inFile >> numEvents;
    for (int i = 0; i < numEvents; i++) {
        int eventType, timestep, vehicleID, newType = 0;
        inFile >> eventType >> timestep >> vehicleID;
        if (eventType == 1) {
            inFile >> newType;
        }

        Event* e = new Event(static_cast<EventType>(eventType), timestep,
            vehicleID, static_cast<VehicleType>(newType));
        eventQueue.enqueue(e, timestep);
    }
    inFile.close();
    cout << "Here we go" << numVehicles << " vehicles and " << numEvents
        << " events." << endl;
    return true;
}

Vehicle* Simulator::findVehicleByID(int id) const { return allVehicles.find(id); }

void Simulator::removeVehicleFromQueue(Queue<Vehicle*>& queue, int vehicleID) {
    Queue<Vehicle*> tempQueue;
    Vehicle* v;
    while (queue.dequeue(v)) {
        if (v->getID() != vehicleID) {
            tempQueue.enqueue(v);
        }
    }
    while (tempQueue.dequeue(v)) {
        queue.enqueue(v);
    }
}

void Simulator::removeVehicleFromPriorityQueue(PriorityQueue<Vehicle*>& queue,
    int vehicleID) {
    PriorityQueue<Vehicle*> tempQueue;
    Vehicle* v;
    while (queue.dequeue(v)) {
        if (v->getID() != vehicleID) {
            tempQueue.enqueue(v, v->getArrivalTime());
        }
    }
    while (tempQueue.dequeue(v)) {
        queue.enqueue(v, v->getArrivalTime());
    }
}

void Simulator::processEvents() {
    Event* e;
    while (eventQueue.peek(e) && e->getTimestep() == currentTimestep) {
        eventQueue.dequeue(e);
        cout << "Processing:";
        printEvent(e);
        cout << endl;

        if (e->getType() == ARRIVAL) {
            Vehicle* v = findVehicleByID(e->getVehicleID());
            if (v) {
                switch (v->getType()) {
                case EV:
                    evQueue.enqueue(v, v->getArrivalTime());
                    break;
                case PT:
                    ptQueue.enqueue(v);
                    break;
                case NC:
                    ncQueue.enqueue(v);
                    break;
                case FV:
                    fvQueue.enqueue(v);
                    break;
                }
                cout << "    -> ";
                printVehicle(v);
                cout << " added to " << v->getTypeString() << " queue\n";
            }
        }
        else if (e->getType() == PROMOTION) {
            Vehicle* v = findVehicleByID(e->getVehicleID());
            if (v && v->getType() == PT) {
                removeVehicleFromQueue(ptQueue, e->getVehicleID());
                v->setType(EV);
                evQueue.enqueue(v, v->getArrivalTime());
                cout << "    -> ";
                printVehicle(v);
                cout << " promoted from PT to EV\n";
            }
        }
        else if (e->getType() == CANCELLATION) {
            Vehicle* v = findVehicleByID(e->getVehicleID());
            if (v) {
                switch (v->getType()) {
                case EV:
                    removeVehicleFromPriorityQueue(evQueue, e->getVehicleID());
                    break;
                case PT:
                    removeVehicleFromQueue(ptQueue, e->getVehicleID());
                    break;
                case NC:
                    removeVehicleFromQueue(ncQueue, e->getVehicleID());
                    break;
                case FV:
                    removeVehicleFromQueue(fvQueue, e->getVehicleID());
                    break;
                }
                cancelledVehicles.enqueue(v);
                cout << "   -> ";
                printVehicle(v);
                cout << " cancelled and removed\n";
            }
        }
        delete e;
    }
}

void Simulator::printVehicle(Vehicle* v) const {
    if (v)
        v->print();
}

void Simulator::printEvent(Event* e) const {
    if (e)
        e->print();
}

void Simulator::printQueue(Queue<Vehicle*>& queue) const {
    Node<Vehicle*>* curr = queue.getFront();
    while (curr) {
        printVehicle(curr->data);
        cout << " ";
        curr = curr->next;
    }
}

void Simulator::printPriorityQueue(PriorityQueue<Vehicle*>& queue) const {
    PriorityNode<Vehicle*>* curr = queue.getFront();
    while (curr) {
        printVehicle(curr->data);
        cout << " ";
        curr = curr->next;
    }
}

void Simulator::printQueueState() {
    cout << "  Queue States:" << endl;
    cout << " EV Queue [" << evQueue.size() << "]:" << endl;
    printPriorityQueue(evQueue);
    cout << "*" << endl;
    cout << " PT Queue [" << ptQueue.size() << "]:" << endl;
    printQueue(ptQueue);
    cout << "*" << endl;
    cout << "NC Queue [" << ncQueue.size() << "]:" << endl;
    printQueue(ncQueue);
    cout << " * " << endl;
    cout << "FV Queue[" << fvQueue.size() << "]:" << endl;
    printQueue(fvQueue);
    cout << " * " << endl;
    cout << endl;
}

bool Simulator::isSimulationComplete() { return eventQueue.isEmpty(); }

void Simulator::run() {
    while (!isSimulationComplete()) {
        cout << " el Timestep" << currentTimestep << ":\n";
        processEvents();
        printQueueState();
        cout << endl;
        currentTimestep++;

        if (currentTimestep > 100) {
            cout << "Simulation timeout at timestep 100\n";
            break;
        }
    }
    cout << "timesteps:" << currentTimestep << endl;
    cout << "Cancelled vehicles: " << cancelledVehicles.size() << endl;
}*/