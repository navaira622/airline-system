#include "AirlineSystem.h"
#include "FileManager.h"
#include "PassengerList.h"
#include "Waitlist.h"
#include "Utils.h"
#include <iostream>
using namespace std;

AirlineSystem::AirlineSystem(const string& dataFolder)
    : audit(dataFolder + "/audit.log"), dataDir(dataFolder), current(nullptr), firstRun(false),
      nextBookingNum(1), nextCheckInOrder(1), graphWarned(0), exitRequested(false) {}

AirlineSystem::~AirlineSystem() {
    freeAllContainers();     // the tree does not own passengers/waitlists, so we free them here
}

string AirlineSystem::flightsFile() const    { return dataDir + "/flights.txt"; }
string AirlineSystem::passengersFile() const { return dataDir + "/passengers.txt"; }
string AirlineSystem::metaFile() const       { return dataDir + "/meta.txt"; }
string AirlineSystem::staffFile() const      { return dataDir + "/staff.txt"; }

// ---------------------------------------------------------------- helpers
int AirlineSystem::availableSeats(const Flight* f) {
    return f->totalSeats - f->passengers->size();
}

bool AirlineSystem::openForSale(const Flight* f) {
    return f->status == FS_SCHEDULED;
}

bool AirlineSystem::can(Permission p) const {
    return current != nullptr && roleCan(current->role, p);
}

void AirlineSystem::logAction(const string& action, const string& detail) {
    audit.record(current ? current->username : string("-"), action, detail);
}

void AirlineSystem::attachContainers() {
    int n = flights.size();
    if (n == 0) return;
    Flight** list = new Flight*[n];
    flights.toArray(list, n);
    for (int i = 0; i < n; i++) {
        if (!list[i]->passengers) list[i]->passengers = new PassengerList();
        if (!list[i]->waitlist)   list[i]->waitlist = new Waitlist();
    }
    delete[] list;
}

void AirlineSystem::freeContainers(Flight* f) {
    delete f->passengers;
    delete f->waitlist;
    f->passengers = nullptr;
    f->waitlist = nullptr;
}

void AirlineSystem::freeAllContainers() {
    int n = flights.size();
    if (n == 0) return;
    Flight** list = new Flight*[n];
    flights.toArray(list, n);
    for (int i = 0; i < n; i++) freeContainers(list[i]);
    delete[] list;
}

// The route network only contains flights that staff can still sell: scheduled and not full.
void AirlineSystem::rebuildGraph() {
    graph.clear();
    int n = flights.size();
    if (n == 0) return;
    Flight** list = new Flight*[n];
    flights.toArray(list, n);
    int skipped = 0;
    for (int i = 0; i < n; i++) {
        if (!openForSale(list[i]) || availableSeats(list[i]) <= 0) continue;
        if (!graph.addRoute(list[i]->origin, list[i]->destination, (long long)list[i]->price, list[i]->flightId))
            skipped++;
    }
    delete[] list;
    if (skipped > graphWarned)
        cout << "WARNING: " << skipped << " flight(s) are not in the route network "
             << "(more than " << MAX_CITIES << " cities or an invalid price).\n";
    graphWarned = skipped;
}

void AirlineSystem::rebuildCnicIndex() {
    cnicIndex.clear();
    int n = flights.size();
    if (n == 0) return;
    Flight** list = new Flight*[n];
    flights.toArray(list, n);
    for (int i = 0; i < n; i++) {
        for (PassengerNode* p = list[i]->passengers->getHead(); p; p = p->next) cnicIndex.add(p->cnic);
        for (QueueNode* w = list[i]->waitlist->getFront(); w; w = w->next)      cnicIndex.add(w->cnic);
    }
    delete[] list;
}

string AirlineSystem::newBookingId() {
    string num = to_string(nextBookingNum++);
    while (num.length() < 3) num = "0" + num;
    return "B" + num;
}

bool AirlineSystem::hasCnicOnFlight(Flight* f, const string& cnic) const {
    if (cnicIndex.countOf(cnic) == 0) return false;      // hash lookup: no booking anywhere, no scan needed
    return f->passengers->findByCnic(cnic) != nullptr || f->waitlist->findByCnic(cnic) != nullptr;
}

void AirlineSystem::commit() {
    rebuildGraph();
    save(false);
}

// ---------------------------------------------------------------- flights
bool AirlineSystem::addFlight(const string& id, const string& from, const string& to,
                              double price, int seats, const string& departure) {
    Flight f(id, from, to, price, seats);
    f.departure = departure;
    if (!flights.insert(f)) return false;      // AVL TREE insert (rebalances with rotations), O(log n)
    attachContainers();
    return true;
}

int AirlineSystem::removeFlight(const string& id) {
    Flight* f = flights.search(id);
    if (!f) return -1;

    int dropped = 0;
    // forget every booking of this flight in the hash tables
    for (PassengerNode* p = f->passengers->getHead(); p; p = p->next) {
        index.remove(p->bookingId); cnicIndex.drop(p->cnic); dropped++;
    }
    for (QueueNode* w = f->waitlist->getFront(); w; w = w->next) {
        index.remove(w->bookingId); cnicIndex.drop(w->cnic); dropped++;
    }

    freeContainers(f);       // must happen BEFORE remove() (see FlightTree.h notes)
    flights.remove(id);      // AVL TREE delete (rebalances with rotations), O(log n)
    return dropped;
}

// Changes price / capacity / departure time of a scheduled flight.
// New seats are given to waiting passengers straight away.
bool AirlineSystem::editFlight(Flight* f, double price, int seats, const string& departure,
                               string& error, int& promoted) {
    promoted = 0;
    if (f->status != FS_SCHEDULED) { error = "Only scheduled flights can be edited."; return false; }
    if (price <= 0)                { error = "Price must be positive."; return false; }
    if (!departure.empty() && !Utils::isValidTime(departure)) { error = "Invalid departure time."; return false; }
    int highestSeat = 0;
    for (PassengerNode* p = f->passengers->getHead(); p; p = p->next)
        if (p->seatNumber > highestSeat) highestSeat = p->seatNumber;
    if (seats < 1 || seats > 500)  { error = "Seats must be between 1 and 500."; return false; }
    if (seats < highestSeat) {
        error = "Cannot go below seat " + to_string(highestSeat) + ": a passenger is sitting there. "
                "Move or cancel that passenger first.";
        return false;
    }
    f->price = price;
    f->totalSeats = seats;
    f->departure = departure;
    string ids;
    promoted = promoteWaitlist(f, ids);
    if (promoted > 0) logAction("PROMOTE", "Waiting list promoted after capacity change on " + f->flightId + ": " + ids);
    return true;
}

// ---------------------------------------------------------------- booking
string AirlineSystem::bookConfirmed(Flight* f, const string& name, const string& cnic,
                                    int cls, int& seat, const string& owner) {
    seat = f->passengers->firstFreeSeat(f->totalSeats);
    string id = newBookingId();
    long long fare = (long long)(f->price * classMultiplier(cls));
    PassengerNode* p = f->passengers->add(id, name, cnic, cls, seat, fare);   // doubly linked list
    p->owner = owner;
    index.insert(id, f->flightId);                                            // hash table
    cnicIndex.add(cnic);
    if (owner.empty()) undo.push(id, f->flightId);     // undo is a staff feature (stack)
    return id;
}

string AirlineSystem::bookWaitlisted(Flight* f, const string& name, const string& cnic, int cls,
                                     const string& owner) {
    string id = newBookingId();
    f->waitlist->enqueue(id, name, cnic, cls, owner);                         // FIFO queue
    index.insert(id, f->flightId);
    cnicIndex.add(cnic);
    if (owner.empty()) undo.push(id, f->flightId);
    return id;
}

// A passenger account may only see and change bookings it created itself.
bool AirlineSystem::ownedByCurrentUser(const string& bookingId) const {
    if (!current) return false;
    string flightId;
    if (!index.find(bookingId, flightId)) return false;
    Flight* f = flights.search(flightId);                   // AVL search, O(log n)
    if (!f) return false;
    PassengerNode* p = f->passengers->findByBookingId(bookingId);
    if (p) return p->owner == current->username;
    QueueNode* w = f->waitlist->findByBookingId(bookingId);
    return w && w->owner == current->username;
}

// Moves passengers from the front of the queue (FIFO) into free seats.
int AirlineSystem::promoteWaitlist(Flight* f, string& promotedIds) {
    int n = 0;
    while (availableSeats(f) > 0 && !f->waitlist->isEmpty()) {
        QueueNode q("", "", "", 1);
        f->waitlist->dequeue(q);
        int seat = f->passengers->firstFreeSeat(f->totalSeats);
        long long fare = (long long)(f->price * classMultiplier(q.ticketClass));
        PassengerNode* np = f->passengers->add(q.bookingId, q.name, q.cnic, q.ticketClass, seat, fare);
        np->owner = q.owner;                       // the booking stays on the same passenger account
        if (current && current->role == ROLE_USER)       // never show another passenger's name
            cout << ">> A passenger from the waiting list was confirmed on the freed seat.\n";
        else
            cout << ">> Waiting list: " << q.name << " (" << q.bookingId
                 << ") is now CONFIRMED on seat " << seat << ".\n";
        if (n > 0) promotedIds += ", ";
        promotedIds += q.bookingId;
        n++;
    }
    return n;
}

int AirlineSystem::cancelBooking(const string& bookingId, string& promotedIds) {
    promotedIds = "";
    string flightId;
    if (!index.find(bookingId, flightId)) return 0;
    Flight* f = flights.search(flightId);
    if (!f) return 0;
    if (f->status == FS_DEPARTED) return 3;

    PassengerNode* p = f->passengers->findByBookingId(bookingId);
    if (p) {
        if (p->boarded) return 2;                  // already on the plane
        int freedSeat = p->seatNumber;
        string who = p->name;
        cnicIndex.drop(p->cnic);                   // before unlink(): unlink deletes the node
        f->passengers->unlink(p);                  // O(1): we already hold the node
        index.remove(bookingId);

        cout << "Booking " << bookingId << " (" << who << ") cancelled. Seat "
             << freedSeat << " is free.\n";
        promoteWaitlist(f, promotedIds);           // first waiting passenger takes the seat
        return 1;
    }

    QueueNode* waiting = f->waitlist->findByBookingId(bookingId);
    if (waiting) {
        cnicIndex.drop(waiting->cnic);             // before removal: the node is deleted there
        f->waitlist->removeByBookingId(bookingId);
        index.remove(bookingId);
        cout << "Booking " << bookingId << " removed from the waiting list of " << flightId << ".\n";
        return 1;
    }
    return 0;
}

bool AirlineSystem::checkInPassenger(const string& bookingId, string& message) {
    string flightId;
    if (!index.find(bookingId, flightId)) { message = "No booking with that ID."; return false; }
    Flight* f = flights.search(flightId);
    if (!f) { message = "Flight not found."; return false; }
    if (f->status == FS_DEPARTED) { message = "Flight " + flightId + " has already departed."; return false; }

    PassengerNode* p = f->passengers->findByBookingId(bookingId);
    if (!p) { message = "This passenger is still on the waiting list and cannot check in."; return false; }
    if (p->boarded) { message = "Passenger has already boarded."; return false; }
    if (p->checkedIn) { message = "Passenger is already checked in."; return false; }

    p->checkedIn = true;
    p->checkInOrder = nextCheckInOrder++;
    message = p->name + " checked in on " + flightId + ", seat " + to_string(p->seatNumber) + ".";
    return true;
}

bool AirlineSystem::changeSeat(const string& bookingId, int newSeat, string& message) {
    string flightId;
    if (!index.find(bookingId, flightId)) { message = "No booking with that ID."; return false; }
    Flight* f = flights.search(flightId);
    if (!f) { message = "Flight not found."; return false; }
    if (f->status == FS_DEPARTED) { message = "Flight " + flightId + " has already departed."; return false; }
    PassengerNode* p = f->passengers->findByBookingId(bookingId);
    if (!p) { message = "Waiting-list passengers do not have a seat yet."; return false; }
    if (p->boarded) { message = "Passenger has already boarded."; return false; }
    if (newSeat < 1 || newSeat > f->totalSeats) {
        message = "Seat must be between 1 and " + to_string(f->totalSeats) + "."; return false;
    }
    if (newSeat == p->seatNumber) { message = "Passenger is already in that seat."; return false; }
    PassengerNode* other = f->passengers->findBySeat(newSeat);
    if (other) { message = "Seat " + to_string(newSeat) + " is taken by " + other->bookingId + "."; return false; }
    message = p->name + " moved from seat " + to_string(p->seatNumber) + " to seat " + to_string(newSeat) + ".";
    p->seatNumber = newSeat;
    return true;
}

// BOARDING -> DEPARTED. Passengers who never boarded are no-shows (their records stay for the
// reports). Anyone still on the waiting list is released: the flight has left without them.
bool AirlineSystem::departFlight(Flight* f, int& boarded, int& noShows, int& waitlistCleared) {
    boarded = noShows = waitlistCleared = 0;
    if (f->status != FS_BOARDING) return false;
    for (PassengerNode* p = f->passengers->getHead(); p; p = p->next) {
        if (p->boarded) boarded++; else noShows++;
    }
    QueueNode q("", "", "", 1);
    while (f->waitlist->dequeue(q)) {
        index.remove(q.bookingId);
        cnicIndex.drop(q.cnic);
        waitlistCleared++;
    }
    f->status = FS_DEPARTED;
    return true;
}

// ---------------------------------------------------------------- files
bool AirlineSystem::load() {
    Utils::ensureDir(dataDir);
    int skipped = 0;

    int nf = FileManager::loadFlights(flightsFile(), flights, skipped);
    if (nf < 0) cout << "No flights file found - starting with an empty system.\n";
    else        cout << "Loaded " << nf << " flights.\n";
    attachContainers();

    int maxBooking = 0, maxOrder = 0;
    int np = FileManager::loadPassengers(passengersFile(), flights, index, maxBooking, maxOrder, skipped);
    if (np >= 0) cout << "Loaded " << np << " passenger records.\n";
    rebuildCnicIndex();

    int metaBooking = 1, metaOrder = 1;
    FileManager::loadMeta(metaFile(), metaBooking, metaOrder);     // missing file is fine
    nextBookingNum = (maxBooking + 1 > metaBooking) ? maxBooking + 1 : metaBooking;
    nextCheckInOrder = (maxOrder + 1 > metaOrder) ? maxOrder + 1 : metaOrder;

    int staffSkipped = 0;
    int nstaff = staff.load(staffFile(), staffSkipped);
    skipped += staffSkipped;
    if (nstaff <= 0) {
        firstRun = true;           // no accounts: the first-time setup creates the administrator
        if (nstaff == 0) cout << "WARNING: the account file had no usable accounts; please create a new administrator.\n";
    }
    if (skipped > 0)
        cout << "WARNING: " << skipped << " damaged line(s) in the data files were ignored.\n";

    rebuildGraph();
    if (skipped > 0) save(false);
    return true;
}

bool AirlineSystem::save(bool verbose) {
    Utils::ensureDir(dataDir);
    bool a = FileManager::saveFlights(flightsFile(), flights);
    bool b = FileManager::savePassengers(passengersFile(), flights);
    bool c = FileManager::saveMeta(metaFile(), nextBookingNum, nextCheckInOrder);
    bool d = staff.save(staffFile());
    bool ok = a && b && c && d;
    if (!ok)          cout << "WARNING: could not write the data files in '" << dataDir << "'. Changes are NOT saved!\n";
    else if (verbose) cout << "Data saved.\n";
    return ok;
}
