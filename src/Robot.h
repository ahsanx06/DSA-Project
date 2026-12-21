#ifndef ROBOT_H
#define ROBOT_H

#include <string>
using namespace std;

class Robot
{
private:
    int id;
    int location;

    string capability;
    string state;

    int maxBattery;
    int battery;

    int assignedRequestId;

public:
    // Function declarations will be added next.
    Robot();
    Robot(int robotId, int startLocation, string robotCapability, int maximumBattery, int initialBattery);

    bool isAvailable() const;
    bool canHandle(string requestCategory) const;
    void setLocation(int newLocation);
    bool setState(string newState);
    bool consumeBattery(int amount);
    void recharge(int amount);
    bool assignRequest(int requestId);
    void clearAssignment();

    int getId() const;
    int getLocation() const;
    string getCapability() const;
    string getState() const;
    int getBattery() const;
    int getMaxBattery() const;
    int getAssignedRequestId() const;


};

#endif