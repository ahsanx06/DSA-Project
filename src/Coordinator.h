#ifndef COORDINATOR_H
#define COORDINATOR_H

#include "Robot.h"
#include "RescueRequest.h"
#include "environment.h"

class Coordinator
{
private:
    Robot* robots;
    int robotArraySize;

    RescueRequest* requests;
    int requestArraySize;

    Environment* environment;
    RequestMaxHeap* pendingRequests;

    int batteryPerCostUnit;
    int batteryPerWorkStep;
    int safetyReserve;
    int failTimeout;   

public:
    
    Coordinator(Robot* robotArray, int robotSlots, RescueRequest* requestArray, int requestSlots,
        Environment* map, RequestMaxHeap* waitingHeap, int travelRate, int workRate, int reserve, int timeout);

    bool hasHigherPriority(const RescueRequest& first, const RescueRequest& second) const;
    bool canConsiderRobot(const Robot& robot, const RescueRequest& request) const;
    bool hasEnoughBattery(const Robot& robot, const RescueRequest& request, int routeCost) const;
    int findBestRobot(const RescueRequest& request) const;
    bool assignRequest(int robotIndex, int requestIndex);
    void processPendingRequests(int currentTime);
    bool shouldFailRequest(const RescueRequest& request, int currentTime) const;
    bool releaseAssignment(int robotIndex, bool makeAvailable);
    int* rerouteRobot(int robotIndex, int& pathLength, int& routeCost);
    int findNearestChargingStation(int robotIndex, int& routeCost) const;
    
};

#endif