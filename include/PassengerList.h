#pragma once
#include "Passenger.h"

// Doubly linked list of CONFIRMED passengers of one flight.
// New passengers are added at the tail (we keep a tail pointer, so it is O(1)).
class PassengerList {
private:
    PassengerNode* head;
    PassengerNode* tail;
    int count;

public:
    PassengerList();
    ~PassengerList();
    PassengerList(const PassengerList&) = delete;
    PassengerList& operator=(const PassengerList&) = delete;

    PassengerNode* add(const string& bookingId, const string& name,
                       const string& cnic, int ticketClass, int seat, long long fare = 0);   // O(1)
    PassengerNode* findByBookingId(const string& id) const;              // O(n)
    PassengerNode* findByCnic(const string& cnic) const;                 // O(n)
    PassengerNode* findBySeat(int seat) const;                           // O(n)
    int firstFreeSeat(int totalSeats) const;   // lowest unused seat number, 0 if full
    void unlink(PassengerNode* p);             // remove a node we already hold: O(1)

    int size() const;
    PassengerNode* getHead() const;
    void display() const;
};
