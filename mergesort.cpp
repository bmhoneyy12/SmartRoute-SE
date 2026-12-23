#include "mergesort.h"

// MERGE SORT: Combine sorted halves
void MergeSort::merge(HistoryRecord arr[],
                      int left, int mid, int right,
                      bool byTime)
{
    int n1 = mid - left + 1;
    int n2 = right - mid;

    HistoryRecord* L = new HistoryRecord[n1];
    HistoryRecord* R = new HistoryRecord[n2];

    // Copy elements into temporary arrays
    for (int i = 0; i < n1; i++)
        L[i] = arr[left + i];

    for (int j = 0; j < n2; j++)
        R[j] = arr[mid + 1 + j];

    int i = 0;
    int j = 0;
    int k = left;

    // MERGE SORT: Compare and merge
    while (i < n1 && j < n2)
    {
        double value1;
        double value2;

        // Sort by travel time or distance
        if (byTime)
        {
            value1 = L[i].travelTime;
            value2 = R[j].travelTime;
        }
        else
        {
            value1 = L[i].distance;
            value2 = R[j].distance;
        }

        if (value1 <= value2)
        {
            arr[k] = L[i];
            i++;
        }
        else
        {
            arr[k] = R[j];
            j++;
        }

        k++;
    }

    // Copy remaining elements
    while (i < n1)
    {
        arr[k] = L[i];
        i++;
        k++;
    }

    while (j < n2)
    {
        arr[k] = R[j];
        j++;
        k++;
    }

    // Release temporary memory
    delete[] L;
    delete[] R;
}

// ALGORITHM 3: Merge Sort
void MergeSort::sort(HistoryRecord arr[],
                     int left, int right,
                     bool byTime)
{
    if (left < right)
    {
        // STEP 1: Divide
        int mid = left + (right - left) / 2;

        // STEP 2: Recursively sort both halves
        sort(arr, left, mid, byTime);
        sort(arr, mid + 1, right, byTime);

        // STEP 3: Merge
        merge(arr, left, mid, right, byTime);
    }
}