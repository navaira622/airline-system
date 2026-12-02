#include "Sorting.h"
#include <iostream>
#include <iomanip>
using namespace std;

long long Sorting::comparisons = 0;

// ---------- comparison (every sort goes through here) ----------
bool Sorting::lessThan(const Flight* a, const Flight* b, SortKey key) {
    comparisons++;
    switch (key) {
        case BY_PRICE:       return a->price < b->price;
        case BY_ORIGIN:      return a->origin < b->origin;
        case BY_DESTINATION: return a->destination < b->destination;
        case BY_SEATS:       return a->totalSeats < b->totalSeats;
        case BY_DEPARTURE: {                       // "HH:MM" text sorts correctly; no time goes last
            const string ta = a->departure.empty() ? string("99:99") : a->departure;
            const string tb = b->departure.empty() ? string("99:99") : b->departure;
            return ta < tb;
        }
        case BY_ID:
        default:             return a->flightId < b->flightId;
    }
}

// ---------- merge sort ----------
void Sorting::merge(Flight** arr, Flight** temp, int left, int mid, int right, SortKey key) {
    int i = left;        // start of left half
    int j = mid + 1;     // start of right half
    int k = left;        // position in temp

    while (i <= mid && j <= right) {
        // take from the right only if it is strictly smaller: keeps the sort stable
        if (lessThan(arr[j], arr[i], key))
            temp[k++] = arr[j++];
        else
            temp[k++] = arr[i++];
    }
    while (i <= mid)   temp[k++] = arr[i++];
    while (j <= right) temp[k++] = arr[j++];

    for (int x = left; x <= right; x++)
        arr[x] = temp[x];
}

void Sorting::mergeSortHelper(Flight** arr, Flight** temp, int left, int right, SortKey key) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSortHelper(arr, temp, left, mid, key);
    mergeSortHelper(arr, temp, mid + 1, right, key);
    merge(arr, temp, left, mid, right, key);
}

void Sorting::mergeSort(Flight** arr, int n, SortKey key) {
    comparisons = 0;
    if (n <= 1) return;
    Flight** temp = new Flight*[n];
    mergeSortHelper(arr, temp, 0, n - 1, key);
    delete[] temp;
}

// ---------- insertion sort ----------
void Sorting::insertionSort(Flight** arr, int n, SortKey key) {
    comparisons = 0;
    for (int i = 1; i < n; i++) {
        Flight* current = arr[i];
        int j = i - 1;
        // shift bigger items one step right (strict < keeps it stable)
        while (j >= 0 && lessThan(current, arr[j], key)) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = current;
    }
}

// ---------- quick sort ----------
void Sorting::swapPtr(Flight*& a, Flight*& b) {
    Flight* t = a;
    a = b;
    b = t;
}

// Lomuto partition. The middle element is moved to the end and used as the pivot,
// so an already-sorted array (which is what the AVL tree gives us) is not the worst case.
// After this call: everything left of the returned index is smaller than the pivot,
// everything right of it is not smaller, and the pivot is at the returned index.
int Sorting::partition(Flight** arr, int low, int high, SortKey key) {
    int mid = low + (high - low) / 2;
    swapPtr(arr[mid], arr[high]);
    Flight* pivot = arr[high];

    int i = low - 1;                       // last index of the "smaller than pivot" part
    for (int j = low; j < high; j++) {
        if (lessThan(arr[j], pivot, key)) {
            i++;
            swapPtr(arr[i], arr[j]);
        }
    }
    swapPtr(arr[i + 1], arr[high]);        // put the pivot between the two parts
    return i + 1;
}

void Sorting::quickSortHelper(Flight** arr, int low, int high, SortKey key) {
    if (low >= high) return;
    int p = partition(arr, low, high, key);
    quickSortHelper(arr, low, p - 1, key);
    quickSortHelper(arr, p + 1, high, key);
}

void Sorting::quickSort(Flight** arr, int n, SortKey key) {
    comparisons = 0;
    if (n <= 1) return;
    quickSortHelper(arr, 0, n - 1, key);
}

// ---------- counting sort (by seats) ----------
bool Sorting::countingSortBySeats(Flight** arr, int n) {
    comparisons = 0;                       // counting sort never compares two flights
    if (n <= 1) return true;

    int smallest = arr[0]->totalSeats, largest = arr[0]->totalSeats;
    for (int i = 1; i < n; i++) {
        if (arr[i]->totalSeats < smallest) smallest = arr[i]->totalSeats;
        if (arr[i]->totalSeats > largest)  largest = arr[i]->totalSeats;
    }
    long long range = (long long)largest - smallest + 1;
    if (range > 1000000) return false;     // would need a huge counting array

    int* count = new int[range];
    for (int i = 0; i < range; i++) count[i] = 0;

    for (int i = 0; i < n; i++)                    // 1) count each value
        count[arr[i]->totalSeats - smallest]++;
    for (int i = 1; i < range; i++)                // 2) running total = last position of each value
        count[i] += count[i - 1];

    Flight** result = new Flight*[n];
    for (int i = n - 1; i >= 0; i--) {             // 3) go backwards so equal keys keep their order
        int slot = arr[i]->totalSeats - smallest;
        count[slot]--;
        result[count[slot]] = arr[i];
    }
    for (int i = 0; i < n; i++) arr[i] = result[i];

    delete[] result;
    delete[] count;
    return true;
}

// ---------- helpers ----------
long long Sorting::getComparisons() {
    return comparisons;
}

void Sorting::printList(Flight** arr, int n) {
    if (n == 0) { cout << "No flights.\n"; return; }
    cout << left << setw(10) << "ID"
         << setw(14) << "From"
         << setw(14) << "To"
         << setw(10) << "Price"
         << "Seats\n";
    cout << string(54, '-') << "\n";
    for (int i = 0; i < n; i++) {
        cout << left << setw(10) << arr[i]->flightId
             << setw(14) << arr[i]->origin
             << setw(14) << arr[i]->destination
             << setw(10) << fixed << setprecision(0) << arr[i]->price
             << arr[i]->totalSeats << "\n";
    }
}