#pragma once
#include <string>
using namespace std;

// These two classes belong to Partner 2. We only keep pointers to them,
// so FlightTree can be built and tested without their code.
class PassengerList;
class Waitlist;

// Life cycle of a flight:  SCHEDULED -> BOARDING -> DEPARTED
//   SCHEDULED : open for booking, cancelling, check-in
//   BOARDING  : sales closed, gate staff are boarding checked-in passengers
//   DEPARTED  : finished; records are kept for reports, nothing can be changed
enum FlightStatus { FS_SCHEDULED = 0, FS_BOARDING = 1, FS_DEPARTED = 2 };

inline string statusName(int s) {
    if (s == FS_BOARDING) return "Boarding";
    if (s == FS_DEPARTED) return "Departed";
    return "Scheduled";
}

struct Flight {
    string flightId;          // key of the AVL tree, e.g. "PK-301"
    string origin;
    string destination;
    double price;
    int totalSeats;
    string departure;         // "HH:MM" (daily schedule), may be empty for old data
    int status;               // FlightStatus
    PassengerList* passengers;  // stays nullptr until Partner 2's code is joined in
    Waitlist* waitlist;         // same

    Flight()
        : price(0), totalSeats(0), status(FS_SCHEDULED), passengers(nullptr), waitlist(nullptr) {}

    Flight(const string& id, const string& from, const string& to, double p, int seats)
        : flightId(id), origin(from), destination(to), price(p),
          totalSeats(seats), status(FS_SCHEDULED), passengers(nullptr), waitlist(nullptr) {}
};

// One node of the AVL tree
struct FlightNode {
    Flight data;
    FlightNode* left;
    FlightNode* right;
    int height;               // height of the subtree rooted here (a leaf has height 1)

    FlightNode(const Flight& f)
        : data(f), left(nullptr), right(nullptr), height(1) {}
};