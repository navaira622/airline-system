#pragma once
#include "Passenger.h"

// FIFO queue of passengers waiting for a seat on one flight (linked nodes).
class Waitlist {
private:
    QueueNode* front;
    QueueNode* rear;
    int count;

public:
    Waitlist();
    ~Waitlist();
    Waitlist(const Waitlist&) = delete;
    Waitlist& operator=(const Waitlist&) = delete;

    void enqueue(const string& bookingId, const string& name, const string& cnic, int ticketClass,
                 const string& owner = ""); // O(1)
    bool dequeue(QueueNode& out);                    // copies the front passenger into out, O(1)
    bool isEmpty() const;
    int size() const;

    QueueNode* findByBookingId(const string& id) const;   // O(n)
    QueueNode* findByCnic(const string& cnic) const;      // O(n)
    bool removeByBookingId(const string& id);             // cancel while waiting, O(n)

    QueueNode* getFront() const;                     // for saving to file
    void display() const;
};
