#ifndef RESCUE_REQUEST_H
#define RESCUE_REQUEST_H

#include <string>
using namespace std;

class RescueRequest
{
private:
    int id;
    int location;
    string category;

    int urgency;
    int reportTime;
    int durationTicks;

    string state;
    int assignedRobotId;

public:
    RescueRequest();
    RescueRequest(int requestId, int requestReportTime, int requestLocation, string requestCategory, int requestUrgency, int workDuration);
    bool assignRobot(int robotId);
    bool startWork();
    bool complete();
    bool resetToPending();
    bool markFailed();
    bool setUrgency(int newUrgency);

    int getId() const;
    int getLocation() const;
    string getCategory() const;
    int getUrgency() const;
    int getReportTime() const;
    int getDurationTicks() const;
    string getState() const;
    int getAssignedRobotId() const;

};


#endif