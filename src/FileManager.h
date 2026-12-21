#pragma once
#include "Coordinator.h"
#include <fstream>
#include <string>
#include <iostream>
using namespace std;
struct ConnectionRecord {
	int id;
	int locA;
	int locB;
	int cost;
	bool isOpen;
};

struct Event {
	int time;
	string type;     
	int targetId;   
	int extraValue;  
};
struct File
{
	Robot* robots;
	int count_robots;
	string* Simulation;
	int count_simul;
	Location* location;
	int count_loc;
	ConnectionRecord* connections;
	int count_connection;
	int count_requests;
	RescueRequest* requests;
	Event* events;
	int count_events;
	File():count_robots(0),count_simul(0),count_loc(0),count_connection(0),count_requests(0),count_events(0)
	{
		robots = nullptr;
		location = nullptr;
		connections = nullptr;
		requests = nullptr;
		events=nullptr;
		Simulation = new string[10];
	}
	~File() {
		delete[] Simulation;
		delete[] location;
		delete[] connections;
		delete[] robots;
		delete[] requests;
		delete[] events;
	}
	string parse(string word)
	{
		string line = "";
		for (int i = 0;i < word.length();i++)
		{
			if (word[i] == ' ')
				break;
			line += word[i];
		}
		return line;
	}
	bool loadTxt(string path)
	{
		int status = -1;    //0 for location,1 for connections,2 for robots,3 for requests, 4 for events
		int count=0;
		int actual_count = 0;
		ifstream file(path);
		if (!file.is_open())
		{
			cout << "Unable to open scenario file" << endl;
			return false;
		}
		string line;
		string word;
		while (file >> word)
		{
			if (word[0] == '#')
			{
				getline(file, line);
				continue;
			}
			if (word == "SCENARIO")
			{
				string scenarioName;
				file >> scenarioName;
				continue;
			}
			else if (word == "END")
			{
				if (status != 4 || count != actual_count)
				{
					cout << "Invalid events count" << endl;
					return 0;
				}
				return 1;
			}
				
			else if (word == "PARAM")
			{
				string word1, word2;
				file >> word1;
				file >> word2;
				line = word1 + " "+word2;
				if (count_simul >= 10)
				{
					cout << "Too many parameters" << endl;
					return false;
				}
				Simulation[count_simul++] = line;
				continue;
			}
			else if (word == "LOCATIONS")
			{
				status = 0;
				if (!(file >> count) || count < 0)
				{
					cout << "Invalid section count" << endl;
					return false;
				}
				actual_count = 0;
				location = new Location[count];
				status = 0;
				count_loc = count;
			}
			else if (word == "CONNECTIONS")
			{
				if (count != actual_count)
				{
					cout << "Invalid location count" << endl;
					return 0;
				}
				status = 1;
				if (!(file >> count) || count < 0)
				{
					cout << "Invalid section count" << endl;
					return false;
				}
				actual_count = 0;
				connections = new ConnectionRecord[count];
				count_connection = count;
			}
			else if (word == "ROBOTS")
			{
				if (count != actual_count)
				{
					cout << "Invalid connection count" << endl;
					return 0;
				}
				status = 2;
				if (!(file >> count) || count < 0)
				{
					cout << "Invalid section count" << endl;
					return false;
				}
				actual_count = 0;
				robots = new Robot[count];
				count_robots = count;
			}
			else if (word == "REQUESTS")
			{
				status = 3;
				if (count != actual_count)
				{
					cout << "Invalid robot count" << endl;
					return 0;
				}
				if (!(file >> count) || count < 0)
				{
					cout << "Invalid section count" << endl;
					return false;
				}
				actual_count = 0;
				requests = new RescueRequest[count];
				count_requests = count;
			}
			else if (word == "EVENTS")
			{
				status = 4;
				if (count != actual_count)
				{
					cout << "Invalid request count" << endl;
					return 0;
				}
				if (!(file >> count) || count < 0)
				{
					cout << "Invalid section count" << endl;
					return false;
				}
				actual_count = 0;
				events = new Event[count];
				count_events = count;
			}
			else if (status == 0)
			{
				if (actual_count >= count)
				{
					cout << "Location count invalid";
					return 0;
				}
				location[actual_count].id = stoi(word);
				file >> location[actual_count].name >> location[actual_count].type;
				actual_count++;
				
			}
			else if (status == 1)
			{
				if (actual_count >= count) {
					cout << "Connection count exceeded" << endl;
					return 0;
				}
				int id = stoi(word);
				int locA, locB, cost;
				string statusStr;
				if (!(file >> locA >> locB >> cost >> statusStr)) {
					cout << "Invalid connection record" << endl;
					return 0;
				}
				if (locA == locB || cost <= 0 || (statusStr != "OPEN" && statusStr != "BLOCKED")) {
					cout << "Invalid connection values for ID " << id << endl;
					return 0;
				}
				connections[actual_count].id = id;
				connections[actual_count].locA = locA;
				connections[actual_count].locB = locB;
				connections[actual_count].cost = cost;
				connections[actual_count].isOpen = (statusStr == "OPEN");
				actual_count++;
			}
			else if (status == 2)
			{
				if (actual_count >= count) {
					cout << "Robot count exceeded" << endl;
					return false;
				}
				int id = stoi(word);
				int startLoc, maxBat, initBat;
				string cap;
				if (!(file >> startLoc >> cap >> maxBat >> initBat)) {
					cout << "Invalid robot record" << endl;
					return 0;
				}
				if (initBat > maxBat || initBat < 0 || maxBat <= 0) {
					cout << "Invalid battery values for Robot " << id << endl;
					return 0;
				}
				robots[actual_count] = Robot(id, startLoc, cap, maxBat, initBat);
				actual_count++;
			}
			else if (status == 3)
			{
				if (actual_count >= count) {
					cout << "Request count exceeded" << endl;
					return 0;
				}
				int id = stoi(word);
				int repTime, loc, urg, dur;
				string cat;
				if (!(file >> repTime >> loc >> cat >> urg >> dur)) {
					cout << "Invalid request record" << endl;
					return 0;
				}
				if (urg < 1 || urg > 5 || dur <= 0 || repTime < 0) {
					cout << "Invalid request values for Request " << id << endl;
					return 0;
				}
				requests[actual_count] = RescueRequest(id, repTime, loc, cat, urg, dur);
				actual_count++;
			}
			else if (status == 4)
			{
				if (actual_count >= count) {
					cout << "Event count exceeded" << endl;
					return false;
				}
				int evTime = stoi(word);
				string evType;
				int targetId;
				if (!(file >> evType >> targetId)) {
					cout << "Invalid event record" << endl;
					return false;
				}
				int extra = -1;
				if (evType == "SET_URGENCY") {
					if (!(file >> extra) || extra < 1 || extra > 5) {
						cout << "Invalid SET_URGENCY event" << endl;
						return false;
					}
				}
				events[actual_count].time = evTime;
				events[actual_count].type = evType;
				events[actual_count].targetId = targetId;
				events[actual_count].extraValue = extra;
				actual_count++;
			}
			else
			{
				cout << "Unexpected status: " << word << endl;
				return false;
				}
		}
		cout << "Invalid file: Missing END" << endl;
		return false;
	}
};
class Logger {
private:
	string path;
	ofstream outFile;

public:
	int completed_requests = 0;
	int failed_requests = 0;
	int remaining_requests = 0;
	int reassignments = 0;
	int total_distance_cost = 0;
	int total_battery_used = 0;
	int max_response_time = 0;

	Logger(string filePath = "output/logger.txt") {
		path = filePath;
	}

	~Logger() {
		CloseFile();
	}

	bool OpenFile() {
		outFile.open(path);
		if (!outFile.is_open()) {
			cout << "Error: Could not open log file" << endl;
			return false;
		}
		outFile << "---- AI RESCUE ROBOTS SIMULATION RECORD ----" << endl;
		return true;
	}

	void WriteLine(int tick, string line) {
		if (outFile.is_open()) {
			outFile << "Tick: " << tick << " " << line << "\n";
		}
	}

	void WriteLine(string line) {
		if (outFile.is_open()) {
			outFile << line << "\n";
		}
	}

	void WriteFinalStatistics(int final_tick) {
		string summary = "\n---- FINAL SIMULATION STATISTICS ----\n";
		summary += "Total Ticks Run: " + to_string(final_tick) + "\n";
		summary += "Requests Completed: " + to_string(completed_requests) + "\n";
		summary += "Requests Failed: " + to_string(failed_requests) + "\n";
		summary += "Requests Remaining: " + to_string(remaining_requests) + "\n";
		summary += "Max Response Time: " + to_string(max_response_time) + " ticks\n";
		summary += "Total Distance Cost: " + to_string(total_distance_cost) + "\n";
		summary += "Total Battery Consumed: " + to_string(total_battery_used) + "\n";
		summary += "Conflicts / Reassignments: " + to_string(reassignments) + "\n";

		if (outFile.is_open()) {
			outFile << summary;
		}
		cout << summary;
	}

	void CloseFile() {
		if (outFile.is_open()) {
			outFile.close();
		}
	}
};
