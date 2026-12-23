#ifndef MINHEAP_H
#define MINHEAP_H

#include "graph.h"

struct HeapNode
{
    int vertex;
    double cost;
};

// DATA STRUCTURE 2: Min Heap
class MinHeap
{
private:
    HeapNode heap[MAX_LOCATIONS];
    int position[MAX_LOCATIONS];
    int size;

    void swapNodes(int a, int b);
    void heapifyUp(int index);
    void heapifyDown(int index);

public:
    MinHeap();

    void insert(int vertex, double cost);
    HeapNode extractMin();
    bool isEmpty();
};

#endif