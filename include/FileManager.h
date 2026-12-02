#pragma once
#include <string>
#include "FlightTree.h"
#include "PassengerHash.h"
using namespace std;

// File formats (plain text, comma separated, '#' starts a comment):
//   flights.txt    : flightId,origin,destination,price,seats,departure,status
//                    (older 5-field files without departure/status still load)
//   passengers.txt : C,flightId,bookingId,name,cnic,class,seat,checkedIn,boarded,checkInOrder,fare,owner
//                    W,flightId,bookingId,name,cnic,class,owner    (waiting list, in queue order)
//                    owner = user name of the passenger account that booked ("" when staff booked it)
//                    (older lines without fare / owner still load; the fare is recomputed)
//   meta.txt       : nextBookingNumber,nextCheckInOrder   (so booking IDs are never re-used)
// Pointers are never saved; the lists/queues are rebuilt when loading.
// Every save writes <file>.tmp first and then swaps it in, keeping the old copy as <file>.bak,
// so a crash in the middle of saving cannot destroy the data.
class FileManager {
private:
    static int splitLine(const string& line, string parts[], int maxParts);

public:
    // Return how many records were loaded, or -1 if the file could not be opened.
    // 'skipped' is increased for every damaged line that had to be ignored.
    static int loadFlights(const string& filename, FlightTree& tree, int& skipped);
    // Flights must be loaded first and must already own their PassengerList / Waitlist.
    static int loadPassengers(const string& filename, FlightTree& tree, PassengerHash& index,
                              int& maxBookingNum, int& maxCheckInOrder, int& skipped);
    static bool loadMeta(const string& filename, int& nextBooking, int& nextCheckIn);

    // Return false if the file could not be written
    static bool saveFlights(const string& filename, const FlightTree& tree);
    static bool savePassengers(const string& filename, const FlightTree& tree);
    static bool saveMeta(const string& filename, int nextBooking, int nextCheckIn);
};
