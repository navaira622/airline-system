#pragma once
#include "Passenger.h"

// Max-heap stored in an array. Stores POINTERS to passengers (no copies), so the
// permanent passenger record is never touched.
// Priority: higher ticket class first; same class -> earlier check-in first.
class BoardingHeap {
private:
    PassengerNode** data;
    int count;
    int capacity;

    static bool higher(const PassengerNode* a, const PassengerNode* b);
    void heapifyUp(int i);
    void heapifyDown(int i);

public:
    explicit BoardingHeap(int capacity);
    ~BoardingHeap();
    BoardingHeap(const BoardingHeap&) = delete;
    BoardingHeap& operator=(const BoardingHeap&) = delete;

    bool insert(PassengerNode* p);       // O(log n), false if full
    PassengerNode* extractMax();         // O(log n), nullptr if empty
    bool isEmpty() const;
    int size() const;
};
