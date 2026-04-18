#define _CRT_SECURE_NO_WARNINGS
#include "simulator.h"
#include <cstring>

// VEHICLE IMPLEMENTATION

Vehicle::Vehicle(int vid, VehicleType vtype, int aTime, int iID, int lID, int cDur, int prio, bool cargo)
    : id(vid), type(vtype), originalType(vtype), arrivalTime(aTime), intersectionID(iID),
    laneID(lID), crossingDuration(cDur), waitingTime(0), startServiceTime(-1),
    finishTime(-1), remainingCrossingTime(cDur), cargoFlag(cargo), isCrossing(false),
    isCanceled(false), priorityValue(prio) {
}

int Vehicle::getID() const { return id; }
VehicleType Vehicle::getType() const { return type; }
VehicleType Vehicle::getOriginalType() const { return originalType; }
int Vehicle::getArrivalTime() const { return arrivalTime; }
int Vehicle::getIntersectionID() const { return intersectionID; }
int Vehicle::getLaneID() const { return laneID; }
int Vehicle::getCrossingDuration() const { return crossingDuration; }
int Vehicle::getWaitingTime() const { return waitingTime; }
int Vehicle::getStartServiceTime() const { return startServiceTime; }
int Vehicle::getFinishTime() const { return finishTime; }
int Vehicle::getRemainingCrossingTime() const { return remainingCrossingTime; }
bool Vehicle::hasCargoFlag() const { return cargoFlag; }
bool Vehicle::getIsCrossing() const { return isCrossing; }
bool Vehicle::getIsCanceled() const { return isCanceled; }
int Vehicle::getPriorityValue() const { return priorityValue; }

void Vehicle::incrementWaitingTime() { waitingTime++; }
void Vehicle::setType(VehicleType t) { type = t; }
void Vehicle::setStartServiceTime(int t) { startServiceTime = t; }
void Vehicle::setFinishTime(int t) { finishTime = t; }
void Vehicle::setIsCrossing(bool crossing) { isCrossing = crossing; }
void Vehicle::setIsCanceled(bool canceled) { isCanceled = canceled; }
void Vehicle::decrementRemainingCrossingTime() { if (remainingCrossingTime > 0) remainingCrossingTime--; }
void Vehicle::setIntersectionID(int intID) { intersectionID = intID; }
void Vehicle::setLaneID(int lnID) { laneID = lnID; }

const char* Vehicle::getTypeString() const {
    switch (type) {
    case EV: return "EV";
    case PT: return "PT";
    case NC: return "NC";
    case FV: return "FV";
    default: return "UNKNOWN";
    }
}

void Vehicle::print() const {
    cout << "V" << id << "(" << getTypeString() << ")";
}

// EVENT IMPLEMENTATION

Event::Event(EventType etype, int ts, int vid, VehicleType nt, int intID, int lnID, int dur)
    : type(etype), timestep(ts), vehicleID(vid), newType(nt),
    intersectionID(intID), laneID(lnID), duration(dur) {
}

EventType Event::getType() const { return type; }
int Event::getTimestep() const { return timestep; }
int Event::getVehicleID() const { return vehicleID; }
VehicleType Event::getNewType() const { return newType; }
int Event::getIntersectionID() const { return intersectionID; }
int Event::getLaneID() const { return laneID; }
int Event::getDuration() const { return duration; }

const char* Event::getTypeString() const {
    switch (type) {
    case ARRIVAL: return "A";
    case PROMOTION: return "P";
    case CANCELLATION: return "X";
    case ACCIDENT: return "ACC";
    case ROAD_CLOSURE: return "RC";
    default: return "UNKNOWN";
    }
}

void Event::print() const {
    cout << getTypeString() << " at T" << timestep;
    if (vehicleID >= 0) cout << " for V" << vehicleID;
    if (intersectionID >= 0) cout << " at Int" << (intersectionID + 1);
    if (laneID >= 0) cout << " Lane" << (laneID + 1);
}

// LANE IMPLEMENTATION

Lane::Lane(int id) : laneID(id), isClosed(false), closureEndTime(-1),
currentCrossingVehicle(nullptr), isLocked(false) {
}

int Lane::getID() const { return laneID; }
bool Lane::getIsClosed() const { return isClosed; }
bool Lane::getIsLocked() const { return isLocked; }

void Lane::setClosed(bool closed, int endTime) {
    isClosed = closed;
    closureEndTime = endTime;
}

void Lane::checkClosureEnd(int currentTime) {
    if (isClosed && closureEndTime != -1 && currentTime >= closureEndTime) {
        isClosed = false;
        closureEndTime = -1;
    }
}

void Lane::addVehicle(Vehicle* v) {
    if (!v) return;

    switch (v->getType()) {
    case EV:
        evQueue.enqueue(v, v->computePriority());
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
}

Vehicle* Lane::getNextVehicle() {
    Vehicle* v = nullptr;

    if (!evQueue.isEmpty()) {
        evQueue.dequeue(v);
    }
    else if (!ptQueue.isEmpty()) {
        ptQueue.dequeue(v);
    }
    else if (!fvQueue.isEmpty()) {
        fvQueue.dequeue(v);
    }
    else if (!ncQueue.isEmpty()) {
        ncQueue.dequeue(v);
    }

    return v;
}

bool Lane::hasVehicles() const {
    return !evQueue.isEmpty() || !ptQueue.isEmpty() || !ncQueue.isEmpty() || !fvQueue.isEmpty();
}

int Lane::getTotalVehicleCount() const {
    return evQueue.size() + ptQueue.size() + ncQueue.size() + fvQueue.size();
}

void Lane::removeVehicle(int vehicleID) {
    PriorityQueue<Vehicle*> tempEV;
    Vehicle* v;
    while (evQueue.dequeue(v)) {
        if (v->getID() != vehicleID) {
            tempEV.enqueue(v, v->getPriorityValue());
        }
    }
    while (tempEV.dequeue(v)) {
        evQueue.enqueue(v, v->getPriorityValue());
    }

    Queue<Vehicle*> tempPT, tempNC, tempFV;
    while (ptQueue.dequeue(v)) {
        if (v->getID() != vehicleID) {
            tempPT.enqueue(v);
        }
    }
    while (tempPT.dequeue(v)) {
        ptQueue.enqueue(v);
    }

    while (ncQueue.dequeue(v)) {
        if (v->getID() != vehicleID) {
            tempNC.enqueue(v);
        }
    }
    while (tempNC.dequeue(v)) {
        ncQueue.enqueue(v);
    }

    while (fvQueue.dequeue(v)) {
        if (v->getID() != vehicleID) {
            tempFV.enqueue(v);
        }
    }
    while (tempFV.dequeue(v)) {
        fvQueue.enqueue(v);
    }
}

Vehicle* Lane::getCurrentCrossingVehicle() const {
    return currentCrossingVehicle;
}

void Lane::setCurrentCrossingVehicle(Vehicle* v) {
    currentCrossingVehicle = v;
}

void Lane::lockLane() {
    isLocked = true;
}

void Lane::unlockLane() {
    isLocked = false;
}

void Lane::printQueues(UI* ui) const {
    if (ui) {
        ui->printLaneInfo(laneID, isClosed, isLocked,
            evQueue.size(), ptQueue.size(), ncQueue.size(), fvQueue.size(),
            currentCrossingVehicle);
    }
}

PriorityQueue<Vehicle*>& Lane::getEVQueue() { return evQueue; }
Queue<Vehicle*>& Lane::getPTQueue() { return ptQueue; }
Queue<Vehicle*>& Lane::getNCQueue() { return ncQueue; }
Queue<Vehicle*>& Lane::getFVQueue() { return fvQueue; }

// TRAFFIC LIGHT IMPLEMENTATION

TrafficLight::TrafficLight(int initialGreen, int switchC)
    : activeGreenLane(initialGreen), switchCost(switchC), switchCooldown(0) {
}

int TrafficLight::getActiveGreenLane() const {
    return activeGreenLane;
}

void TrafficLight::setActiveGreenLane(int laneID) {
    activeGreenLane = laneID;
}

int TrafficLight::getSwitchCost() const {
    return switchCost;
}

bool TrafficLight::canSwitch() const {
    return switchCooldown == 0;
}

void TrafficLight::performSwitch(int newLaneID, Statistics& stats) {
    if (newLaneID != activeGreenLane && canSwitch()) {
        activeGreenLane = newLaneID;
        switchCooldown = switchCost;
        stats.signalSwitches++;
    }
}

void TrafficLight::decrementCooldown() {
    if (switchCooldown > 0) {
        switchCooldown--;
    }
}

// INTERSECTION IMPLEMENTATION

Intersection::Intersection(int iID, int numL, int switchC)
    : id(iID), numLanes(numL), isClosed(false), closureEndTime(-1), busyTime(0) {
    lanes = new Lane * [numLanes];
    for (int i = 0; i < numLanes; i++) {
        lanes[i] = new Lane(i);
    }
    trafficLight = new TrafficLight(0, switchC);
}

Intersection::~Intersection() {
    for (int i = 0; i < numLanes; i++) {
        delete lanes[i];
    }
    delete[] lanes;
    delete trafficLight;
}

int Intersection::getID() const { return id; }
int Intersection::getNumLanes() const { return numLanes; }
int Intersection::getActiveGreenLane() const { return trafficLight->getActiveGreenLane(); }
void Intersection::setActiveGreenLane(int laneID) { trafficLight->setActiveGreenLane(laneID); }
int Intersection::getSwitchCost() const { return trafficLight->getSwitchCost(); }

Lane* Intersection::getLane(int laneID) {
    if (laneID >= 0 && laneID < numLanes) {
        return lanes[laneID];
    }
    return nullptr;
}

bool Intersection::hasVehicles() const {
    for (int i = 0; i < numLanes; i++) {
        if (lanes[i]->hasVehicles() || lanes[i]->getCurrentCrossingVehicle() != nullptr) {
            return true;
        }
    }
    return false;
}

bool Intersection::getIsClosed() const { return isClosed; }

void Intersection::setClosed(bool closed, int endTime) {
    isClosed = closed;
    closureEndTime = endTime;
    if (closed) {
        for (int i = 0; i < numLanes; i++) {
            lanes[i]->setClosed(true, endTime);
        }
    }
}

void Intersection::checkClosureEnd(int currentTime) {
    if (isClosed && closureEndTime != -1 && currentTime >= closureEndTime) {
        isClosed = false;
        closureEndTime = -1;
        for (int i = 0; i < numLanes; i++) {
            lanes[i]->setClosed(false);
        }
    }
}

bool Intersection::canSwitch() const {
    return trafficLight->canSwitch() && !isClosed;
}

void Intersection::performSwitch(int newLaneID, Statistics& stats) {
    if (canSwitch()) {
        trafficLight->performSwitch(newLaneID, stats);
    }
}

void Intersection::decrementCooldown() {
    trafficLight->decrementCooldown();
}

void Intersection::startServiceIfPossible(int currentTime) {
    if (isClosed) return;

    Lane* greenLane = lanes[getActiveGreenLane()];

    if (greenLane->getCurrentCrossingVehicle() != nullptr) {
        return;
    }

    if (greenLane->getIsClosed() || greenLane->getIsLocked()) {
        return;
    }

    Vehicle* v = greenLane->getNextVehicle();
    if (v != nullptr) {
        v->setStartServiceTime(currentTime);
        v->setIsCrossing(true);
        greenLane->setCurrentCrossingVehicle(v);

        if (v->getType() == FV) {
            greenLane->lockLane();
        }
    }
}

void Intersection::updateCrossingVehicles(int currentTime, Queue<Vehicle*>& completedList) {
    for (int i = 0; i < numLanes; i++) {
        Lane* lane = lanes[i];
        Vehicle* v = lane->getCurrentCrossingVehicle();

        if (v != nullptr) {
            v->decrementRemainingCrossingTime();

            if (v->getRemainingCrossingTime() == 0) {
                v->setFinishTime(currentTime);
                v->setIsCrossing(false);
                completedList.enqueue(v);
                lane->setCurrentCrossingVehicle(nullptr);

                if (lane->getIsLocked()) {
                    lane->unlockLane();
                }
            }
        }
    }
}

void Intersection::selectNextGreenLane(Statistics& stats) {
    if (!canSwitch()) return;
    if (isClosed) return;

    Lane* currentLane = lanes[getActiveGreenLane()];
    if (currentLane->getCurrentCrossingVehicle() != nullptr || currentLane->hasVehicles()) {
        if (!currentLane->getIsClosed() && !currentLane->getIsLocked()) {
            return;
        }
    }

    int bestLane = -1;
    int bestPriority = 5;

    for (int i = 0; i < numLanes; i++) {
        if (lanes[i]->getIsClosed() || lanes[i]->getIsLocked()) continue;
        if (!lanes[i]->hasVehicles()) continue;

        int lanePriority = 5;
        if (!lanes[i]->getEVQueue().isEmpty()) lanePriority = 0;
        else if (!lanes[i]->getPTQueue().isEmpty()) lanePriority = 1;
        else if (!lanes[i]->getFVQueue().isEmpty()) lanePriority = 2;
        else if (!lanes[i]->getNCQueue().isEmpty()) lanePriority = 3;

        if (lanePriority < bestPriority) {
            bestPriority = lanePriority;
            bestLane = i;
        }
    }

    if (bestLane != -1 && bestLane != getActiveGreenLane()) {
        performSwitch(bestLane, stats);
    }
}

void Intersection::incrementWaitingTimesForWaitingVehicles() {
    for (int i = 0; i < numLanes; i++) {
        Lane* lane = lanes[i];

        PriorityNode<Vehicle*>* evNode = lane->getEVQueue().getFront();
        while (evNode) {
            evNode->data->incrementWaitingTime();
            evNode = evNode->next;
        }

        Node<Vehicle*>* ptNode = lane->getPTQueue().getFront();
        while (ptNode) {
            ptNode->data->incrementWaitingTime();
            ptNode = ptNode->next;
        }

        Node<Vehicle*>* ncNode = lane->getNCQueue().getFront();
        while (ncNode) {
            ncNode->data->incrementWaitingTime();
            ncNode = ncNode->next;
        }

        Node<Vehicle*>* fvNode = lane->getFVQueue().getFront();
        while (fvNode) {
            fvNode->data->incrementWaitingTime();
            fvNode = fvNode->next;
        }
    }
}

int Intersection::getBusyTime() const {
    return busyTime;
}

void Intersection::incrementBusyTime() {
    bool hasCrossingVehicle = false;
    for (int i = 0; i < numLanes; i++) {
        if (lanes[i]->getCurrentCrossingVehicle() != nullptr) {
            hasCrossingVehicle = true;
            break;
        }
    }
    if (hasCrossingVehicle) {
        busyTime++;
    }
}

void Intersection::printState(UI* ui, bool detailedMode) const {
    if (ui) {
        if (detailedMode) {
            ui->printIntersectionHeader(id + 1);
            if (isClosed) {
                cout << "[ROAD CLOSURE - Intersection Blocked]" << endl;
            }

            // Print EV queue
            ui->printQueueHeader("EV queue: ");
            bool foundEV = false;
            for (int i = 0; i < numLanes; i++) {
                PriorityNode<Vehicle*>* node = lanes[i]->getEVQueue().getFront();
                while (node) {
                    ui->printVehicleID(node->data->getID(), foundEV);
                    foundEV = true;
                    node = node->next;
                }
            }
            if (!foundEV) ui->printEmptyQueue();
            cout << endl;

            // Print PT queue
            ui->printQueueHeader("PT queue: ");
            bool foundPT = false;
            for (int i = 0; i < numLanes; i++) {
                Node<Vehicle*>* node = lanes[i]->getPTQueue().getFront();
                while (node) {
                    ui->printVehicleID(node->data->getID(), foundPT);
                    foundPT = true;
                    node = node->next;
                }
            }
            if (!foundPT) ui->printEmptyQueue();
            cout << endl;

            // Print NC queue
            ui->printQueueHeader("NC queue: ");
            bool foundNC = false;
            for (int i = 0; i < numLanes; i++) {
                Node<Vehicle*>* node = lanes[i]->getNCQueue().getFront();
                while (node) {
                    ui->printVehicleID(node->data->getID(), foundNC);
                    foundNC = true;
                    node = node->next;
                }
            }
            if (!foundNC) ui->printEmptyQueue();
            cout << endl;
            bool hasBlockedLanes = false;
            for (int i = 0; i < numLanes; i++) {
                if (lanes[i]->getIsClosed()) {
                    if (!hasBlockedLanes) {
                        cout << "Blocked Lanes: ";
                        hasBlockedLanes = true;
                    }
                    else {
                        cout << ", ";
                    }
                    cout << "LN" << (i + 1);
                }
            }
            // Print FV queue
            ui->printQueueHeader("FV queue: ");
            bool foundFV = false;
            for (int i = 0; i < numLanes; i++) {
                Node<Vehicle*>* node = lanes[i]->getFVQueue().getFront();
                while (node) {
                    ui->printVehicleID(node->data->getID(), foundFV);
                    foundFV = true;
                    node = node->next;
                }
            }
            if (!foundFV) ui->printEmptyQueue();
            cout << endl;

            ui->printActiveGreenLane(getActiveGreenLane() + 1);

            // Print crossing vehicles
            cout << "Vehicles Crossing: ";
            bool foundCrossing = false;
            for (int i = 0; i < numLanes; i++) {
                Vehicle* v = lanes[i]->getCurrentCrossingVehicle();
                if (v) {
                    if (foundCrossing) cout << ", ";
                    cout << v->getID() << " (XD remaining = " << v->getRemainingCrossingTime() << ")";
                    foundCrossing = true;
                }
            }
            if (!foundCrossing) cout << "none";
            cout << endl;

            ui->printIntersectionSeparator();
        }
        else {
            cout << "   Intersection " << (id + 1) << " [Green: Lane " << (getActiveGreenLane() + 1) << "]" << endl;
            for (int i = 0; i < numLanes; i++) {
                lanes[i]->printQueues(ui);
            }
        }
    }
}

// REROUTING SYSTEM IMPLEMENTATION

ReroutingSystem::ReroutingSystem() : adjacencyListHead(nullptr), enabled(false), reroutingPenalty(0) {
}

ReroutingSystem::~ReroutingSystem() {
    while (adjacencyListHead) {
        AdjList* tempList = adjacencyListHead;
        adjacencyListHead = adjacencyListHead->next;

        while (tempList->head) {
            AdjNode* tempNode = tempList->head;
            tempList->head = tempList->head->next;
            delete tempNode;
        }
        delete tempList;
    }
}

void ReroutingSystem::setEnabled(bool enable) {
    enabled = enable;
}

bool ReroutingSystem::isEnabled() const {
    return enabled;
}

void ReroutingSystem::setReroutingPenalty(int penalty) {
    reroutingPenalty = penalty;
}

void ReroutingSystem::addEdge(int fromInt, int toInt) {
    AdjList* current = adjacencyListHead;
    AdjList* prev = nullptr;

    while (current && current->sourceID != fromInt) {
        prev = current;
        current = current->next;
    }

    if (!current) {
        current = new AdjList(fromInt);
        if (!adjacencyListHead) {
            adjacencyListHead = current;
        }
        else {
            prev->next = current;
        }
    }

    AdjNode* newNode = new AdjNode(toInt);
    newNode->next = current->head;
    current->head = newNode;
}

int ReroutingSystem::findNearestAvailableIntersection(int fromInt, Intersection** intersections, int numIntersections) {
    if (!enabled) return -1;

    AdjList* current = adjacencyListHead;
    while (current && current->sourceID != fromInt) {
        current = current->next;
    }

    if (!current) return -1;

    AdjNode* node = current->head;
    while (node) {
        if (node->intersectionID < numIntersections) {
            Intersection* adj = intersections[node->intersectionID];
            if (!adj->getIsClosed()) {
                return node->intersectionID;
            }
        }
        node = node->next;
    }

    return -1;
}

void ReroutingSystem::loadAdjacencyMap(const char* filename) {
    ifstream inFile(filename);
    if (!inFile.is_open()) {
        return;
    }

    int numEdges;
    inFile >> numEdges;

    for (int i = 0; i < numEdges; i++) {
        int from, to;
        inFile >> from >> to;
        addEdge(from, to);
    }

    inFile.close();
}

// TRAFFIC CONTROL CENTER IMPLEMENTATION

TrafficControlCenter::TrafficControlCenter()
    : intersections(nullptr), numIntersections(0), currentTimestep(0),
    switchingCost(0), autoPromoteThreshold(0), cancelThreshold(0), ui(nullptr) {
}

TrafficControlCenter::~TrafficControlCenter() {
    if (intersections) {
        for (int i = 0; i < numIntersections; i++) {
            delete intersections[i];
        }
        delete[] intersections;
    }
}

void TrafficControlCenter::setUI(UI* userInterface) {
    ui = userInterface;
}

void TrafficControlCenter::initialize(int numInt, int switchCost, int autoP, int cancelT) {
    numIntersections = numInt;
    switchingCost = switchCost;
    autoPromoteThreshold = autoP;
    cancelThreshold = cancelT;

    intersections = new Intersection * [numIntersections];
    for (int i = 0; i < numIntersections; i++) {
        intersections[i] = new Intersection(i, 4, switchCost);
    }
}

void TrafficControlCenter::addVehicleToList(Vehicle* v) {
    allVehicles.add(v);
}

void TrafficControlCenter::addVehicleToIntersection(Vehicle* v) {
    if (!v) return;

    if (v->getIntersectionID() >= 0 && v->getIntersectionID() < numIntersections) {
        Intersection* intersection = intersections[v->getIntersectionID()];
        Lane* lane = intersection->getLane(v->getLaneID());

       
        bool needsRerouting = false;
        if (lane && lane->getIsClosed() && reroutingSystem.isEnabled()) {
            needsRerouting = true;
        }

        
        if (intersection->getIsClosed() && reroutingSystem.isEnabled()) {
            needsRerouting = true;
        }

        if (needsRerouting) {
            int newIntID = reroutingSystem.findNearestAvailableIntersection(
                v->getIntersectionID(), intersections, numIntersections);

            if (newIntID != -1) {
                v->setIntersectionID(newIntID);

                
                int penalty = reroutingSystem.getReroutingPenalty();
                for (int i = 0; i < penalty; i++) {
                    v->incrementWaitingTime();
                }

                intersection = intersections[newIntID];
                lane = intersection->getLane(v->getLaneID());
            }
        }

        
        if (lane && !lane->getIsClosed()) {
            lane->addVehicle(v);
        }

    }
}

void TrafficControlCenter::processArrivalEvent(Vehicle* v) {
    stats.totalVehicles++;
    switch (v->getOriginalType()) {
    case EV: stats.totalEV++; break;
    case PT: stats.totalPT++; break;
    case NC: stats.totalNC++; break;
    case FV: stats.totalFV++; break;
    }

    addVehicleToIntersection(v);
}

void TrafficControlCenter::processPromotionEvent(Vehicle* v, bool isAutoPromotion) {
    if (!v) return;

    if (v->getType() != PT) {
        if (!isAutoPromotion && ui) {
            ui->printPromotionWarning(v->getID());
        }
        return;
    }

    if (v->getFinishTime() != -1 || v->getIsCrossing() || v->getIsCanceled()) {
        return;
    }

    Intersection* intersection = intersections[v->getIntersectionID()];
    Lane* lane = intersection->getLane(v->getLaneID());
    if (lane) {
        lane->removeVehicle(v->getID());
    }

    v->setType(EV);
    stats.promotedPT++;

    if (isAutoPromotion) {
        stats.autoPromotedPT++;
    }

    if (lane) {
        lane->addVehicle(v);
    }

    if (!isAutoPromotion && ui) {
        ui->printPromotionSuccess(v->getID());
    }
}

void TrafficControlCenter::processCancellationEvent(int vehicleID, bool isAutoCancellation) {
    Vehicle* v = findVehicleByID(vehicleID);

    if (!v) return;
    if (v->getFinishTime() != -1 || v->getIsCrossing() || v->getIsCanceled()) {
        return;
    }

    Intersection* intersection = intersections[v->getIntersectionID()];
    Lane* lane = intersection->getLane(v->getLaneID());
    if (lane) {
        lane->removeVehicle(vehicleID);
    }

    v->setIsCanceled(true);
    canceledVehicles.enqueue(v);
    stats.canceledVehicles++;

    if (isAutoCancellation) {
        stats.autoCanceledVehicles++;
    }

    if (!isAutoCancellation && ui) {
        ui->printCancellationSuccess(vehicleID);
    }
}

void TrafficControlCenter::processAccidentEvent(int intersectionID, int laneID, int duration) {
    if (intersectionID >= 0 && intersectionID < numIntersections) {
        Intersection* intersection = intersections[intersectionID];
        Lane* lane = intersection->getLane(laneID);

        if (lane) {
            lane->setClosed(true, currentTimestep + duration);
            stats.accidentCount++;
        }
    }
}

void TrafficControlCenter::processRoadClosureEvent(int intersectionID, int duration) {
    if (intersectionID >= 0 && intersectionID < numIntersections) {
        Intersection* intersection = intersections[intersectionID];
        intersection->setClosed(true, currentTimestep + duration);
        stats.roadClosureCount++;
    }
}

Intersection* TrafficControlCenter::getIntersection(int intID) const {
    if (intID >= 0 && intID < numIntersections) {
        return intersections[intID];
    }
    return nullptr;
}

Vehicle* TrafficControlCenter::findVehicleByID(int id) const {
    return allVehicles.find(id);
}

void TrafficControlCenter::updateAllIntersections(int currentTime) {
    for (int i = 0; i < numIntersections; i++) {
        Intersection* intersection = intersections[i];

        intersection->checkClosureEnd(currentTime);
        for (int j = 0; j < intersection->getNumLanes(); j++) {
            intersection->getLane(j)->checkClosureEnd(currentTime);
        }

        intersection->updateCrossingVehicles(currentTime, completedVehicles);
        intersection->decrementCooldown();
        intersection->selectNextGreenLane(stats);
        intersection->startServiceIfPossible(currentTime);
        intersection->incrementWaitingTimesForWaitingVehicles();
        intersection->incrementBusyTime();

        for (int j = 0; j < intersection->getNumLanes(); j++) {
            int queueLen = intersection->getLane(j)->getTotalVehicleCount();
            if (queueLen > stats.maxQueueLength) {
                stats.maxQueueLength = queueLen;
            }
        }
    }
}

void TrafficControlCenter::checkAutoPromotion() {
    for (int i = 0; i < numIntersections; i++) {
        Intersection* intersection = intersections[i];
        for (int j = 0; j < intersection->getNumLanes(); j++) {
            Lane* lane = intersection->getLane(j);
            Node<Vehicle*>* node = lane->getPTQueue().getFront();
            Queue<Vehicle*> toPromote;
            while (node) {
                Vehicle* v = node->data;
                if (v->getWaitingTime() >= autoPromoteThreshold &&
                    !v->getIsCrossing() && v->getFinishTime() == -1 &&
                    !v->getIsCanceled()) {
                    toPromote.enqueue(v);
                }
                node = node->next;
            }
            Vehicle* v;
            while (toPromote.dequeue(v)) {
                processPromotionEvent(v, true);
            }
        }
    }
}

void TrafficControlCenter::checkAutoCancellation() {
    for (int i = 0; i < numIntersections; i++) {
        Intersection* intersection = intersections[i];
        for (int j = 0; j < intersection->getNumLanes(); j++) {
            Lane* lane = intersection->getLane(j);
            Node<Vehicle*>* node = lane->getNCQueue().getFront();
            Queue<Vehicle*> toCancel;
            while (node) {
                Vehicle* v = node->data;
                if (v->getWaitingTime() >= cancelThreshold &&
                    !v->getIsCrossing() && v->getFinishTime() == -1 &&
                    !v->getIsCanceled()) {
                    toCancel.enqueue(v);
                }
                node = node->next;
            }
            Vehicle* v;
            while (toCancel.dequeue(v)) {
                processCancellationEvent(v->getID(), true);
            }
        }
    }
}

Statistics& TrafficControlCenter::getStatistics() { return stats; }

void TrafficControlCenter::generateOutputFile(const char* filename) {
    ofstream outFile(filename);
    if (!outFile.is_open()) {
        if (ui) ui->printFileError(filename);
        return;
    }

    outFile << "CT  ID  AT  WT  XD  TYPE  INT  LN" << endl;

    Vehicle* v;
    Queue<Vehicle*> tempCompleted;
    int processedIDs[10000] = { 0 };

    while (completedVehicles.dequeue(v)) {
        if (processedIDs[v->getID()] == 0) {
            outFile << v->getFinishTime() << " " << v->getID() << " "
                << v->getArrivalTime() << " " << v->getWaitingTime() << " "
                << v->getCrossingDuration() << " " << v->getTypeString() << " "
                << (v->getIntersectionID() + 1) << " " << (v->getLaneID() + 1) << endl;
            if (v->getWaitingTime() > stats.maxWaitingTime) {
                stats.maxWaitingTime = v->getWaitingTime();
                stats.mostDelayedVehicleID = v->getID();
            }

            processedIDs[v->getID()] = 1;
            stats.totalWaitingTime += v->getWaitingTime();
            stats.totalCrossingTime += v->getCrossingDuration();
            stats.completedVehicles++;

            switch (v->getOriginalType()) {
            case EV: stats.evWaitingTime += v->getWaitingTime(); stats.evCount++; break;
            case PT: stats.ptWaitingTime += v->getWaitingTime(); stats.ptCount++; break;
            case NC: stats.ncWaitingTime += v->getWaitingTime(); stats.ncCount++; break;
            case FV: stats.fvWaitingTime += v->getWaitingTime(); stats.fvCount++; break;
            }
        }
        tempCompleted.enqueue(v);
    }

    while (canceledVehicles.dequeue(v)) {
        if (processedIDs[v->getID()] == 0) {
            outFile << "-- " << v->getID() << " " << v->getArrivalTime() << " "
                << v->getWaitingTime() << " " << v->getCrossingDuration() << " "
                << v->getTypeString() << " " << (v->getIntersectionID() + 1) << " "
                << (v->getLaneID() + 1) << " CANCELED" << endl;
            processedIDs[v->getID()] = 1;
        }
    }

    outFile << "\nTotal Vehicles: " << stats.totalVehicles << endl;
    outFile << "Total EV: " << stats.totalEV << endl;
    outFile << "Total PT: " << stats.totalPT << endl;
    outFile << "Total NC: " << stats.totalNC << endl;
    outFile << "Total FV: " << stats.totalFV << endl;

    if (stats.completedVehicles > 0) {
        outFile << "Average WT (all): " << fixed << setprecision(1)
            << (stats.totalWaitingTime / stats.completedVehicles) << endl;
        if (stats.evCount > 0) outFile << "Average WT (EV): " << (stats.evWaitingTime / stats.evCount) << endl;
        if (stats.ncCount > 0) outFile << "Average WT (NC): " << (stats.ncWaitingTime / stats.ncCount) << endl;
        outFile << "Average XD: " << (stats.totalCrossingTime / stats.completedVehicles) << endl;
    }

    if (stats.totalPT > 0) {
        outFile << "% Auto-Promoted PT: " << fixed << setprecision(0)
            << (stats.autoPromotedPT * 100.0 / stats.totalPT) << "%" << endl;
    }

    outFile << "Signal Switches: " << stats.signalSwitches << endl;

    if (stats.totalVehicles > 0) {
        outFile << "% Vehicles Canceled: " << fixed << setprecision(0)
            << (stats.canceledVehicles * 100.0 / stats.totalVehicles) << "%" << endl;
    }

    outFile << "Peak Queue Length: " << stats.maxQueueLength << endl;
    if (stats.mostDelayedVehicleID != -1) {
        outFile << "Most Delayed Vehicle: " << stats.mostDelayedVehicleID
            << " (WT = " << stats.maxWaitingTime << ")" << endl;
    }
    while (tempCompleted.dequeue(v)) {
        completedVehicles.enqueue(v);
    }

    outFile.close();
}

void TrafficControlCenter::printAllIntersectionsState(bool detailedMode) const {
    if (ui) {
        ui->printAllIntersectionsState(intersections, numIntersections, detailedMode);
    }
}

void TrafficControlCenter::advanceTimestep() { currentTimestep++; }
int TrafficControlCenter::getCurrentTimestep() const { return currentTimestep; }
void TrafficControlCenter::addCompletedVehicle(Vehicle* v) { completedVehicles.enqueue(v); }
void TrafficControlCenter::addCanceledVehicle(Vehicle* v) { canceledVehicles.enqueue(v); }
Queue<Vehicle*>& TrafficControlCenter::getCompletedVehicles() { return completedVehicles; }
Queue<Vehicle*>& TrafficControlCenter::getCanceledVehicles() { return canceledVehicles; }
ReroutingSystem& TrafficControlCenter::getReroutingSystem() { return reroutingSystem; }

//  UI IMPLEMENTATION 

SimulationMode UI::getSimulationMode() {
    cout << "Select Simulation Mode:" << endl;
    cout << "1. Interactive Mode" << endl;
    cout << "2. Step-by-Step Mode" << endl;
    cout << "3. Silent Mode" << endl;
    cout << "Enter choice (1-3): ";
    int choice;
    cin >> choice;
    if (choice < 1 || choice > 3) {
        cout << "Invalid choice. Defaulting to Silent Mode." << endl;
        return SILENT;
    }
    return static_cast<SimulationMode>(choice);
}

void UI::getFileNames(char* inputFile, char* outputFile) {
    cout << "Enter input filename (or press Enter for 'input.txt'): ";
    cin.ignore();
    cin.getline(inputFile, 256);
    if (inputFile[0] == '\0') strcpy(inputFile, "input.txt");

    cout << "Enter output filename (or press Enter for 'output.txt'): ";
    cin.getline(outputFile, 256);
    if (outputFile[0] == '\0') strcpy(outputFile, "output.txt");
}

void UI::printWelcome() {
    cout << "========================================" << endl;
    cout << "   Smart Traffic Management System" << endl;
    cout << "========================================" << endl;
}

void UI::printTimestep(int ts) {
    cout << "\nCurrent Timestep: " << ts << endl;
}

void UI::printStatistics(const Statistics& stats) {
    cout << "\n===== Final Statistics =====" << endl;
    cout << "Total Vehicles: " << stats.totalVehicles << endl;
    cout << "Completed: " << stats.completedVehicles << endl;
    cout << "Canceled: " << stats.canceledVehicles << endl;
    cout << "Promoted: " << stats.promotedPT << " (" << stats.autoPromotedPT << " auto)" << endl;
    cout << "Signal Switches: " << stats.signalSwitches << endl;
    cout << "Peak Queue Length: " << stats.maxQueueLength << endl;
}

void UI::pauseForInput() {
    cout << "Press Enter to display next timestep...";
    cin.ignore(10000, '\n');
    cin.get();
}

void UI::printSilentStart() {
    cout << "Silent Mode, Simulation Starts..." << endl;
}

void UI::printSilentEnd() {
    cout << "Simulation Ends, Output File Created." << endl;
}

void UI::printIntersectionState(const Intersection* intersection, bool detailedMode) {
    if (intersection) {
        intersection->printState(const_cast<UI*>(this), detailedMode);
    }
}

void UI::printAllIntersectionsState(Intersection** intersections, int numIntersections, bool detailedMode) {
    for (int i = 0; i < numIntersections; i++) {
        if (intersections[i]) {
            intersections[i]->printState(this, detailedMode);
            if (detailedMode && i < numIntersections - 1) {
                cout << endl;
            }
        }
    }
}

void UI::printEvent(const Event* e) {
    if (e) {
        e->print();
    }
}

void UI::printVehicle(const Vehicle* v) {
    if (v) {
        v->print();
    }
}

void UI::printError(const char* message) {
    cout << "ERROR: " << message << endl;
}

void UI::printFileError(const char* filename) {
    cout << "ERROR: Cannot open/create file " << filename << endl;
}

void UI::printLoadSuccess(int vehicleCount, int eventCount) {
    cout << "Loaded " << vehicleCount << " vehicles and " << eventCount << " events." << endl;
}

void UI::printSimulationEnd(int finalTimestep, const char* outputFile) {
    cout << "\nSimulation ended at timestep " << finalTimestep << endl;
    cout << "Output written to " << outputFile << endl;
}

void UI::printSimulationTimeout(int timestep) {
    cout << "Simulation timeout at timestep " << timestep << endl;
}

void UI::printEventProcessed(const Event* e) {
    cout << "  Event: ";
    if (e) e->print();
    cout << endl;
}

void UI::printPromotionWarning(int vehicleID) {
    cout << "    Warning: Vehicle " << vehicleID << " is not PT type, cannot promote" << endl;
}

void UI::printPromotionSuccess(int vehicleID) {
    cout << "    -> Vehicle " << vehicleID << " promoted to EV" << endl;
}

void UI::printCancellationSuccess(int vehicleID) {
    cout << "    -> Vehicle " << vehicleID << " canceled" << endl;
}

void UI::printLaneInfo(int laneID, bool isClosed, bool isLocked,
    int evCount, int ptCount, int ncCount, int fvCount,
    Vehicle* crossingVehicle) {
    cout << "      Lane " << (laneID + 1) << ": ";
    if (isClosed) cout << "[BLOCKED] ";
    if (isLocked) cout << "[LOCKED-FV] ";
    cout << "EV[" << evCount << "] PT[" << ptCount
        << "] NC[" << ncCount << "] FV[" << fvCount << "]";
    if (crossingVehicle) {
        cout << " | Crossing: V" << crossingVehicle->getID();
    }
    cout << endl;
}

void UI::printIntersectionHeader(int intersectionID) {
    cout << " INTERSECTION #" << intersectionID << " " << endl;
}

void UI::printQueueHeader(const char* queueType) {
    cout << queueType;
}

void UI::printVehicleID(int id, bool needsComma) {
    if (needsComma) cout << ", ";
    cout << id;
}

void UI::printEmptyQueue() {
    cout << "empty";
}

void UI::printActiveGreenLane(int laneID) {
    cout << "Active Green Lane: LN" << laneID << endl;
}

void UI::printCrossingVehicles(Intersection* intersection) {
    
}

void UI::printIntersectionSeparator() {
    cout << "----------------------------------------------" << endl;
}

//SIMULATOR IMPLEMENTATION

Simulator::Simulator() : currentTimestep(0), switchingCost(1), autoPromoteThreshold(10),
cancelThreshold(20), numIntersections(1), numLanes(4) {
    inputFileName[0] = '\0';
    outputFileName[0] = '\0';
    tcc.setUI(&userInterface);
}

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
        userInterface.printFileError(filename);
        return false;
    }

    inFile >> numIntersections;
    if (numIntersections <= 0 || numIntersections > 100) {
        userInterface.printError("Invalid number of intersections (must be 1-100)");
        return false;
    }
    inFile >> switchingCost;
    if (switchingCost < 0 || switchingCost > 10) {
        userInterface.printError("Invalid switching cost (must be 0-10)");
        return false;
    }
    inFile >> autoPromoteThreshold;
    if (autoPromoteThreshold < 0 || autoPromoteThreshold > 100) {
        userInterface.printError("Invalid auto-promote threshold (must be 0-100)");
        return false;
    }
    inFile >> cancelThreshold;
    if (cancelThreshold < 0 || cancelThreshold > 100) {
        userInterface.printError("Invalid cancel threshold (must be 0-100)");
        return false;
    }

    char reroutingFlag[10];
    inFile >> reroutingFlag;
    bool reroutingEnabled = (strcmp(reroutingFlag, "ON") == 0);

    numLanes = 4;
    tcc.initialize(numIntersections, switchingCost, autoPromoteThreshold, cancelThreshold);
    tcc.getReroutingSystem().setEnabled(reroutingEnabled);

    if (reroutingEnabled) {
        tcc.getReroutingSystem().setReroutingPenalty(2); 

        char line[256];
        inFile.ignore();
        inFile.getline(line, 256);  

        for (int i = 0; i < numIntersections; i++) {
            inFile.getline(line, 256);

            
            int colonPos = -1;
            for (int j = 0; line[j] != '\0'; j++) {
                if (line[j] == ':') {
                    colonPos = j;
                    break;
                }
            }

            if (colonPos != -1) {
              
                int sourceInt = 0;
                for (int j = 0; j < colonPos; j++) {
                    if (line[j] >= '0' && line[j] <= '9') {
                        sourceInt = sourceInt * 10 + (line[j] - '0');
                    }
                }

                for (int j = colonPos + 1; line[j] != '\0'; j++) {
                    if (line[j] >= '0' && line[j] <= '9') {
                        int connected = 0;
                        while (line[j] != '\0' && line[j] >= '0' && line[j] <= '9') {
                            connected = connected * 10 + (line[j] - '0');
                            j++;
                        }
                        tcc.getReroutingSystem().addEdge(sourceInt - 1, connected - 1);
                    }
                }
            }
        }
    }

    int numEvents;
    inFile >> numEvents;
    int vehicleCount = 0;

    for (int i = 0; i < numEvents; i++) {
        char eventType[10];
        inFile >> eventType;

        if (strcmp(eventType, "A") == 0) {
            char vType[10];
            int arrivalTime, id, intersectionID, laneID, crossingDur;
            inFile >> vType >> arrivalTime >> id >> intersectionID >> laneID >> crossingDur;

            VehicleType type;
            int priority = 0;

            if (intersectionID < 1 || intersectionID > numIntersections) {
                userInterface.printError("Invalid intersection ID for vehicle");
                cout << "  Vehicle ID: " << id << ", Intersection: " << intersectionID << endl;
                continue;
            }
            if (laneID < 1 || laneID > numLanes) {
                userInterface.printError("Invalid lane ID for vehicle");
                cout << "  Vehicle ID: " << id << ", Lane: " << laneID << endl;
                continue;
            }

            if (strcmp(vType, "EV") == 0) {
                type = EV;
                inFile >> priority;
            }
            else if (strcmp(vType, "PT") == 0) type = PT;
            else if (strcmp(vType, "NC") == 0) type = NC;
            else if (strcmp(vType, "FV") == 0) type = FV;
            else continue;

            intersectionID--;
            laneID--;

            Vehicle* v = new Vehicle(id, type, arrivalTime, intersectionID, laneID, crossingDur, priority, false);
            allVehicles.add(v);
            tcc.addVehicleToList(v);
            vehicleCount++;

            Event* arrivalEvent = new Event(ARRIVAL, arrivalTime, id);
            eventQueue.enqueue(arrivalEvent, arrivalTime);
        }
        else if (strcmp(eventType, "P") == 0) {
            int timestep, vehicleID;
            inFile >> timestep >> vehicleID;
            Event* e = new Event(PROMOTION, timestep, vehicleID);
            eventQueue.enqueue(e, timestep);
        }
        else if (strcmp(eventType, "X") == 0) {
            int timestep, vehicleID;
            inFile >> timestep >> vehicleID;
            Event* e = new Event(CANCELLATION, timestep, vehicleID);
            eventQueue.enqueue(e, timestep);
        }
        else if (strcmp(eventType, "ACC") == 0) {
            int timestep, intersectionID, laneID, duration;
            inFile >> timestep >> intersectionID >> laneID >> duration;
            intersectionID--;
            laneID--;
            Event* e = new Event(ACCIDENT, timestep, -1, NC, intersectionID, laneID, duration);
            eventQueue.enqueue(e, timestep);
        }
        else if (strcmp(eventType, "RC") == 0) {
            int timestep, intersectionID, duration;
            inFile >> timestep >> intersectionID >> duration;
            intersectionID--;
            Event* e = new Event(ROAD_CLOSURE, timestep, -1, NC, intersectionID, -1, duration);
            eventQueue.enqueue(e, timestep);
        }
    }

    inFile.close();
    userInterface.printLoadSuccess(vehicleCount, numEvents);
    return true;
}

Vehicle* Simulator::findVehicleByID(int id) const {
    return allVehicles.find(id);
}

void Simulator::processEvents() {

    Queue<Event*> cancellations, promotions, accidents, arrivals;

    Event* e;
    while (eventQueue.peek(e) && e->getTimestep() == currentTimestep) {
        eventQueue.dequeue(e);

        switch (e->getType()) {
        case CANCELLATION:
            cancellations.enqueue(e);
            break;
        case PROMOTION:
            promotions.enqueue(e);
            break;
        case ACCIDENT:
        case ROAD_CLOSURE:
            accidents.enqueue(e);
            break;
        case ARRIVAL:
            arrivals.enqueue(e);
            break;
        }
    }

  

    // 1. Process ALL cancellations
    while (cancellations.dequeue(e)) {
        if (mode != SILENT) { userInterface.printEventProcessed(e); }
        tcc.processCancellationEvent(e->getVehicleID(), false);
        delete e;
    }

    // 2. Process ALL promotions
    while (promotions.dequeue(e)) {
        if (mode != SILENT) { userInterface.printEventProcessed(e); }
        Vehicle* v = findVehicleByID(e->getVehicleID());
        if (v) tcc.processPromotionEvent(v, false);
        delete e;
    }

    // 3. Process ALL accidents/road closures
    while (accidents.dequeue(e)) {
        if (mode != SILENT) { userInterface.printEventProcessed(e); }
        if (e->getType() == ACCIDENT) {
            tcc.processAccidentEvent(e->getIntersectionID(), e->getLaneID(), e->getDuration());
        }
        else if (e->getType() == ROAD_CLOSURE) {
            tcc.processRoadClosureEvent(e->getIntersectionID(), e->getDuration());
        }
        delete e;
    }

    // 4. Process ALL arrivals
    while (arrivals.dequeue(e)) {
        if (mode != SILENT) { userInterface.printEventProcessed(e); }
        Vehicle* v = findVehicleByID(e->getVehicleID());
        if (v) tcc.processArrivalEvent(v);
        delete e;
    }
}
bool Simulator::isSimulationComplete() {
    if (!eventQueue.isEmpty()) return false;
    for (int i = 0; i < numIntersections; i++) {
        Intersection* intersection = tcc.getIntersection(i);
        if (intersection && intersection->hasVehicles()) return false;
    }
    return true;
}

void Simulator::run() {
    userInterface.printWelcome();
    mode = userInterface.getSimulationMode();
    userInterface.getFileNames(inputFileName, outputFileName);

    if (!loadFromFile(inputFileName)) return;

    if (mode == SILENT) userInterface.printSilentStart();

    while (!isSimulationComplete()) {
        if (mode != SILENT) userInterface.printTimestep(currentTimestep);

        processEvents();
        tcc.checkAutoPromotion();
        tcc.checkAutoCancellation();

        // Update crossing vehicles that are already crossing
        for (int i = 0; i < numIntersections; i++) {
            Intersection* intersection = tcc.getIntersection(i);
            if (intersection) {
                intersection->checkClosureEnd(currentTimestep);
                for (int j = 0; j < intersection->getNumLanes(); j++) {
                    intersection->getLane(j)->checkClosureEnd(currentTimestep);
                }
                intersection->updateCrossingVehicles(currentTimestep, tcc.getCompletedVehicles());
                intersection->decrementCooldown();
            }
        }

        // Print state before scheduling new vehicles
        if (mode == INTERACTIVE || mode == STEPBYSTEP) {
            tcc.printAllIntersectionsState(true);
        }

        if (mode == INTERACTIVE) {
            userInterface.pauseForInput();
        }

        // Now schedule new vehicles
        for (int i = 0; i < numIntersections; i++) {
            Intersection* intersection = tcc.getIntersection(i);
            if (intersection) {
                intersection->selectNextGreenLane(tcc.getStatistics());
                intersection->startServiceIfPossible(currentTimestep);
                intersection->incrementWaitingTimesForWaitingVehicles();
                intersection->incrementBusyTime();

                for (int j = 0; j < intersection->getNumLanes(); j++) {
                    int queueLen = intersection->getLane(j)->getTotalVehicleCount();
                    if (queueLen > tcc.getStatistics().maxQueueLength) {
                        tcc.getStatistics().maxQueueLength = queueLen;
                    }
                }
            }
        }

        tcc.advanceTimestep();
        currentTimestep++;

        if (currentTimestep > 1000) {
            userInterface.printSimulationTimeout(1000);
            break;
        }
    }

    if (mode == SILENT) userInterface.printSilentEnd();

    tcc.generateOutputFile(outputFileName);
    userInterface.printStatistics(tcc.getStatistics());
    userInterface.printSimulationEnd(currentTimestep, outputFileName);
}