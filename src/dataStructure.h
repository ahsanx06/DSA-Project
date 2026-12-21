#ifndef DATA_STRUCTURES_H
#define DATA_STRUCTURES_H

#include <string>
using namespace std;

struct Connection {
    int id;
    int destination_id;
    int cost;
    bool isOpen;
};

struct Node
{
    Connection data;
    Node *next;
    public:
    Node()
    {
        next = nullptr;
    }
};

class LinkedList
{
    Node* head;
    Node* tail;

    public:
    LinkedList()
    {
        head = tail = nullptr;
    }
    ~LinkedList()
    {
        Node* current = head;
        while(current != nullptr)
        {
            Node* nextNode = current->next;
            delete current;
            current = nextNode;
        }
    }

    Node* getHead()
    {
        return head;
    }

    void insert(Connection data)
    {
        Node* newnode = new Node();
        newnode->data = data;
        newnode->next = nullptr;

        if(head == nullptr)
        {
            head = newnode;
            tail = newnode;
        }
        else
        {
            tail->next = newnode;
            tail = newnode;
        }
    }
};

struct HeapNode
{
    int loc_id;
    int distance;
};

class MinHeap
{
    HeapNode* HeapArray;
    int capacity;
    int current_size;

    public:
    MinHeap(int cap = 16)
    {
        if(cap < 1)
        {
            cap = 16;
        }
        capacity = cap;
        current_size = 0;
        HeapArray = new HeapNode[capacity];
    }

    ~MinHeap()
    {
        delete[] HeapArray;
    }

    void resize()
    {
        capacity = capacity * 2;
        HeapNode* newArr = new HeapNode[capacity];
        for(int i=0;i<current_size;i++)
        {
            newArr[i] = HeapArray[i];
        }
        delete[] HeapArray;
        HeapArray = newArr;
    }
    
    void heapifyUp(int index)
    {
        while(index !=0 && HeapArray[(index-1)/2].distance>HeapArray[index].distance)
        {
            HeapNode temp = HeapArray[index];
            HeapArray[index] = HeapArray[(index-1)/2];

            HeapArray[(index-1)/2] = temp;

            index = (index-1)/2;
        }
    }

    void heapifyDown(int index)
    {
        int smallestInd = index;
        int leftInd = (index*2)+1;
        int rightInd = (index*2)+2;

        if(leftInd<current_size && HeapArray[leftInd].distance<HeapArray[smallestInd].distance)
        {
            smallestInd = leftInd;
        }
        if(rightInd<current_size && HeapArray[rightInd].distance<HeapArray[smallestInd].distance)
        {
            smallestInd = rightInd;
        }

        if(smallestInd!=index)
        {
            HeapNode temp = HeapArray[index];
            HeapArray[index] = HeapArray[smallestInd];
            HeapArray[smallestInd] = temp;

            heapifyDown(smallestInd);
        }
    }

    void insert(int loc_id,int dist)
    {
        if(current_size == capacity)
        {
            resize();
        }
        HeapArray[current_size].loc_id = loc_id;
        HeapArray[current_size].distance = dist;

        current_size++;

        heapifyUp(current_size-1);
    }

    HeapNode extractMin()
    {
        if(current_size == 0)
        {
            return{-1,-1};
        }

        if(current_size == 1)
        {
            current_size--;
            return HeapArray[0];
        }

        HeapNode min = HeapArray[0];

        HeapArray[0] = HeapArray[current_size -1];

        current_size--;

        heapifyDown(0);

        return min;
    }

    bool isEmpty()
    {
        if(current_size == 0)
        {
            return true;
        }
        return false;
    }
};

struct RequestNode
{
    int requestId;
    int urgency;
    int reportTime;
    int locationId;
};

class RequestMaxHeap
{
    RequestNode* HeapArray;
    int capacity;
    int current_size;

    public:
    RequestMaxHeap(int cap = 16)
    {
        if(cap < 1)
        {
            cap = 16;
        }
        capacity = cap;
        current_size = 0;
        HeapArray = new RequestNode[capacity];
    }

    ~RequestMaxHeap()
    {
        delete[] HeapArray;
    }

    bool isBetter(RequestNode a, RequestNode b)
    {
        if(a.urgency > b.urgency)
        {
            return true;
        }
        if(a.urgency < b.urgency)
        {
            return false;
        }
        if(a.reportTime < b.reportTime)
        {
            return true;
        }
        if(a.reportTime > b.reportTime)
        {
            return false;
        }
        return a.requestId < b.requestId;
    }

    void resize()
    {
        capacity = capacity * 2;
        RequestNode* newArr = new RequestNode[capacity];
        for(int i=0;i<current_size;i++)
        {
            newArr[i] = HeapArray[i];
        }
        delete[] HeapArray;
        HeapArray = newArr;
    }

    void heapifyUp(int index)
    {
        while(index != 0 && isBetter(HeapArray[index], HeapArray[(index-1)/2]))
        {
            RequestNode temp = HeapArray[index];
            HeapArray[index] = HeapArray[(index-1)/2];
            HeapArray[(index-1)/2] = temp;

            index = (index-1)/2;
        }
    }

    void heapifyDown(int index)
    {
        int bestInd = index;
        int leftInd = (index*2)+1;
        int rightInd = (index*2)+2;

        if(leftInd < current_size && isBetter(HeapArray[leftInd], HeapArray[bestInd]))
        {
            bestInd = leftInd;
        }
        if(rightInd < current_size && isBetter(HeapArray[rightInd], HeapArray[bestInd]))
        {
            bestInd = rightInd;
        }

        if(bestInd != index)
        {
            RequestNode temp = HeapArray[index];
            HeapArray[index] = HeapArray[bestInd];
            HeapArray[bestInd] = temp;

            heapifyDown(bestInd);
        }
    }

    void insert(int requestId, int urgency, int reportTime, int locationId)
    {
        if(current_size == capacity)
        {
            resize();
        }
        HeapArray[current_size].requestId = requestId;
        HeapArray[current_size].urgency = urgency;
        HeapArray[current_size].reportTime = reportTime;
        HeapArray[current_size].locationId = locationId;

        current_size++;
        heapifyUp(current_size-1);
    }

    RequestNode peekMax()
    {
        if(current_size == 0)
        {
            return {-1, -1, -1, -1};
        }
        return HeapArray[0];
    }

    RequestNode extractMax()
    {
        if(current_size == 0)
        {
            return {-1, -1, -1, -1};
        }

        if(current_size == 1)
        {
            current_size--;
            return HeapArray[0];
        }

        RequestNode top = HeapArray[0];
        HeapArray[0] = HeapArray[current_size-1];
        current_size--;
        heapifyDown(0);

        return top;
    }

    bool removeRequest(int requestId)
    {
        for(int i=0;i<current_size;i++)
        {
            if(HeapArray[i].requestId == requestId)
            {
                HeapArray[i] = HeapArray[current_size-1];
                current_size--;
                if(i < current_size)
                {
                    heapifyUp(i);
                    heapifyDown(i);
                }
                return true;
            }
        }
        return false;
    }

    bool updateUrgency(int requestId, int newUrgency)
    {
        for(int i=0;i<current_size;i++)
        {
            if(HeapArray[i].requestId == requestId)
            {
                int oldUrgency = HeapArray[i].urgency;
                HeapArray[i].urgency = newUrgency;
                if(newUrgency > oldUrgency)
                {
                    heapifyUp(i);
                }
                else if(newUrgency < oldUrgency)
                {
                    heapifyDown(i);
                }
                return true;
            }
        }
        return false;
    }

    bool isEmpty()
    {
        if(current_size == 0)
        {
            return true;
        }
        return false;
    }

    int getSize()
    {
        return current_size;
    }
};

class IntStack
{
    int* arr;
    int topIndex;
    int capacity;

    public:
    IntStack(int cap = 16)
    {
        if(cap < 1)
        {
            cap = 16;
        }
        capacity = cap;
        topIndex = -1;
        arr = new int[capacity];
    }

    ~IntStack()
    {
        delete[] arr;
    }

    void resize()
    {
        capacity = capacity * 2;
        int* newArr = new int[capacity];
        for(int i=0;i<=topIndex;i++)
        {
            newArr[i] = arr[i];
        }
        delete[] arr;
        arr = newArr;
    }

    void push(int val)
    {
        if(topIndex + 1 == capacity)
        {
            resize();
        }
        topIndex++;
        arr[topIndex] = val;
    }

    int pop()
    {
        if(topIndex == -1)
        {
            return -1;
        }
        int val = arr[topIndex];
        topIndex--;
        return val;
    }

    int peek()
    {
        if(topIndex == -1)
        {
            return -1;
        }
        return arr[topIndex];
    }

    bool isEmpty()
    {
        if(topIndex == -1)
        {
            return true;
        }
        return false;
    }

    int getSize()
    {
        return topIndex + 1;
    }
};

struct QNode
{
    int data;
    QNode* next;
    QNode()
    {
        next = nullptr;
    }
};

class IntQueue
{
    QNode* front;
    QNode* rear;
    int size;

    public:
    IntQueue()
    {
        front = rear = nullptr;
        size = 0;
    }

    ~IntQueue()
    {
        QNode* current = front;
        while(current != nullptr)
        {
            QNode* nextNode = current->next;
            delete current;
            current = nextNode;
        }
    }

    void enqueue(int val)
    {
        QNode* newnode = new QNode();
        newnode->data = val;
        newnode->next = nullptr;

        if(front == nullptr)
        {
            front = newnode;
            rear = newnode;
        }
        else
        {
            rear->next = newnode;
            rear = newnode;
        }
        size++;
    }

    int dequeue()
    {
        if(front == nullptr)
        {
            return -1;
        }
        QNode* temp = front;
        int val = temp->data;
        front = front->next;
        if(front == nullptr)
        {
            rear = nullptr;
        }
        delete temp;
        size--;
        return val;
    }

    int peek()
    {
        if(front == nullptr)
        {
            return -1;
        }
        return front->data;
    }

    bool isEmpty()
    {
        if(size == 0)
        {
            return true;
        }
        return false;
    }

    int getSize()
    {
        return size;
    }
};

#endif