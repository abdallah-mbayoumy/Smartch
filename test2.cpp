/**#ifndef SIMULATOR_H
#define SIMULATOR_H

#include <iostream>
using namespace std;
#include <fstream>

// Node For Linked Structures
template <typename T> class Node {
public:
    T data;
    Node* next;
    Node(T val) : data(val), next(nullptr) {}
};

// Queue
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

// Priority Node
template <typename T> class PriorityNode {
public:
    T data;
    int priority;
    PriorityNode* next;
    PriorityNode(T val, int p) : data(val), priority(p), next(nullptr) {}
};

// Priority Queue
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

// Linked list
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
};

// Vehicle type
enum VehicleType { EV, PT, NC, FV };

// its class
class Vehicle {
private:
    VehicleType type;
    int id, arrivalTime, intersectionID, laneID, crossingDuration, waitingTime,
        startServiceTime, finishTime;
    bool cargoFlag;

public:
    Vehicle(int vid, VehicleType vtype, int aTime, int iID, int lID, int cDur,
        bool cargo = false);
    int getID() const;
    VehicleType getType() const;
    int getArrivalTime() const;
    int getIntersectionID() const;
    int getLaneID() const;
    int getCrossingDuration() const;
    int getWaitingTime() const;
    bool hasCargoFlag() const;
    void incrementWaitingTime();
    void setType(VehicleType t);
    void setStartServiceTime(int t);
    void setFinishTime(int t);
    const char* getTypeString() const;
    void print() const;
};

// Event type
enum EventType { ARRIVAL, PROMOTION, CANCELLATION };

// its class
class Event {
private:
    EventType type;
    int timestep, vehicleID;
    VehicleType newType;

public:
    Event(EventType etype, int ts, int vid, VehicleType nt = NC);
    EventType getType() const;
    int getTimestep() const;
    int getVehicleID() const;
    VehicleType getNewType() const;
    const char* getTypeString() const;
    void print() const;
};

// Simulator class
class Simulator {
private:
    PriorityQueue<Vehicle*> evQueue;
    Queue<Vehicle*> ptQueue, ncQueue, fvQueue, completedVehicles,
        cancelledVehicles;
    PriorityQueue<Event*> eventQueue;
    LinkedList<Vehicle*> allVehicles;
    int currentTimestep;
    void printVehicle(Vehicle* v) const;
    void printEvent(Event* e) const;
    void printQueue(Queue<Vehicle*>& queue) const;
    void printPriorityQueue(PriorityQueue<Vehicle*>& queue) const;

public:
    Simulator();
    ~Simulator();
    bool loadFromFile(const char* filename);
    Vehicle* findVehicleByID(int id) const;
    void removeVehicleFromQueue(Queue<Vehicle*>& queue, int vehicleID);
    void removeVehicleFromPriorityQueue(PriorityQueue<Vehicle*>& queue,
        int vehicleID);
    void processEvents();
    void printQueueState();
    bool isSimulationComplete();
    void run();
};

#endif

*/