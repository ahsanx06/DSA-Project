# AI Rescue Robots

This C++ program simulates rescue robots responding to requests on a road map. Robots have different capabilities and limited battery power. Roads can be blocked or reopened while the simulation runs.

## Project folders

- `src` contains the C++ source and header files.
- `data` contains the six scenario text files.
- `output` contains the simulation log.
- `report.pdf` is the final project report.

## Compile and run

Open a terminal in the project folder, where the `src`, `data`, and `output` folders are located. You need a compiler that supports C++11.

On Windows with MinGW g++:

```text
g++ -std=c++11 -O2 src/Coordinator.cpp src/RescueRequest.cpp src/Robot.cpp src/environment.cpp src/main.cpp -o main.exe
main.exe
```



Keep the `data` folder in place and make sure the `output` folder exists before running the program.

## Using the program

First, choose a scenario by number:

1. `scenario_1_tiny.txt`
2. `scenario_2_detour.txt`
3. `scenario_3_isolated.txt`
4. `scenario_4_conflicts.txt`
5. `scenario_5_stress.txt`
6. `scenario_provided.txt`

The next menu lets you:

1. Process one time step.
2. Run the simulation until it ends.
3. Show the environment.
4. Show robot status.
5. Show request status.
6. Exit.

To run the provided scenario and produce final statistics, enter **6** at the first menu and **2** at the second menu.

## Scenario file format

Each scenario is a text file. It starts with `SCENARIO name` and ends with `END`. Lines beginning with `#` are comments. A section name is followed by its number of records.

The sections are `LOCATIONS`, `CONNECTIONS`, `ROBOTS`, `REQUESTS`, and `EVENTS`. `PARAM` lines set values such as the maximum number of steps, speed, battery use, and recharge rate.

- A location record contains an ID, name, and type.
- A connection record contains an ID, two location IDs, road cost, and `OPEN` or `BLOCKED`.
- A robot record contains an ID, start location, capability, maximum battery, and starting battery.
- A request record contains an ID, report time, location, category, urgency from 1 to 5, and work duration.
- An event record contains a time and an action, such as blocking a road, changing urgency, or taking a robot offline.

The six files in `data` show the full input format.

## Output

The program prints events in the terminal and writes a record to `output/logger.txt`. The log includes assignments, movement, completed and failed requests, and changes to roads, robots, and charging stations.

After menu option **2** finishes, the log includes final statistics: total ticks, completed, failed and remaining requests, maximum response time, distance cost, battery consumed, and conflicts or reassignments. Running another scenario overwrites `output/logger.txt`.

In the tested run of `scenario_provided.txt`, all 60 requests were completed in 211 ticks.

## Known limitations

Some malformed input files are not rejected safely. Some charging and movement cases also have problems, as described in `report.pdf`. If you finish by processing individual steps, choose option **2** to write the final statistics.