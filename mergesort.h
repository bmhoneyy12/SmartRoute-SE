#ifndef MERGESORT_H
#define MERGESORT_H

#include <string>
using namespace std;

struct HistoryRecord
{
    int id;
    string source;
    string destination;
    string path;
    double distance;
    double travelTime;
    string dateTime;
};

// ALGORITHM 3: Merge Sort
class MergeSort
{
private:
    void merge(HistoryRecord arr[],
               int left, int mid, int right,
               bool byTime);

public:
    void sort(HistoryRecord arr[],
              int left, int right,
              bool byTime);
};

#endif