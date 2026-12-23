#include "queue.h"

Queue::Queue()
{
    front = 0;
    rear = -1;
    count = 0;
}

// QUEUE: Insert at rear
void Queue::enqueue(int value)
{
    if (isFull())
        return;

    rear = (rear + 1) % MAX_LOCATIONS;

    arr[rear] = value;
    count++;
}

// QUEUE: Remove from front
int Queue::dequeue()
{
    if (isEmpty())
        return -1;

    int value = arr[front];

    front = (front + 1) % MAX_LOCATIONS;

    count--;

    return value;
}

bool Queue::isEmpty()
{
    return count == 0;
}

bool Queue::isFull()
{
    return count == MAX_LOCATIONS;
}