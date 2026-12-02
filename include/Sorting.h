#pragma once
#include "Flight.h"

// What to sort by
enum SortKey { BY_ID, BY_PRICE, BY_ORIGIN, BY_DESTINATION, BY_SEATS, BY_DEPARTURE };

// Sorts an array of Flight* (from FlightTree::toArray).
// Only the pointers are reordered; the tree itself is never changed.
class Sorting {
private:
    static long long comparisons;   // counts comparisons of the last sort (for the report)

    static bool lessThan(const Flight* a, const Flight* b, SortKey key);
    static void merge(Flight** arr, Flight** temp, int left, int mid, int right, SortKey key);
    static void mergeSortHelper(Flight** arr, Flight** temp, int left, int right, SortKey key);

    static void swapPtr(Flight*& a, Flight*& b);
    static int partition(Flight** arr, int low, int high, SortKey key);
    static void quickSortHelper(Flight** arr, int low, int high, SortKey key);

public:
    // Merge sort: O(n log n) always, stable
    static void mergeSort(Flight** arr, int n, SortKey key);

    // Insertion sort: O(n^2) worst case, O(n) if nearly sorted, stable
    static void insertionSort(Flight** arr, int n, SortKey key);

    // Quick sort (Week 12): middle element as pivot, O(n log n) on average,
    // O(n^2) worst case, NOT stable, sorts in place.
    static void quickSort(Flight** arr, int n, SortKey key);

    // Counting sort (Week 13): sorts by number of seats WITHOUT comparing flights.
    // O(n + k) where k = (largest seats - smallest seats + 1), stable.
    // Returns false (and changes nothing) if k is too large to be sensible.
    static bool countingSortBySeats(Flight** arr, int n);

    static long long getComparisons();          // comparisons made by the last sort
    static void printList(Flight** arr, int n); // prints a table of flights
};