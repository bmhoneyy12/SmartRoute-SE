#ifndef STACK_H
#define STACK_H

#include "graph.h"

// DATA STRUCTURE 4: Stack
class Stack
{
private:
    int arr[MAX_LOCATIONS];
    int top;

public:
    Stack();

    void push(int value);
    int pop();
    int peek();
    bool isEmpty();
    bool isFull();
};

#endif