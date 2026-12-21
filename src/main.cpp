#include "Simulation.h"
void menu()
{
	cout << "Options: " << endl;
	cout << "1: Process 1 Time Step" << endl;
	cout << "2: Run Simulation uptil end" << endl;
	cout << "3: Show Environment State" << endl;
	cout << "4: Show Robots Status" << endl;
	cout << "5: Show Request Status" << endl;
	cout << "6: Exit" << endl;
	cout << "Enter option: ";
}
int main()
{
	cout << "----------Welcome to File Simulation---------" << endl;
	Simulation rescuresimulation;
	bool exit = 0;
	int choice = -1;
	while (!exit)
	{
		menu();
		cin >> choice;
		while ((choice < 1) || (choice > 6))
		{
			cout << "Choice must be between 1 and 6" << endl;
			cin >> choice;
		}
		if (choice == 1)
			rescuresimulation.processOneStep();
		else if (choice == 2)
		{
			rescuresimulation.simulate();
			break;
		}	
		else if (choice == 3)
			rescuresimulation.showEnvironment();
		else if (choice == 4)
			rescuresimulation.showRobots();
		else if (choice == 5)
			rescuresimulation.showRequests();
		else
		{
			exit = 1;
			break;
		}
	}
	
}