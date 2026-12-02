#pragma once
#include <string>
using namespace std;

// Ticket classes. The number is also the boarding priority (higher boards first).
enum TicketClass { ECONOMY = 1, BUSINESS = 2, FIRST_CLASS = 3 };

inline string className(int c) {
    if (c == FIRST_CLASS) return "First Class";
    if (c == BUSINESS)    return "Business";
    return "Economy";
}

// Business costs 1.5x the base fare, First Class 2x.
inline double classMultiplier(int c) {
    if (c == FIRST_CLASS) return 2.0;
    if (c == BUSINESS)    return 1.5;
    return 1.0;
}

// Privacy: screens show only the last 4 digits of a CNIC ("*********0123").
// The full number is still kept in memory and in the data file because the
// system needs it to detect duplicate bookings.
inline string maskCnic(const string& cnic) {
    if (cnic.length() <= 4) return cnic;
    return string(cnic.length() - 4, '*') + cnic.substr(cnic.length() - 4);
}

// A confirmed passenger: one node of the doubly linked list inside a flight.
struct PassengerNode {
    string bookingId;      // unique, e.g. "B001"
    string name;
    string cnic;           // 13 digits (use fictional numbers for testing)
    int seatNumber;
    int ticketClass;
    bool checkedIn;
    bool boarded;
    int checkInOrder;      // tie-breaker in the boarding heap (smaller = checked in earlier)
    long long fare;        // what this passenger paid (base price x class multiplier at booking time)
    string owner;          // user name of the passenger account that made the booking ("" = booked by staff)
    PassengerNode* prev;
    PassengerNode* next;

    PassengerNode(const string& bid, const string& n, const string& c, int cls, int seat, long long f = 0)
        : bookingId(bid), name(n), cnic(c), seatNumber(seat), ticketClass(cls),
          checkedIn(false), boarded(false), checkInOrder(0), fare(f),
          prev(nullptr), next(nullptr) {}
};

// A waiting passenger: one node of the standby queue.
struct QueueNode {
    string bookingId;
    string name;
    string cnic;
    int ticketClass;
    string owner;          // see PassengerNode::owner
    QueueNode* next;

    QueueNode(const string& bid, const string& n, const string& c, int cls)
        : bookingId(bid), name(n), cnic(c), ticketClass(cls), next(nullptr) {}
};
