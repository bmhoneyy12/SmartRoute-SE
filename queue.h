#ifndef QUEUE_H
#define QUEUE_H

#include "graph.h"

// DATA STRUCTURE 3: Queue
class Queue
{
private:
    int arr[MAX_LOCATIONS];
    int front;
    int rear;
    int count;

public:
    Queue();

    void enqueue(int value);
    int dequeue();
    bool isEmpty();
    bool isFull();
};

#endif