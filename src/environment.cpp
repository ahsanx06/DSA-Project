#include "environment.h"

Environment::Environment(int total_locations)
{
    if(total_locations < 0)
    {
        total_locations = 0;
    }
    numLocations = total_locations;
    locations = new Location[numLocations + 1];
    adjacencyList = new LinkedList*[numLocations + 1];
    stationOperational = new bool[numLocations + 1];

    for(int i=0;i<=total_locations;i++)
    {
        locations[i].id = i;
        locations[i].name = " ";
        locations[i].type = "JUNCTION";

        adjacencyList[i] = new LinkedList();

        stationOperational[i] = true;
    }
}

Environment::~Environment()
{
    for(int i=0;i<=numLocations;i++)
    {
        delete adjacencyList[i];
    }
    delete[] adjacencyList;
    delete[] locations;
    delete[] stationOperational;
}

void Environment::addLocation(int id, string name, string type)
{
    if(id>=1 && id<=numLocations)
    {
        locations[id].id = id;
        locations[id].name = name;
        locations[id].type = type;
    }  
}

void Environment::addConnection(int id, int locA, int locB, int cost, bool isOpen)
{
    if(locA < 1 || locA > numLocations || locB < 1 || locB > numLocations || cost < 0)
    {
        return;
    }

    Connection edge1;
    edge1.id = id;
    edge1.destination_id = locB;
    edge1.cost = cost;
    edge1.isOpen = isOpen;

    adjacencyList[locA]->insert(edge1);

    Connection edge2;
    edge2.id = id;
    edge2.destination_id = locA;
    edge2.cost = cost;
    edge2.isOpen = isOpen;

    adjacencyList[locB]->insert(edge2);
}

void Environment::toggleConnection(int connectionID, bool newStatus)
{
    for(int i=1;i<=numLocations;i++)
    {
        Node* current = adjacencyList[i]->getHead();
        while(current!=nullptr)
        {
            if(current->data.id == connectionID)
            {
                current->data.isOpen = newStatus;
            }
            current = current->next;
        }
    }
}

void Environment::setStationStatus(int locationID, bool isOperational)
{
    if(locationID>=1 && locationID<=numLocations)
    {
        stationOperational[locationID] = isOperational;
    }
}

int* Environment::findShortestPath(int startID, int endID, int& totalCost, int& pathLength)
{
    totalCost = -1;
    pathLength = 0;

    if(startID<1 || startID>numLocations || endID<1 || endID>numLocations)
    {
        return nullptr;
    }
    
    if(startID == endID)
    {
        totalCost = 0;
        pathLength = 1;
        int* resultPath = new int[1];
        resultPath[0] = startID;
        return resultPath;
    }

    int INF = 2147483647;
    int* dist = new int[numLocations + 1];
    int* parent = new int[numLocations+1];
    bool* visited = new bool[numLocations+1];
    
    for(int i=0;i<=numLocations;i++)
    {
        dist[i] = INF;
        parent[i] = -1;
        visited[i] = false;
    }

    dist[startID] = 0;
    MinHeap pq(numLocations*4);
    pq.insert(startID,0);

    while(!pq.isEmpty())
    {
        HeapNode current = pq.extractMin();

        int u = current.loc_id;

        if(visited[u])
        {
            continue;
        }
        else
        {
            visited[u] = true;
        }
        if(u==endID)
        {
            break;
        }

        Node* edge = adjacencyList[u]->getHead();
        while(edge!=nullptr)
        {
            if(edge->data.isOpen == false || edge->data.cost < 0)
            {
                edge = edge->next;
                continue;
            }

            int v = edge->data.destination_id;
            int weight = edge->data.cost;

            if(!visited[v] && dist[u] != INF && weight <= INF - dist[u] && dist[v] > weight + dist[u])
            {
                dist[v] = dist[u] + weight;
                parent[v] = u;
                pq.insert(v,dist[v]);
            }
            edge = edge->next;
        }
    }

    if(dist[endID] == INF)
    {
        delete[] dist;
        delete[] parent;
        delete[] visited;
        return nullptr;
    }

    totalCost = dist[endID];

    IntStack pathStack(numLocations + 1);
    int curr = endID;

    while(curr != -1)
    {
        pathStack.push(curr);
        curr = parent[curr];
    }

    pathLength = pathStack.getSize();
    int* resultPath = new int[pathLength];
    for(int i=0;i<pathLength;i++)
    {
        resultPath[i] = pathStack.pop();
    }

    delete[] dist;
    delete[] parent;
    delete[] visited;

    return resultPath;
}

bool Environment::isRouteValid(int* path, int pathLength)
{
    if(path == nullptr || pathLength <= 0)
    {
        return false;
    }

    if(pathLength == 1)
    {
        if(path[0] >= 1 && path[0] <= numLocations)
        {
            return true;
        }
        return false;
    }

    for(int i=0;i<pathLength-1;i++)
    {
        int currentLoc = path[i];
        int nextLoc = path[i+1];

        if(currentLoc < 1 || currentLoc > numLocations || nextLoc < 1 || nextLoc > numLocations)
        {
            return false;
        }

        Node* curr = adjacencyList[currentLoc]->getHead();

        bool flag = false;

        while(curr!=nullptr)
        {
            if(curr->data.destination_id == nextLoc && curr->data.isOpen == true)
            {
                flag = true;
                break;
            }
            curr = curr->next;
        }
        if(!flag)
        {
            return false;
        }
    }
    return true;
}

bool Environment::getRoadInfo(int locA, int locB, int& cost, bool& isOpen)
{
    cost = -1;
    isOpen = false;

    if(locA < 1 || locA > numLocations || locB < 1 || locB > numLocations)
    {
        return false;
    }

    int INF = 2147483647;
    bool foundAny = false;
    bool foundOpen = false;
    int bestCost = INF;

    Node* curr = adjacencyList[locA]->getHead();
    while(curr != nullptr)
    {
        if(curr->data.destination_id == locB)
        {
            if(curr->data.isOpen == true)
            {
                if(!foundOpen || curr->data.cost < bestCost)
                {
                    bestCost = curr->data.cost;
                    foundOpen = true;
                    foundAny = true;
                }
            }
            else if(!foundOpen)
            {
                if(!foundAny || curr->data.cost < bestCost)
                {
                    bestCost = curr->data.cost;
                    foundAny = true;
                }
            }
        }
        curr = curr->next;
    }

    if(foundAny)
    {
        cost = bestCost;
        isOpen = foundOpen;
        return true;
    }
    return false;
}

Location Environment::getLocation(int id)
{
    if(id>=1 && id<=numLocations)
    {
        return locations[id];
    }
    Location invalid;
    invalid.id = -1;
    invalid.name = "";
    invalid.type = "JUNCTION";
    return invalid;
}
void Environment::displayEnvironment()
{
    cout << "ENVIRONMENT STATUS"<<endl;
    for (int i = 1; i <= numLocations; i++)
    {
        cout << "Location ID: " << locations[i].id << endl;
        cout<< "Name: " << locations[i].name << endl;
        cout<< "Type: " << locations[i].type << endl;
        if (locations[i].type == "CHARGING")
        {
            cout << "Station Status: ";
            if (stationOperational[i])
               cout << "UP" << endl;
            else
               cout << "DOWN" << endl;
        }
        Node* curr = adjacencyList[i]->getHead();
        while (curr != nullptr)
        {
            cout << "Connected to: " << curr->data.destination_id<< " Cost: " << curr->data.cost<< " Status: "<< (curr->data.isOpen ? "OPEN" : "BLOCKED")<< endl;

            curr = curr->next;
        }
    }
    
}
bool Environment::isStationOperational(int locationID)
{
    if(locationID>=1 && locationID<=numLocations)
    {
        return stationOperational[locationID];
    }
    return false;
}

int Environment::getNumLocations()
{
    return numLocations;
}