#include "stack.h"

Stack::Stack()
{
    top = -1;
}

// STACK: Push operation
void Stack::push(int value)
{
    if (isFull())
        return;

    top++;
    arr[top] = value;
}

// STACK: Pop operation
int Stack::pop()
{
    if (isEmpty())
        return -1;

    int value = arr[top];
    top--;

    return value;
}

int Stack::peek()
{
    if (isEmpty())
        return -1;

    return arr[top];
}

bool Stack::isEmpty()
{
    return top == -1;
}

bool Stack::isFull()
{
    return top == MAX_LOCATIONS - 1;
}