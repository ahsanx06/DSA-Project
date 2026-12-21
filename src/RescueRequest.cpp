#include "RescueRequest.h"

RescueRequest::RescueRequest()
{
    id = -1;                  // request's identifying number
    location = -1;            // location number where help needed
    category = "";        

    urgency = 0;          
    reportTime = 0;           
    durationTicks = 0;        // ticks required for the rescue 

    state = "PENDING";       
    assignedRobotId = -1;    
}

RescueRequest::RescueRequest(int requestId, int requestReportTime, int requestLocation, string requestCategory, int requestUrgency, int workDuration)
{
    id = requestId;
    location = requestLocation;
    category = requestCategory;

    urgency = requestUrgency;
    reportTime = requestReportTime;
    durationTicks = workDuration;

    state = "PENDING";
    assignedRobotId = -1;
}


bool RescueRequest::assignRobot(int robotId)
{
    if (robotId <= 0 || id <= 0)
    {
        return false;
    }

    if (state != "PENDING" || assignedRobotId != -1)
    {
        return false;
    }

    assignedRobotId = robotId;
    state = "ASSIGNED";

    return true;
}

bool RescueRequest::startWork()
{
    if (state != "ASSIGNED" || assignedRobotId == -1)
    {
        return false;
    }

    state = "IN_PROGRESS";

    return true;
}


bool RescueRequest::complete()
{
    if (state != "IN_PROGRESS" || assignedRobotId == -1)
    {
        return false;
    }

    state = "COMPLETED";

    return true;
}

bool RescueRequest::resetToPending()
{
    if (state != "ASSIGNED" && state != "IN_PROGRESS")
    {
        return false;
    }

    state = "PENDING";
    assignedRobotId = -1;

    return true;
}


bool RescueRequest::markFailed()
{
    if (id <= 0 || state != "PENDING" || assignedRobotId != -1)
    {
        return false;
    }

    state = "FAILED";

    return true;
}

bool RescueRequest::setUrgency(int newUrgency)
{
    if (newUrgency < 1 || newUrgency > 5)
    {
        return false;
    }

    urgency = newUrgency;

    return true;
}


int RescueRequest::getId() const
{
    return id;
}


int RescueRequest::getLocation() const
{
    return location;
}

string RescueRequest::getCategory() const
{
    return category;
}

int RescueRequest::getUrgency() const
{
    return urgency;
}

int RescueRequest::getReportTime() const
{
    return reportTime;
}

int RescueRequest::getDurationTicks() const
{
    return durationTicks;
}

string RescueRequest::getState() const
{
    return state;
}

int RescueRequest::getAssignedRobotId() const
{
    return assignedRobotId;
}





















