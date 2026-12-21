#include<iostream>
#include "Robot.h"

Robot::Robot()
{
    id = -1;
    location = -1;

    capability = "";
    state = "UNAVAILABLE";

    maxBattery = 0;
    battery = 0;

    assignedRequestId = -1;
}

Robot::Robot(int robotId, int startLocation, string robotCapability, int maximumBattery, int initialBattery)
{
    id = robotId;
    location = startLocation;

    capability = robotCapability;
    state = "AVAILABLE";

    maxBattery = maximumBattery;
    battery = initialBattery;

    assignedRequestId = -1;
}


bool Robot::isAvailable() const
{
    return state == "AVAILABLE" && assignedRequestId == -1;
}

bool Robot::canHandle(string requestCategory) const
{
    return capability == "GENERAL" || capability == requestCategory;
}

void Robot::setLocation(int newLocation)
{
    location = newLocation;
}


bool Robot::setState(string newState)
{
    if (newState == state)
    {
        return true;
    }

    if (newState == "AVAILABLE")
    {
        if (assignedRequestId == -1)
        {
            state = newState;
            return true;
        }
    }
    else if (newState == "PERFORMING")
    {
        if (state == "TRAVELLING" && assignedRequestId != -1)
        {
            state = newState;
            return true;
        }
    }
    else if (newState == "RETURNING")
    {
        if ((state == "AVAILABLE" || state == "RECHARGING") &&
            assignedRequestId == -1)
        {
            state = newState;
            return true;
        }
    }
    else if (newState == "RECHARGING")
    {
        if (state == "RETURNING" && assignedRequestId == -1)
        {
            state = newState;
            return true;
        }
    }
    else if (newState == "UNAVAILABLE")
    {
        if (assignedRequestId == -1)
        {
            state = newState;
            return true;
        }
    }

    return false;
}


bool Robot::consumeBattery(int amount)
{
    if (amount < 0 || amount > battery)
    {
        return false;
    }

    battery = battery - amount;
    return true;
}

void Robot::recharge(int amount)
{
    if (amount <= 0)
    {
        return;
    }

    int remainingCapacity = maxBattery - battery;

    if (amount >= remainingCapacity)
    {
        battery = maxBattery;
    }
    else
    {
        battery = battery + amount;
    }
}


bool Robot::assignRequest(int requestId)
{
    if (requestId <= 0 || isAvailable() == false)
    {
        return false;
    }

    assignedRequestId = requestId;
    state = "TRAVELLING";

    return true;
}

void Robot::clearAssignment()
{
    assignedRequestId = -1;
}

int Robot::getId() const
{
    return id;
}

int Robot::getLocation() const
{
    return location;
}

string Robot::getCapability() const
{
    return capability;
}

string Robot::getState() const
{
    return state;
}

int Robot::getBattery() const
{
    return battery;
}

int Robot::getMaxBattery() const
{
    return maxBattery;
}

int Robot::getAssignedRequestId() const
{
    return assignedRequestId;
}





