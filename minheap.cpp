#include "minheap.h"

MinHeap::MinHeap()
{
    size = 0;

    for (int i = 0; i < MAX_LOCATIONS; i++)
        position[i] = -1;
}

void MinHeap::swapNodes(int a, int b)
{
    HeapNode temp = heap[a];
    heap[a] = heap[b];
    heap[b] = temp;

    position[heap[a].vertex] = a;
    position[heap[b].vertex] = b;
}

// MIN HEAP: Move smaller value upward
void MinHeap::heapifyUp(int index)
{
    while (index > 0)
    {
        int parent = (index - 1) / 2;

        if (heap[parent].cost <= heap[index].cost)
            break;

        swapNodes(parent, index);
        index = parent;
    }
}

// MIN HEAP: Move larger value downward
void MinHeap::heapifyDown(int index)
{
    while (true)
    {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int smallest = index;

        if (left < size &&
            heap[left].cost < heap[smallest].cost)
        {
            smallest = left;
        }

        if (right < size &&
            heap[right].cost < heap[smallest].cost)
        {
            smallest = right;
        }

        if (smallest == index)
            break;

        swapNodes(index, smallest);
        index = smallest;
    }
}

// MIN HEAP: Insert or decrease cost
void MinHeap::insert(int vertex, double cost)
{
    if (vertex < 0 || vertex >= MAX_LOCATIONS)
        return;

    if (position[vertex] != -1)
    {
        int index = position[vertex];

        if (cost < heap[index].cost)
        {
            heap[index].cost = cost;
            heapifyUp(index);
        }

        return;
    }

    if (size >= MAX_LOCATIONS)
        return;

    heap[size].vertex = vertex;
    heap[size].cost = cost;

    position[vertex] = size;

    size++;
    heapifyUp(size - 1);
}

// MIN HEAP: Remove minimum-cost vertex
HeapNode MinHeap::extractMin()
{
    if (isEmpty())
        return {-1, 0};

    HeapNode minimum = heap[0];

    position[minimum.vertex] = -1;

    size--;

    if (size > 0)
    {
        heap[0] = heap[size];
        position[heap[0].vertex] = 0;

        heapifyDown(0);
    }

    return minimum;
}

bool MinHeap::isEmpty()
{
    return size == 0;
}