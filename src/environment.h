#ifndef ENVIRONMENT_H
#define ENVIRONMENT_H
#include <iostream>
#include <string>
#include "dataStructure.h"
using namespace std;

struct Location 
{
    int id;
    string name;
    string type;
};

class Environment
{
    int numLocations;
    Location* locations;
    LinkedList** adjacencyList;
    bool* stationOperational;

    public:
    Environment(int total_locations);
    ~Environment();
    void displayEnvironment(); 
    void addLocation(int id, string name, string type);
    void addConnection(int id, int locA, int locB, int cost, bool isOpen);
    void toggleConnection(int connectionID, bool newStatus);
    void setStationStatus(int locationID, bool isOperational);
    int* findShortestPath(int startID, int endID, int& totalCost, int& pathLength);
    bool isRouteValid(int* path, int pathLength);
    bool getRoadInfo(int locA, int locB, int& cost, bool& isOpen);
    Location getLocation(int id);
    bool isStationOperational(int locationID);
    int getNumLocations();
};

#endif