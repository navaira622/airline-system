#include "BoardingHeap.h"
using namespace std;

BoardingHeap::BoardingHeap(int cap) : count(0), capacity(cap > 0 ? cap : 1) {
    data = new PassengerNode*[capacity];
}

BoardingHeap::~BoardingHeap() { delete[] data; }

// true if a must board before b
bool BoardingHeap::higher(const PassengerNode* a, const PassengerNode* b) {
    if (a->ticketClass != b->ticketClass) return a->ticketClass > b->ticketClass;
    return a->checkInOrder < b->checkInOrder;
}

// parent = (i-1)/2, left = 2i+1, right = 2i+2
void BoardingHeap::heapifyUp(int i) {
    while (i > 0) {
        int parent = (i - 1) / 2;
        if (!higher(data[i], data[parent])) break;
        PassengerNode* t = data[i]; data[i] = data[parent]; data[parent] = t;
        i = parent;
    }
}

void BoardingHeap::heapifyDown(int i) {
    while (true) {
        int l = 2 * i + 1, r = 2 * i + 2, best = i;
        if (l < count && higher(data[l], data[best])) best = l;
        if (r < count && higher(data[r], data[best])) best = r;
        if (best == i) break;
        PassengerNode* t = data[i]; data[i] = data[best]; data[best] = t;
        i = best;
    }
}

bool BoardingHeap::insert(PassengerNode* p) {
    if (count >= capacity) return false;
    data[count] = p;
    heapifyUp(count);
    count++;
    return true;
}

PassengerNode* BoardingHeap::extractMax() {
    if (count == 0) return nullptr;
    PassengerNode* top = data[0];
    count--;
    data[0] = data[count];      // move last element to the root
    heapifyDown(0);
    return top;
}

bool BoardingHeap::isEmpty() const { return count == 0; }
int BoardingHeap::size() const { return count; }
