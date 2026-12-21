#pragma once
#include "FileManager.h"
#include "environment.h"
struct RobotTracker {
	int* path = nullptr;
	int pathLength = 0;
	int pathIndex = 0;
	int edgeRemainingCost = 0;
	int workRemainingTicks = 0;
	int targetStationId = -1;

	void clearPath() {
		delete[] path;
		path = nullptr;
		pathLength = 0;
		pathIndex = 0;
		edgeRemainingCost = 0;
	}

	~RobotTracker() {
		delete[] path;
	}
};

class Simulation
{
private:
	File txtfile;
	Logger logger;
	int tick;
	int max_step;
	int speed;
	int battery_per_cost;
	int battery_per_work;
	int recharge_per_step;
	int fail_timeout;
	int safety_reserve;
	Environment* env;
	Robot* robots;
	int numRobots;
	RescueRequest* requests;
	int numRequest;
	Event* event;
	int numEvent;
	int nextEvent;
	RequestMaxHeap* waitingheap;
	Coordinator* coordinator;
	RobotTracker* tracker;
	string info;
	bool terminate_program()
	{
		if (tick >= max_step)
		{
			return 1;
		}
		bool requestDone = 1;
		for (int i = 0; i < numRequest; i++)
		{
			string val = requests[i].getState();
			if ((val != "COMPLETED" && val != "FAILED"))
			{
				requestDone = 0;
				break;
			}
		}
		bool allevents = (nextEvent >= numEvent);
		return (allevents && requestDone);
	}

	int findRobot(int id)
	{
		for (int i = 0; i < numRobots; i++)
		{
			if (robots[i].getId() == id)
				return i;
		}
		return -1;
	}

	int findRequest(int id)
	{
		for (int i = 0; i < numRequest; i++)
		{
			if (requests[i].getId() == id)
				return i;
		}
		return -1;
	}

	void applyEventAtTick()
	{
		while (nextEvent < numEvent && event[nextEvent].time == tick)
		{
			if (event[nextEvent].type == "BLOCK")
			{
				env->toggleConnection(event[nextEvent].targetId, false);
				info = "Event: Connection " + to_string(event[nextEvent].targetId) + " BLOCKED";
				logger.WriteLine(tick, info);
				cout << "Tick " << tick << " " << info << endl;
				//logger apply block
			}
			else if (event[nextEvent].type == "UNBLOCK")
			{
				env->toggleConnection(event[nextEvent].targetId, true);
				info = "Event: Connection " + to_string(event[nextEvent].targetId) + " UNBLOCKED";
				logger.WriteLine(tick, info);
				cout << "Tick " << tick << " " << info << endl;
				//logger apply unblock
			}
			else if (event[nextEvent].type == "STATION_DOWN")
			{
				env->setStationStatus(event[nextEvent].targetId, false);
				info = "Event: Station " + to_string(event[nextEvent].targetId) + " DOWN";
				logger.WriteLine(tick, info);
				cout << "Tick " << tick << " " << info << endl;
				//logger apply station down
			}
			else if (event[nextEvent].type == "STATION_UP")
			{
				env->setStationStatus(event[nextEvent].targetId, true);
				info = "Event: Station " + to_string(event[nextEvent].targetId) + " UP";
				logger.WriteLine(tick, info);
				cout << "Tick " << tick << " " << info << endl;
				//logger apply station up
			}
			else if (event[nextEvent].type == "SET_URGENCY")
			{
				int index = findRequest(event[nextEvent].targetId);
				if (index != -1 && requests[index].setUrgency(event[nextEvent].extraValue))
				{
					if (requests[index].getState() == "PENDING")
					{
						waitingheap->updateUrgency(event[nextEvent].targetId, event[nextEvent].extraValue);
					}
					info = "Event: Request " + to_string(event[nextEvent].targetId) + "urgency updated to " + to_string(event[nextEvent].extraValue);
					logger.WriteLine(tick, info);
					cout << "Tick " << tick << " " << info << endl;
					//logger request has been updated
				}
			}
			else if (event[nextEvent].type == "ROBOT_OFFLINE")
			{
				int index = findRobot(event[nextEvent].targetId);
				if (index != -1)
				{
					bool PrevTask = (robots[index].getAssignedRequestId() != -1);
					tracker[index].clearPath();
					tracker[index].workRemainingTicks = 0;
					tracker[index].targetStationId = -1;
					if (coordinator->releaseAssignment(index, false)) {
						if (PrevTask)
							logger.reassignments++;
						info = "Event: Robot " + to_string(event[nextEvent].targetId) + " went offline";
						logger.WriteLine(tick, info);
						cout << "Tick " << tick << " " << info << endl;
					}
				}
			}
			else if (event[nextEvent].type == "ROBOT_ONLINE") {
				int index = findRobot(event[nextEvent].targetId);
				if (index != -1 && robots[index].setState("AVAILABLE")) {
					info = "Event: Robot " + to_string(event[nextEvent].targetId) + " came online";
					logger.WriteLine(tick, info);
					cout << "Tick " << tick << " " << info << endl;
				}
			}
			nextEvent++;
		}
	}

	void activateNewRequest()
	{
		for (int i = 0; i < numRequest; i++)
		{
			if (requests[i].getReportTime() == tick && requests[i].getState() == "PENDING")
			{
				waitingheap->insert(requests[i].getId(), requests[i].getUrgency(), requests[i].getReportTime(), requests[i].getLocation());
				info = "REQUEST ARRIVED: ID " + to_string(requests[i].getId()) + " at Loc " + to_string(requests[i].getLocation()) + " [" + requests[i].getCategory() + ", Urgency: " + to_string(requests[i].getUrgency()) + "]";
				logger.WriteLine(tick, info);
				cout << "Tick " << tick << " " << info << endl;
			}
		}
	}
	void abortRobotTask(int i, string reason)
	{
		bool hadRequest =robots[i].getAssignedRequestId() != -1;
		int requestId = robots[i].getAssignedRequestId();
		tracker[i].clearPath();
		tracker[i].workRemainingTicks = 0;
		tracker[i].targetStationId = -1;
		if (coordinator->releaseAssignment(i, true))
		{
			if (hadRequest)
				logger.reassignments++;
			info = "Robot " + to_string(robots[i].getId())+ " stopped: " + reason+ " Request: " + to_string(requestId);
			logger.WriteLine(tick, info);
			cout << "Tick "<<tick<<" "<<info << endl;
		}
	}
	void updateRobots()
	{
		for (int i = 0; i < numRobots; i++)
		{
			string val = robots[i].getState();
			if (val == "TRAVELLING")
			{
				int reqID = robots[i].getAssignedRequestId();
				int reqIndex = findRequest(reqID);
				if (reqIndex == -1)
					continue;
				if (tracker[i].path == nullptr)
				{
					int cost = -1, len = 0;
					tracker[i].path = env->findShortestPath(robots[i].getLocation(), requests[reqIndex].getLocation(), cost, len);
					tracker[i].pathLength = len;
					tracker[i].pathIndex = 0;
					tracker[i].edgeRemainingCost = 0;
				}
				if (tracker[i].path == nullptr)
				{
					abortRobotTask(i, "No valid route");
					continue;
				}
					
				if (tracker[i].pathIndex >= tracker[i].pathLength - 1)
				{
					tracker[i].clearPath();
					robots[i].setState("PERFORMING");
					requests[reqIndex].startWork();
					tracker[i].workRemainingTicks = requests[reqIndex].getDurationTicks();
					info = "Robot " + to_string(robots[i].getId()) + " already at Loc " + to_string(robots[i].getLocation()) + " -> PERFORMING Request " + to_string(reqID);
					logger.WriteLine(tick, info);
					cout << "Tick " << tick << " " << info << endl;
					continue;
				}
				if (tracker[i].edgeRemainingCost == 0)
				{
					int curr = tracker[i].path[tracker[i].pathIndex];
					int next = tracker[i].path[tracker[i].pathIndex + 1];
					int edge = -1;
					bool isopen = false;
					if (!env->getRoadInfo(curr, next, edge, isopen) || !isopen)
					{
						int len = 0;
						int cost = -1;
						int* path = coordinator->rerouteRobot(i, len, cost);
						tracker[i].clearPath();
						if (path == nullptr)
						{
							logger.reassignments++;
							info = "REROUTE FAILED: Robot " + to_string(robots[i].getId()) + " released Request " + to_string(reqID) + " back to PENDING";
							logger.WriteLine(tick, info);
							cout << "Tick " << tick << " "<<info << endl;
							continue;
						}
						else
						{
							tracker[i].path = path;
							tracker[i].pathIndex = 0;
							tracker[i].pathLength = len;
							info = "REROUTED: Robot " + to_string(robots[i].getId()) + " found detour for Request " + to_string(reqID) + " (New cost: " + to_string(cost) + ")";
							logger.WriteLine(tick, info);
							cout << "Tick " << tick << " " << info << endl;
							curr = tracker[i].path[0];
							next = tracker[i].path[1];
							env->getRoadInfo(curr, next, edge, isopen);
						}
					}
					tracker[i].edgeRemainingCost = edge;
				}
				int stepDist = 0;
				if (speed < tracker[i].edgeRemainingCost)
					stepDist = speed;
				else
					stepDist = tracker[i].edgeRemainingCost;
				int energy = stepDist * battery_per_cost;
				if (robots[i].consumeBattery(energy))
				{
					tracker[i].edgeRemainingCost -= stepDist;
					logger.total_distance_cost += stepDist;
					logger.total_battery_used += energy;
					info = "Robot " + to_string(robots[i].getId()) + " travelling (Dist: " + to_string(stepDist) + ", Battery left: " + to_string(robots[i].getBattery()) + ")";
					logger.WriteLine(tick, info);
					cout << "Tick " << tick << " " << info << endl;
					if (tracker[i].edgeRemainingCost == 0)
					{
						tracker[i].pathIndex++;
						int nextloc = tracker[i].path[tracker[i].pathIndex];
						robots[i].setLocation(nextloc);
						if (tracker[i].pathIndex == tracker[i].pathLength - 1)
						{
							tracker[i].clearPath();
							robots[i].setState("PERFORMING");
							requests[reqIndex].startWork();
							tracker[i].workRemainingTicks = requests[reqIndex].getDurationTicks();
							info = "Robot " + to_string(robots[i].getId()) + " arrived at Location " + to_string(nextloc) + " Performing Request " + to_string(reqID);
							logger.WriteLine(tick, info);
							cout << "Tick " << tick << " " << info << endl;
						}
					}
				}
				else
				{
					abortRobotTask(i, "Insufficient battery");
				}
			}
			else if (robots[i].getState() == "PERFORMING")
			{
				int reqID = robots[i].getAssignedRequestId();
				int reqIndex = findRequest(reqID);
				if (reqIndex == -1)
					continue;
				if (robots[i].consumeBattery(battery_per_work))
				{
					logger.total_battery_used += battery_per_work;
					info = "Robot " + to_string(robots[i].getId()) + " working on Request " + to_string(reqID) + " (Ticks left: " + to_string(tracker[i].workRemainingTicks) + ", Battery: " + to_string(robots[i].getBattery()) + ")";
					logger.WriteLine(tick, info);
					cout << "Tick " << tick << " " << info << endl;
					tracker[i].workRemainingTicks--;
					if (tracker[i].workRemainingTicks <= 0)
					{
						requests[reqIndex].complete();
						robots[i].clearAssignment();
						robots[i].setState("AVAILABLE");
						int responseTime = tick - requests[reqIndex].getReportTime();
						if (responseTime > logger.max_response_time)
							logger.max_response_time = responseTime;
						info = "Completed: Robot " + to_string(robots[i].getId()) + " finished Request " + to_string(reqID) + " Response time: " + to_string(responseTime) + " ticks";
						logger.WriteLine(tick, info);
						cout << "Tick " << tick << " " << info << endl;
					}
				}
				else
				{
					abortRobotTask(i, "Insufficient battery");
				}
			}
			else if (robots[i].getState() == "RETURNING")
			{
				int stationid = tracker[i].targetStationId;
				if ((stationid == -1) || (!env->isStationOperational(stationid)))
				{
					tracker[i].clearPath();
					tracker[i].targetStationId = -1;
					robots[i].setState("AVAILABLE");
					continue;
				}
				if (tracker[i].path == nullptr)
				{
					int cost = -1;
					int len = 0;
					tracker[i].path = env->findShortestPath(robots[i].getLocation(), stationid, cost, len);
					tracker[i].pathLength = len;
					tracker[i].pathIndex = 0;
					tracker[i].edgeRemainingCost = 0;
				}
				if (tracker[i].path == nullptr)
				{
					tracker[i].targetStationId = -1;
					robots[i].setState("AVAILABLE");
					continue;
				}
				if (tracker[i].pathIndex >= tracker[i].pathLength - 1)
				{
					tracker[i].clearPath();
					robots[i].setState("RECHARGING");
					info = "Robot " + to_string(robots[i].getId()) + " arrived at Station " + to_string(stationid) + " Recharging";
					logger.WriteLine(tick, info);
					cout << "Tick " << tick << " " << info << endl;
					continue;
				}
				if (tracker[i].edgeRemainingCost == 0)
				{
					int curr = tracker[i].path[tracker[i].pathIndex];
					int nextloc = tracker[i].path[tracker[i].pathIndex + 1];
					int edge = -1;
					bool isopen = false;
					if (!env->getRoadInfo(curr, nextloc, edge, isopen) || !isopen)
					{
						tracker[i].clearPath();
						tracker[i].targetStationId = -1;
						robots[i].setState("AVAILABLE");
						continue;
					}
					else
						tracker[i].edgeRemainingCost = edge;
				}
				int stepDist = 0;
				if (speed < tracker[i].edgeRemainingCost)
					stepDist = speed;
				else
					stepDist = tracker[i].edgeRemainingCost;
				int energy = stepDist * battery_per_cost;
				if (robots[i].consumeBattery(energy))
				{
					tracker[i].edgeRemainingCost -= stepDist;
					logger.total_distance_cost += stepDist;
					logger.total_battery_used += energy;
					info = "Robot " + to_string(robots[i].getId()) + " returning to Station " + to_string(stationid) + " Dist: " + to_string(stepDist) + ", Battery left: " + to_string(robots[i].getBattery());
					logger.WriteLine(tick, info);
					cout << "Tick " << tick << " " << info << endl;
					
					
					if (tracker[i].edgeRemainingCost == 0)
					{
						tracker[i].pathIndex++;
						int reachedloc = tracker[i].path[tracker[i].pathIndex];
						robots[i].setLocation(reachedloc);
						if (tracker[i].pathIndex == tracker[i].pathLength - 1)
						{
							tracker[i].clearPath();
							robots[i].setState("RECHARGING");
							info = "Robot " + to_string(robots[i].getId()) + " reached Station " + to_string(reachedloc) + " Recharging";
							logger.WriteLine(tick, info);
							cout << "Tick " << tick << " " << info << endl;
						}
					}
				}
				else
				{
					abortRobotTask(i, "Insufficient battery");
				}
			}
			else if (robots[i].getState() == "RECHARGING")
			{
				int loc = robots[i].getLocation();
				if (!env->isStationOperational(loc))
				{
					tracker[i].targetStationId = -1;
					robots[i].setState("AVAILABLE");
					info = "Robot " + to_string(robots[i].getId()) + " stopped recharging Station " + to_string(loc) + " went Down";
					logger.WriteLine(tick, info);
					cout << "Tick " << tick << " " << info << endl;
				}
				else
				{
					robots[i].recharge(recharge_per_step);
					if (robots[i].getBattery() >= robots[i].getMaxBattery())
					{
						tracker[i].targetStationId = -1;
						robots[i].setState("AVAILABLE");
						info = "Robot " + to_string(robots[i].getId()) + " fully charged " + to_string(robots[i].getBattery()) + "/" + to_string(robots[i].getMaxBattery())+ " Available";
						logger.WriteLine(tick, info);
						cout << "Tick " << tick << " " << info << endl;
					}
				}
			}
		}
	}

	void RobotAssignment()
	{
		string* prevState = new string[numRobots];
		for (int i = 0; i < numRobots; i++)
		{
			prevState[i] = robots[i].getState();
		}
		string* prevReqState = new string[numRequest];
		for (int i = 0; i < numRequest; i++)
		{
			prevReqState[i] = requests[i].getState();
		}
		coordinator->processPendingRequests(tick);
		for (int i = 0; i < numRequest; i++)
		{
			if (prevReqState[i] == "PENDING" && requests[i].getState() == "FAILED")
			{
				info = "FAILED: Request " + to_string(requests[i].getId()) + " marked Failed: timeout or no capable robot";
				logger.WriteLine(tick, info);
				cout << "Tick " << tick << " " << info << endl;
			}
		}
		for (int i = 0; i < numRobots; i++)
		{
			if (prevState[i] == "AVAILABLE" && robots[i].getState() == "TRAVELLING")
			{
				int reqid = robots[i].getAssignedRequestId();
				int reqindex = findRequest(reqid);
				if (reqindex != -1)
				{
					int cost = -1;
					int len = 0;
					tracker[i].clearPath();
					tracker[i].path = env->findShortestPath(robots[i].getLocation(), requests[reqindex].getLocation(), cost, len);
					tracker[i].pathLength = len;
					tracker[i].pathIndex = 0;
					tracker[i].edgeRemainingCost = 0;
					info = "ASSIGNED: Request " + to_string(reqid) + " Robot " + to_string(robots[i].getId()) + " Route cost: " + to_string(cost);
					logger.WriteLine(tick, info);
					cout << "Tick " << tick << " " << info << endl;
				}
			}
			else if (robots[i].isAvailable() && robots[i].getBattery() < robots[i].getMaxBattery() * 0.35)
			{
				int cost = -1;
				int station = coordinator->findNearestChargingStation(i, cost);
				if (station != -1)
				{
					tracker[i].targetStationId = station;
					if (robots[i].getLocation() == station)
					{
						robots[i].setState("RETURNING");
						robots[i].setState("RECHARGING");
					}
					else
					{
						robots[i].setState("RETURNING");
					}
					info = "Low Battery: Robot " + to_string(robots[i].getId()) + " " + to_string(robots[i].getBattery()) + "/" + to_string(robots[i].getMaxBattery()) + " heading to Station " + to_string(station);
					logger.WriteLine(tick, info);
					cout << "Tick " << tick << " " << info<<endl;
				}
			}
		}
		delete[] prevState;
		delete[] prevReqState;
	}

public:
	Simulation()
	{
		tick = 0;
		max_step = 250;
		speed = 1;
		battery_per_cost = 1;
		battery_per_work = 2;
		recharge_per_step = 5;
		fail_timeout = 100;
		safety_reserve = 5;

		env = nullptr;
		robots = nullptr;
		numRobots = 0;
		requests = nullptr;
		numRequest = 0;
		event = nullptr;
		numEvent = 0;
		nextEvent = 0;
		waitingheap = nullptr;
		coordinator = nullptr;
		tracker = nullptr;

		int option;
		string path;
		cout << "Welcome to the AI Rescue Robots Simulation" << endl << endl;
		cout << "Choose between the following txt files to run a simulation " << endl;
		cout << "1: scenario_1_tiny" << endl;
		cout << "2: scenario_2_detour" << endl;
		cout << "3: scenario_3_isolated" << endl;
		cout << "4: scenario_4_conflicts" << endl;
		cout << "5: scenario_5_stress" << endl;
		cout << "6: scenario_provided" << endl;
		cin >> option;
		while ((option < 1) || (option > 6))
		{
			cout << "Option must be between 1 and 6 Inclusive: ";
			cin >> option;
		}
		if (option == 1)
		{
			path = "data/scenario_1_tiny.txt";
		}
		else if (option == 2)
		{
			path = "data/scenario_2_detour.txt";
		}
		else if (option == 3)
		{
			path = "data/scenario_3_isolated.txt";
		}
		else if (option == 4)
		{
			path = "data/scenario_4_conflicts.txt";
		}
		else if (option == 5)
		{
			path = "data/scenario_5_stress.txt";
		}
		else
		{
			path = "data/scenario_provided.txt";
		}
		bool noterror = txtfile.loadTxt(path);
		if (!noterror)
		{
			cout << "TXT file not loaded successfully" << endl;
			return;
		}
		for (int i = 0; i < txtfile.count_simul; i++)
		{
			bool valid = loadData(txtfile.Simulation[i]);
			if (!valid)
			{
				cout << "Invalid simulation parameter" << endl;
				return;
			}
		}
		if (max_step <= 0 || speed <= 0 ||recharge_per_step <= 0)
		{
			cout << "Invalid constants, can not be 0 or negative " << endl;
			return;
		}
		env = new Environment(txtfile.count_loc);
		for (int i = 0; i < txtfile.count_loc; i++)
		{
			env->addLocation(txtfile.location[i].id, txtfile.location[i].name, txtfile.location[i].type);
		}
		for (int i = 0; i < txtfile.count_connection; i++)
		{
			env->addConnection(txtfile.connections[i].id, txtfile.connections[i].locA, txtfile.connections[i].locB, txtfile.connections[i].cost, txtfile.connections[i].isOpen);
		}
		numRobots = txtfile.count_robots;
		robots = new Robot[numRobots];
		for (int i = 0; i < numRobots; i++)
		{
			robots[i] = txtfile.robots[i];
		}
		tracker = new RobotTracker[numRobots];
		numRequest = txtfile.count_requests;
		requests = new RescueRequest[numRequest];
		for (int i = 0; i < numRequest; i++)
		{
			requests[i] = txtfile.requests[i];
		}
		numEvent = txtfile.count_events;
		event = new Event[numEvent];
		for (int i = 0; i < numEvent; i++) {
			event[i] = txtfile.events[i];
		}
		for (int i = 1; i < numEvent; i++)
		{
			Event temp = event[i];
			int j = i - 1;
			while (j >= 0 && event[j].time > temp.time)
			{
				event[j + 1] = event[j];
				j--;
			}
			event[j + 1] = temp;
		}
		nextEvent = 0;
		waitingheap = new RequestMaxHeap(numRequest);
		coordinator = new Coordinator(robots, numRobots, requests, numRequest, env, waitingheap, battery_per_cost, battery_per_work, safety_reserve, fail_timeout);
		logger.OpenFile();
		logger.WriteLine("Simulation Loaded: " + path);
	}

	~Simulation()
	{
		delete coordinator;
		delete waitingheap;
		delete env;
		delete[] robots;
		delete[] requests;
		delete[] event;
		delete[] tracker;
	}

	string removespace(string val)
	{
		string temp = "";
		for (int i = 0; i < val.length(); i++)
		{
			if (val[i] == ' ')
				continue;
			temp = temp + val[i];
		}
		return temp;
	}

	string trim(string input, string& second)
	{
		int i = 0;
		string first = "";
		while (i < input.length() && input[i] != ' ')
		{
			first = first + input[i];
			i++;
		}
		i++;
		for (int j = i; j < input.length(); j++)
		{
			second = second + input[j];
		}
		first = removespace(first);
		second = removespace(second);
		return first;
	}

	bool validate(string val, int& k)
	{
		if (val.empty())
		{
			cout << "Must be a number" << endl;
			return 0;
		}
		for (int i = 0; i < val.length(); i++)
		{
			if ((val[i] < '0') || (val[i] > '9'))
			{
				cout << "Must be integer" << endl;
				return 0;
			}
		}
		if (val.length() > 9)
		{
			cout << "Number is too large" << endl;
			return 0;
		}
		k = stoi(val);
		return 1;
	}

	bool loadData(string value)
	{
		string num = "";
		int val = 0;
		string data = trim(value, num);
		bool valid = validate(num, val);
		if (!valid)
		{
			return 0;
		}
		else
		{
			if (data == "max_steps")
				max_step = val;
			else if (data == "speed")
				speed = val;
			else if (data == "battery_per_cost_unit")
				battery_per_cost = val;
			else if (data == "battery_per_work_step")
				battery_per_work = val;
			else if (data == "recharge_per_step")
				recharge_per_step = val;
			else if (data == "fail_timeout")
				fail_timeout = val;
			else if (data == "safety_reserve")
				safety_reserve = val;
			else
			{
				return 0;
			}
		}
		return 1;
	}
	void showRobots()
	{
		cout << "ROBOTS STATUS"<<endl;
		cout << "Current Tick: " << tick << endl;

		for (int i = 0; i < numRobots; i++)
		{
			cout << "Robot ID: " << robots[i].getId() << endl;
			cout<< "Location: " << robots[i].getLocation() << endl;
			cout<< "Capability: " << robots[i].getCapability() << endl;
			cout<< "State: " << robots[i].getState() << endl;
			cout<< "Battery: " << robots[i].getBattery() <<"/" << robots[i].getMaxBattery()<< "  Assigned Request: " << endl;
			if (robots[i].getAssignedRequestId() == -1)
				cout << "None";
			else
				cout << robots[i].getAssignedRequestId();
			cout << endl << endl;
		}
	}
	bool processOneStep()
	{
		if (coordinator == nullptr || terminate_program())
			return false;
		applyEventAtTick();
		activateNewRequest();
		updateRobots();
		RobotAssignment();
		tick++;
		return true;
	}
	void showRequests()
	{
		cout << "Request Status "<<endl;
		cout << "Current Tick: " << tick << endl;

		for (int i = 0; i < numRequest; i++)
		{
			string state = requests[i].getState();
			if (state == "PENDING" && requests[i].getReportTime() >= tick)
			{
				state = "NOT_REPORTED";
			}
			cout << "Request ID: " << requests[i].getId() << endl;
			cout << "Location: " << requests[i].getLocation() << endl;
			cout<< "Category: " << requests[i].getCategory() << endl;
			cout<< "Urgency: " << requests[i].getUrgency() << endl;
			cout<< "Report Time: " << requests[i].getReportTime() << endl;
			cout<< "Duration: " << requests[i].getDurationTicks() << endl;
			cout<< "State: " << state << endl;
			cout << "Assigned Robot: ";

			if (requests[i].getAssignedRobotId() == -1)
				cout << "None";
			else
				cout << requests[i].getAssignedRobotId();
			cout << endl << endl;
		}
	}
	void showEnvironment()
	{
		env->displayEnvironment();
	}
	void simulate()
	{
		logger.completed_requests = 0;
		logger.failed_requests = 0;
		logger.remaining_requests = 0;
		if (coordinator == nullptr)
			return;
		
		while (processOneStep())
		{
		}
		for (int i = 0; i < numRequest; i++)
		{
			string val = requests[i].getState();
			if (val == "COMPLETED")
				logger.completed_requests++;
			else if (val == "FAILED")
				logger.failed_requests++;
			else
				logger.remaining_requests++;
		}
		logger.WriteFinalStatistics(tick);
	}
};