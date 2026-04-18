#pragma once
#ifndef SIMULATOR_H
#define SIMULATOR_H

#include <iostream>
#include <fstream>
#include <iomanip>
#include <cstdlib>

using namespace std;


class UI;

// NODE CLASSES 

template <typename T> class Node {
public:
    T data;
    Node* next;
    Node(T val) : data(val), next(nullptr) {}
};

template <typename T> class PriorityNode {
public:
    T data;
    int priority;
    PriorityNode* next;
    PriorityNode(T val, int p) : data(val), priority(p), next(nullptr) {}
};

//  QUEUE CLASS 

template <typename T> class Queue {
private:
    Node<T>* frontPtr;
    Node<T>* rearPtr;
    int count;

public:
    Queue() : frontPtr(nullptr), rearPtr(nullptr), count(0) {}

    ~Queue() {
        while (frontPtr) {
            Node<T>* temp = frontPtr;
            frontPtr = frontPtr->next;
            delete temp;
        }
    }
    void clear() {
        while (frontPtr) {
            Node<T>* temp = frontPtr;
            frontPtr = frontPtr->next;
            delete temp;
        }
        frontPtr = rearPtr = nullptr;
        count = 0;
    }

    void enqueue(T item) {
        Node<T>* newNode = new Node<T>(item);
        if (isEmpty()) {
            frontPtr = rearPtr = newNode;
        }
        else {
            rearPtr->next = newNode;
            rearPtr = newNode;
        }
        count++;
    }

    bool dequeue(T& item) {
        if (isEmpty())
            return false;
        Node<T>* temp = frontPtr;
        item = frontPtr->data;
        frontPtr = frontPtr->next;
        if (!frontPtr)
            rearPtr = nullptr;
        delete temp;
        count--;
        return true;
    }

    bool peek(T& item) const {
        if (isEmpty())
            return false;
        item = frontPtr->data;
        return true;
    }

    bool isEmpty() const { return frontPtr == nullptr; }
    int size() const { return count; }
    Node<T>* getFront() const { return frontPtr; }
};

//PRIORITY QUEUE 

template <typename T> class PriorityQueue {
private:
    PriorityNode<T>* frontPtr;
    int count;

public:
    PriorityQueue() : frontPtr(nullptr), count(0) {}

    ~PriorityQueue() {
        while (frontPtr) {
            PriorityNode<T>* temp = frontPtr;
            frontPtr = frontPtr->next;
            delete temp;
        }
    }

    void enqueue(T item, int priority) {
        PriorityNode<T>* newNode = new PriorityNode<T>(item, priority);

        if (!frontPtr || priority < frontPtr->priority) {
            newNode->next = frontPtr;
            frontPtr = newNode;
        }
        else {
            PriorityNode<T>* curr = frontPtr;
            while (curr->next && curr->next->priority <= priority) {
                curr = curr->next;
            }
            newNode->next = curr->next;
            curr->next = newNode;
        }
        count++;
    }

    bool dequeue(T& item) {
        if (isEmpty())
            return false;
        PriorityNode<T>* temp = frontPtr;
        item = frontPtr->data;
        frontPtr = frontPtr->next;
        delete temp;
        count--;
        return true;
    }

    bool peek(T& item) const {
        if (isEmpty())
            return false;
        item = frontPtr->data;
        return true;
    }

    bool isEmpty() const { return frontPtr == nullptr; }
    int size() const { return count; }
    PriorityNode<T>* getFront() const { return frontPtr; }
};

//LINKED LIST CLASS 

template <typename T> class LinkedList {
private:
    Node<T>* head;
    Node<T>* tail;
    int count;

public:
    LinkedList() : head(nullptr), tail(nullptr), count(0) {}

    ~LinkedList() {
        while (head) {
            Node<T>* temp = head;
            head = head->next;
            delete temp->data;
            delete temp;
        }
    }

    void add(T item) {
        Node<T>* newNode = new Node<T>(item);
        if (!head) {
            head = tail = newNode;
        }
        else {
            tail->next = newNode;
            tail = newNode;
        }
        count++;
    }

    T find(int id) const {
        Node<T>* curr = head;
        while (curr) {
            if (curr->data->getID() == id) {
                return curr->data;
            }
            curr = curr->next;
        }
        return nullptr;
    }

    int size() const { return count; }
    bool isEmpty() const { return head == nullptr; }
    Node<T>* getHead() const { return head; }
};
//ENUMS 
enum VehicleType { EV = 0, PT = 1, NC = 2, FV = 3 };
enum EventType { ARRIVAL = 0, PROMOTION = 1, CANCELLATION = 2, ACCIDENT = 3, ROAD_CLOSURE = 4 };
enum SimulationMode { INTERACTIVE = 1, STEPBYSTEP = 2, SILENT = 3 };
// VEHICLE CLASS 
class Vehicle {
private:
    VehicleType type;
    VehicleType originalType;
    int id, arrivalTime, intersectionID, laneID, crossingDuration, waitingTime;
    int startServiceTime, finishTime;
    int remainingCrossingTime;
    bool cargoFlag;
    bool isCrossing;
    bool isCanceled;
    int priorityValue;

public:
    Vehicle(int vid, VehicleType vtype, int aTime, int iID, int lID, int cDur, int prio = 0, bool cargo = false);

    int getID() const;
    VehicleType getType() const;
    VehicleType getOriginalType() const;
    int getArrivalTime() const;
    int getIntersectionID() const;
    int getLaneID() const;
    int getCrossingDuration() const;
    int getWaitingTime() const;
    int getStartServiceTime() const;
    int getFinishTime() const;
    int getRemainingCrossingTime() const;
    bool hasCargoFlag() const;
    bool getIsCrossing() const;
    bool getIsCanceled() const;
    int getPriorityValue() const;
    int computePriority() const {
        return (priorityValue * 2) - waitingTime;
    }
    void incrementWaitingTime();
    void setType(VehicleType t);
    void setStartServiceTime(int t);
    void setFinishTime(int t);
    void setIsCrossing(bool crossing);
    void setIsCanceled(bool canceled);
    void decrementRemainingCrossingTime();
    void setIntersectionID(int intID);
    void setLaneID(int lnID);

    const char* getTypeString() const;
    void print() const;
};

//  EVENT CLASS 

class Event {
private:
    EventType type;
    int timestep, vehicleID;
    VehicleType newType;
    int intersectionID;
    int laneID;
    int duration;

public:
    Event(EventType etype, int ts, int vid, VehicleType nt = NC, int intID = -1, int lnID = -1, int dur = 0);

    EventType getType() const;
    int getTimestep() const;
    int getVehicleID() const;
    VehicleType getNewType() const;
    int getIntersectionID() const;
    int getLaneID() const;
    int getDuration() const;

    const char* getTypeString() const;
    void print() const;
};

//  STATISTICS STRUCTURE 

struct Statistics {
    int totalVehicles;
    int totalEV, totalPT, totalNC, totalFV;
    int completedVehicles;
    int canceledVehicles;
    int promotedPT;
    int autoPromotedPT;
    int autoCanceledVehicles;
    int signalSwitches;
    int accidentCount;
    int roadClosureCount;
    double totalWaitingTime;
    double totalCrossingTime;
    double evWaitingTime, ptWaitingTime, ncWaitingTime, fvWaitingTime;
    int evCount, ptCount, ncCount, fvCount;
    int totalIntersectionBusyTime;
    int maxQueueLength;
    int maxWaitingTime;
    int mostDelayedVehicleID;


    Statistics() : totalVehicles(0), totalEV(0), totalPT(0), totalNC(0), totalFV(0),
        completedVehicles(0), canceledVehicles(0), promotedPT(0), autoPromotedPT(0),
        autoCanceledVehicles(0), signalSwitches(0), accidentCount(0), roadClosureCount(0),
        totalWaitingTime(0), totalCrossingTime(0), evWaitingTime(0),
        ptWaitingTime(0), ncWaitingTime(0), fvWaitingTime(0), evCount(0), ptCount(0),
        ncCount(0), fvCount(0), totalIntersectionBusyTime(0), maxQueueLength(0),maxWaitingTime(0), mostDelayedVehicleID(-1) {
    }
};

//LANE CLASS 

class Lane {
private:
    int laneID;
    PriorityQueue<Vehicle*> evQueue;
    Queue<Vehicle*>ptQueue;
    Queue<Vehicle*>ncQueue;
    Queue<Vehicle*>fvQueue;
    bool isClosed;
    int closureEndTime;
    Vehicle* currentCrossingVehicle;
    bool isLocked;

public:
    Lane(int id);

    int getID() const; int getTotalVehicleCount() const;
    bool getIsClosed() const;
    bool getIsLocked() const;
    void setClosed(bool closed, int endTime = -1);
    void checkClosureEnd(int currentTime);

    void addVehicle(Vehicle* v);
    Vehicle* getNextVehicle();
    bool hasVehicles() const;
   
    void removeVehicle(int vehicleID);
    Vehicle* getCurrentCrossingVehicle() const;
    void setCurrentCrossingVehicle(Vehicle* v);
    void lockLane();
    void unlockLane();

    void printQueues(UI* ui) const;
    PriorityQueue<Vehicle*>& getEVQueue();
    Queue<Vehicle*>& getPTQueue();
    Queue<Vehicle*>& getNCQueue();
    Queue<Vehicle*>& getFVQueue();
};

//  TRAFFIC LIGHT CLASS

class TrafficLight {
private:
    int activeGreenLane;
    int switchCost;
    int switchCooldown;

public:
    TrafficLight(int initialGreen = 0, int switchC = 1);

    int getActiveGreenLane() const;
    void setActiveGreenLane(int laneID);
    int getSwitchCost() const;
    bool canSwitch() const;
    void performSwitch(int newLaneID, Statistics& stats);
    void decrementCooldown();
};

// INTERSECTION CLASS 

class Intersection {
private:
    int id;
    Lane** lanes;
    int numLanes;
    TrafficLight* trafficLight;
    bool isClosed;
    int closureEndTime;
    int busyTime;

public:
    Intersection(int iID, int numL, int switchC);
    ~Intersection();

    int getID() const;
    int getNumLanes() const;
    int getActiveGreenLane() const;
    void setActiveGreenLane(int laneID);
    int getSwitchCost() const;
    Lane* getLane(int laneID);
    bool hasVehicles() const;
    bool getIsClosed() const;
    void setClosed(bool closed, int endTime = -1);
    void checkClosureEnd(int currentTime);

    bool canSwitch() const;
    void performSwitch(int newLaneID, Statistics& stats);
    void decrementCooldown();
    void startServiceIfPossible(int currentTime);
    void updateCrossingVehicles(int currentTime, Queue<Vehicle*>& completedList);
    void selectNextGreenLane(Statistics& stats);
    void incrementWaitingTimesForWaitingVehicles();
    int getBusyTime() const;
    void incrementBusyTime();

    void printState(UI* ui, bool detailedMode = false) const;
};

//REROUTING STRUCTURE 

class ReroutingSystem {
private:
    struct AdjNode {
        int intersectionID;
        
        AdjNode* next;
        AdjNode(int id) : intersectionID(id), next(nullptr) {}
    };

    struct AdjList {
        int sourceID;
        AdjNode* head;
        AdjList* next;
        AdjList(int id) : sourceID(id), head(nullptr), next(nullptr) {}
    };

    AdjList* adjacencyListHead;
    bool enabled;
    int reroutingPenalty;

public:
    ReroutingSystem();
    ~ReroutingSystem();

    void setEnabled(bool enable);
    bool isEnabled() const;
    void setReroutingPenalty(int penalty);
    void addEdge(int fromInt, int toInt);
    int findNearestAvailableIntersection(int fromInt, Intersection** intersections, int numIntersections);
    void loadAdjacencyMap(const char* filename);
    int getReroutingPenalty() const { return reroutingPenalty; }
};

// ==================== TRAFFIC CONTROL CENTER CLASS ====================

class TrafficControlCenter {
private:
    Intersection** intersections;
    int numIntersections;
    int currentTimestep;
    int switchingCost;
    int autoPromoteThreshold;
    int cancelThreshold;
    Statistics stats;
    Queue<Vehicle*> completedVehicles;
    Queue<Vehicle*> canceledVehicles;
    LinkedList<Vehicle*> allVehicles;
    ReroutingSystem reroutingSystem;
    UI* ui;

public:
    TrafficControlCenter();
    ~TrafficControlCenter();

    void setUI(UI* userInterface);
    void initialize(int numInt, int switchCost, int autoP, int cancelT);
    void addVehicleToList(Vehicle* v);
    void addVehicleToIntersection(Vehicle* v);
    void processArrivalEvent(Vehicle* v);
    void processPromotionEvent(Vehicle* v, bool isAutoPromotion);
    void processCancellationEvent(int vehicleID, bool isAutoCancellation);
    void processAccidentEvent(int intersectionID, int laneID, int duration);
    void processRoadClosureEvent(int intersectionID, int duration);

    Intersection* getIntersection(int intID) const;
    Vehicle* findVehicleByID(int id) const;

    void updateAllIntersections(int currentTime);
    void checkAutoPromotion();
    void checkAutoCancellation();

    Statistics& getStatistics();
    void generateOutputFile(const char* filename);
    void printAllIntersectionsState(bool detailedMode = false) const;

    void advanceTimestep();
    int getCurrentTimestep() const;

    void addCompletedVehicle(Vehicle* v);
    void addCanceledVehicle(Vehicle* v);
    Queue<Vehicle*>& getCompletedVehicles();
    Queue<Vehicle*>& getCanceledVehicles();

    ReroutingSystem& getReroutingSystem();
};


//UI
class UI {
public:
    SimulationMode getSimulationMode();
    void getFileNames(char* inputFile, char* outputFile);

   
    void printWelcome();
    void printTimestep(int ts);

 
    void printStatistics(const Statistics& stats);

    void pauseForInput();
    void printSilentStart();
    void printSilentEnd();

    void printIntersectionState(const Intersection* intersection, bool detailedMode = false);
    void printAllIntersectionsState(Intersection** intersections, int numIntersections, bool detailedMode);

  
    void printEvent(const Event* e);
    void printVehicle(const Vehicle* v);

   
    void printError(const char* message);
    void printFileError(const char* filename);
    void printLoadSuccess(int vehicleCount, int eventCount);
    void printSimulationEnd(int finalTimestep, const char* outputFile);
    void printSimulationTimeout(int timestep);

   
    void printEventProcessed(const Event* e);
    void printPromotionWarning(int vehicleID);
    void printPromotionSuccess(int vehicleID);
    void printCancellationSuccess(int vehicleID);

    
    void printLaneInfo(int laneID, bool isClosed, bool isLocked,
        int evCount, int ptCount, int ncCount, int fvCount,
        Vehicle* crossingVehicle);

    
    void printIntersectionHeader(int intersectionID);
    void printQueueHeader(const char* queueType);
    void printVehicleID(int id, bool needsComma);
    void printEmptyQueue();
    void printActiveGreenLane(int laneID);
    void printCrossingVehicles(Intersection* intersection);
    void printIntersectionSeparator();
};

// SIMULATOR CLASS 

class Simulator {
private:
    PriorityQueue<Event*> eventQueue;
    LinkedList<Vehicle*> allVehicles;
    TrafficControlCenter tcc;
    UI userInterface;
    SimulationMode mode;

    int currentTimestep;
    int switchingCost;
    int autoPromoteThreshold;
    int cancelThreshold;
    int numIntersections;
    int numLanes;
    char inputFileName[256];
    char outputFileName[256];

public:
    Simulator();
    ~Simulator();

    bool loadFromFile(const char* filename);
    Vehicle* findVehicleByID(int id) const;
    void processEvents();
    bool isSimulationComplete();
    void run();
};

#endif