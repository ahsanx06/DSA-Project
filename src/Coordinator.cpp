#include "Coordinator.h"


Coordinator::Coordinator(Robot* robotArray, int robotSlots, RescueRequest* requestArray, int requestSlots,
    Environment* map, RequestMaxHeap* waitingHeap, int travelRate, int workRate, int reserve, int timeout)
{
    robots = robotArray;
    robotArraySize = robotSlots;

    requests = requestArray;
    requestArraySize = requestSlots;

    environment = map;
    pendingRequests = waitingHeap;

    batteryPerCostUnit = travelRate;
    batteryPerWorkStep = workRate;
    safetyReserve = reserve;
    failTimeout = timeout;
}


bool Coordinator::hasHigherPriority(const RescueRequest& first, const RescueRequest& second) const
{
    if (first.getUrgency() != second.getUrgency())
    {
        return first.getUrgency() > second.getUrgency();
    }

    if (first.getReportTime() != second.getReportTime())
    {
        return first.getReportTime() < second.getReportTime();
    }

    return first.getId() < second.getId();
}


bool Coordinator::canConsiderRobot(const Robot& robot, const RescueRequest& request) const
{
    if (request.getId() <= 0)
    {
        return false;
    }

    if (request.getState() != "PENDING")
    {
        return false;
    }

    if (request.getAssignedRobotId() != -1)
    {
        return false;
    }

    if (robot.getId() <= 0)
    {
        return false;
    }

    if (robot.isAvailable() == false)
    {
        return false;
    }

    if (robot.canHandle(request.getCategory())  == false)
    {
        return false;
    }

    return true;
}


bool Coordinator::hasEnoughBattery(const Robot& robot, const RescueRequest& request, int routeCost) const
{
    if (routeCost < 0)
    {
        return false;
    }

    long long travelEnergy = routeCost;
    travelEnergy = travelEnergy * batteryPerCostUnit;

    long long workEnergy = request.getDurationTicks(); //getDurationTicks() tells how many ticks required for rescue job 
    workEnergy = workEnergy * batteryPerWorkStep;

    long long requiredBattery = travelEnergy + workEnergy + safetyReserve;

    if (robot.getBattery() >= requiredBattery)
    {
        return true;
    }

    return false;
}


int Coordinator::findBestRobot(const RescueRequest& request) const
{
    int bestRobotIndex = -1;
    int bestRouteCost = 0;

    for (int i = 0; i < robotArraySize; i++)
    {
        if (canConsiderRobot(robots[i], request) == false)
        {
            continue;
        }

        int routeCost = -1;
        int pathLength = 0;

        int* path = environment->findShortestPath(robots[i].getLocation(), request.getLocation(), routeCost, pathLength);

        if (path == nullptr)
        {
            continue;
        }

        delete[] path;

        if (hasEnoughBattery(robots[i], request, routeCost) == false)
        {
            continue;
        }

        if (bestRobotIndex == -1)
        {
            bestRobotIndex = i;
            bestRouteCost = routeCost;
        }
        else if (routeCost < bestRouteCost)
        {
            bestRobotIndex = i;
            bestRouteCost = routeCost;
        }
        else if (routeCost == bestRouteCost)
        {
            if (robots[i].getId() < robots[bestRobotIndex].getId())
            {
                bestRobotIndex = i;
            }
        }
    }

    return bestRobotIndex;
}

bool Coordinator::assignRequest(int robotIndex, int requestIndex)
{
    if (robotIndex < 0 || robotIndex >= robotArraySize)
    {
        return false;
    }

    if (requestIndex < 0 || requestIndex >= requestArraySize)
    {
        return false;
    }

    if (canConsiderRobot(robots[robotIndex], requests[requestIndex]) == false)
    {
        return false;
    }

    int routeCost = -1;
    int pathLength = 0;

    int* path = environment->findShortestPath(robots[robotIndex].getLocation(), requests[requestIndex].getLocation(), routeCost, pathLength);

    if (path == nullptr)
    {
        return false;
    }

    delete[] path;

    if (hasEnoughBattery(robots[robotIndex], requests[requestIndex], routeCost) == false)
    {
        return false;
    }

    if (robots[robotIndex].assignRequest(requests[requestIndex].getId()) == false)
    {
        return false;
    }

    if (requests[requestIndex].assignRobot(robots[robotIndex].getId()) == false)
    {
        robots[robotIndex].clearAssignment();
        robots[robotIndex].setState("AVAILABLE");

        return false;
    }

    pendingRequests->removeRequest(requests[requestIndex].getId());

    return true;
}


void Coordinator::processPendingRequests(int currentTime)
{
    int initialCount = pendingRequests->getSize();

    if (initialCount == 0)
    {
        return;
    }

    int* waitingIndexes = new int[initialCount];
    int waitingCount = 0;

    for (int processed = 0; processed < initialCount; processed++)
    {
        if (pendingRequests->isEmpty())
        {
            break;
        }

        RequestNode next = pendingRequests->extractMax();

        int requestIndex = -1;

        for (int i = 0; i < requestArraySize; i++)
        {
            if (requests[i].getId() == next.requestId)
            {
                requestIndex = i;
                break;
            }
        }

        if (requestIndex == -1)
        {
            continue;
        }

        if (requests[requestIndex].getId() <= 0)
        {
            continue;
        }

        if (requests[requestIndex].getState() != "PENDING")
        {
            continue;
        }

        bool assigned = false;

        if (currentTime >= requests[requestIndex].getReportTime())
        {
            if (shouldFailRequest(requests[requestIndex], currentTime))
            {
                if (requests[requestIndex].markFailed())
                {
                    continue;
                }
            }

            int robotIndex = findBestRobot(requests[requestIndex]);

            if (robotIndex != -1)
            {
                assigned = assignRequest(robotIndex, requestIndex);
            }
        }

        if (assigned == false)
        {
            waitingIndexes[waitingCount] = requestIndex;
            waitingCount++;
        }
    }

    for (int i = 0; i < waitingCount; i++)
    {
        int requestIndex = waitingIndexes[i];

        pendingRequests->insert(requests[requestIndex].getId(), requests[requestIndex].getUrgency(), requests[requestIndex].getReportTime(), requests[requestIndex].getLocation() );
    }

    delete[] waitingIndexes;
}


bool Coordinator::shouldFailRequest(const RescueRequest& request, int currentTime) const
{
    if (request.getId() <= 0)
    {
        return false;
    }

    if (request.getState() != "PENDING")
    {
        return false;
    }

    if (currentTime < request.getReportTime())
    {
        return false;
    }

    int waitingTime = currentTime - request.getReportTime(); // i.e 120-15

    if (waitingTime > failTimeout)
    {
        return true;
    }

    for (int i = 0; i < robotArraySize; i++)
    {
        if (robots[i].getId() <= 0)
        {
            continue;
        }

        if (robots[i].canHandle(request.getCategory()))
        {
            return false;
        }
    }

    return true;
}


bool Coordinator::releaseAssignment(int robotIndex, bool makeAvailable)
{
    if (robotIndex < 0 || robotIndex >= robotArraySize)
    {
        return false;
    }

    if (robots[robotIndex].getId() <= 0)
    {
        return false;
    }

    string nextState = "UNAVAILABLE";

    if (makeAvailable)
    {
        nextState = "AVAILABLE";
    }

    int requestId = robots[robotIndex].getAssignedRequestId();

    if (requestId == -1)
    {
        return robots[robotIndex].setState(nextState);
    }

    int requestIndex = -1;

    for (int i = 0; i < requestArraySize; i++)
    {
        if (requests[i].getId() == requestId)
        {
            requestIndex = i;
            break;
        }
    }

    if (requestIndex == -1)
    {
        return false;
    }

    if (requests[requestIndex].getAssignedRobotId() != robots[robotIndex].getId())
    {
        return false;
    }

    if (requests[requestIndex].resetToPending() == false)
    {
        return false;
    }

    robots[robotIndex].clearAssignment();
    robots[robotIndex].setState(nextState);

    pendingRequests->removeRequest(requestId);

    pendingRequests->insert(requestId, requests[requestIndex].getUrgency(), requests[requestIndex].getReportTime(), requests[requestIndex].getLocation() );

    return true;
}


int* Coordinator::rerouteRobot(int robotIndex, int& pathLength, int& routeCost)
{
    pathLength = 0;
    routeCost = -1;

    if (robotIndex < 0 || robotIndex >= robotArraySize)
    {
        return nullptr;
    }

    if (robots[robotIndex].getId() <= 0)
    {
        return nullptr;
    }

    if (robots[robotIndex].getState() != "TRAVELLING")
    {
        return nullptr;
    }

    int requestId = robots[robotIndex].getAssignedRequestId();

    if (requestId <= 0)
    {
        return nullptr;
    }

    int requestIndex = -1;

    for (int i = 0; i < requestArraySize; i++)
    {
        if (requests[i].getId() == requestId)
        {
            requestIndex = i;
            break;
        }
    }

    if (requestIndex == -1)
    {
        return nullptr;
    }

    if (requests[requestIndex].getState() != "ASSIGNED")
    {
        return nullptr;
    }

    if (requests[requestIndex].getAssignedRobotId() != robots[robotIndex].getId())
    {
        return nullptr;
    }

    int* path = environment->findShortestPath(robots[robotIndex].getLocation(), requests[requestIndex].getLocation(), routeCost, pathLength);

    if (path == nullptr)
    {
        releaseAssignment(robotIndex, true);
        return nullptr;
    }

    if (hasEnoughBattery(robots[robotIndex], requests[requestIndex],routeCost) == false)
    {
        delete[] path;

        pathLength = 0;
        routeCost = -1;

        releaseAssignment(robotIndex, true);
        return nullptr;
    }

    return path;
}


int Coordinator::findNearestChargingStation(int robotIndex, int& routeCost) const
{
    routeCost = -1;
    int bestStationId = -1;

    if (robotIndex < 0 || robotIndex >= robotArraySize)
    {
        return -1;
    }

    if (robots[robotIndex].getId() <= 0)
    {
        return -1;
    }

    for (int locationId = 1; locationId <= environment->getNumLocations(); locationId++)
    {
        Location station = environment->getLocation(locationId);

        if (station.type != "CHARGING")
        {
            continue;
        }

        if (environment->isStationOperational(locationId) == false)
        {
            continue;
        }

        int currentCost = -1;
        int pathLength = 0;

        int* path = environment->findShortestPath(robots[robotIndex].getLocation(), locationId, currentCost, pathLength);

        if (path == nullptr)
        {
            continue;
        }

        delete[] path;

        long long travelEnergy = currentCost;
        travelEnergy = travelEnergy * batteryPerCostUnit;

        if (robots[robotIndex].getBattery() < travelEnergy)
        {
            continue;
        }

        if (bestStationId == -1)
        {
            bestStationId = locationId;
            routeCost = currentCost;
        }
        else if (currentCost < routeCost)
        {
            bestStationId = locationId;
            routeCost = currentCost;
        }
    }

    return bestStationId;
}




