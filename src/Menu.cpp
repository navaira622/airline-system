#include "AirlineSystem.h"
#include "PassengerList.h"
#include "Waitlist.h"
#include "BoardingHeap.h"
#include "Sorting.h"
#include "Utils.h"
#include <iostream>
#include <iomanip>
using namespace std;
using namespace Utils;

// ---------------------------------------------------------------- main menu (role based)
struct MenuEntry {
    const char* label;
    Permission needs;      // the entry is only shown to roles that have this permission
    int code;
};

static const MenuEntry MAIN_MENU[] = {
    // ----- passenger (user) screens -----
    { "Available flights",                           P_USER_BROWSE,      16 },
    { "Search flights by route",                     P_USER_BROWSE,      17 },
    { "Book a ticket",                               P_USER_BOOK,        18 },
    { "My bookings",                                 P_USER_MY_BOOKINGS, 19 },
    { "Cancel my booking",                           P_USER_CANCEL,       3 },
    { "Online check-in",                             P_USER_CHECKIN,      6 },
    { "Find the cheapest route",                     P_USER_ROUTES,      20 },
    // ----- staff screens -----
    { "Flights (view / manage)",                     P_VIEW_FLIGHTS,  1 },
    { "Book a ticket",                               P_BOOK,          2 },
    { "Cancel a booking",                            P_CANCEL,        3 },
    { "Search (flight / booking / CNIC)",            P_SEARCH,        4 },
    { "Change a passenger's seat",                   P_SEAT_CHANGE,   5 },
    { "Check-in a passenger",                        P_CHECKIN,       6 },
    { "Gate operations (boarding / departure)",      P_BOARD,         7 },
    { "Routes (cheapest route / network links)",    P_ROUTES,        8 },
    { "Reports (manifest / occupancy / revenue)",    P_MANIFEST,      9 },
    { "Undo my last booking",                        P_UNDO,         10 },
    { "Create & manage accounts (staff / passengers)", P_STAFF_ADMIN,  11 },
    { "Audit log",                                   P_AUDIT,        12 },
    { "My account (change password)",                P_NONE,         13 },
    { "Log out (switch user)",                       P_NONE,         14 },
    { "Exit & save",                                 P_NONE,         15 }
};
static const int MAIN_MENU_SIZE = (int)(sizeof(MAIN_MENU) / sizeof(MAIN_MENU[0]));

void AirlineSystem::sessionMenu() {
    while (true) {
        int visible[MAIN_MENU_SIZE];
        int count = 0;
        for (int i = 0; i < MAIN_MENU_SIZE; i++)
            if (can(MAIN_MENU[i].needs)) visible[count++] = i;

        cout << "\n==========================================\n"
             << "      AIRLINE MANAGEMENT SYSTEM\n"
             << "  Signed in: " << current->username << " (" << roleName(current->role) << ")\n"
             << "==========================================\n";
        for (int i = 0; i < count; i++)
            cout << " " << (i + 1) << ". " << MAIN_MENU[visible[i]].label << "\n";
        cout << "------------------------------------------\n";

        int pick = readInt("Enter your choice: ", 1, count);
        int code = MAIN_MENU[visible[pick - 1]].code;
        switch (code) {
            case 1:  flightsMenu();          break;
            case 2:  bookTicketUI();         break;
            case 3:  cancelTicketUI();       break;
            case 4:  searchMenu();           break;
            case 5:  seatChangeUI();         break;
            case 6:  checkInUI();            break;
            case 7:  gateMenu();             break;
            case 8:  routeUI();              break;
            case 9:  reportsMenu();          break;
            case 10: undoUI();               break;
            case 11: staffAdminMenu();       break;
            case 12: auditUI();              break;
            case 13: changeOwnPasswordUI();  break;
            case 16: browseFlightsUI();        break;
            case 17: passengerSearchUI();      break;
            case 18: passengerBookTicketUI();  break;
            case 19: myBookingsUI();           break;
            case 20: cheapestRouteUI();        break;
            case 14:
                logAction("LOGOUT", "signed out");
                undo.clear();                // undo history belongs to the person who made the bookings
                current = nullptr;
                save(false);
                cout << "Signed out.\n";
                return;
            case 15:
                logAction("LOGOUT", "program exit");
                undo.clear();
                current = nullptr;
                exitRequested = true;
                return;
        }
    }
}

void AirlineSystem::run() {
    load();
    try {
        while (!exitRequested) {
            if (!loginScreen()) break;
            sessionMenu();
        }
    } catch (const InputClosed&) {
        cout << "\nInput closed - saving and exiting.\n";
        if (current) logAction("LOGOUT", "input closed");
        current = nullptr;
    }
    save(true);
    cout << "Goodbye!\n";
}

// ---------------------------------------------------------------- shared helpers
Flight* AirlineSystem::askForFlight(const string& prompt) const {
    string id = toUpper(readLine(prompt));
    if (id.empty()) return nullptr;
    Flight* f = flights.search(id);        // AVL TREE search by flight ID: O(log n)
    if (!f) cout << "  Flight '" << id << "' was not found.\n";
    return f;
}

void AirlineSystem::printFlightTable(Flight** arr, int n) {
    if (n == 0) { cout << "  No flights.\n"; return; }
    cout << "  " << left << setw(9) << "ID" << setw(12) << "From" << setw(12) << "To" << setw(7) << "Dep"
         << setw(10) << "Price" << setw(7) << "Seats" << setw(6) << "Free" << "Status\n";
    cout << "  " << string(70, '-') << "\n";
    for (int i = 0; i < n; i++) {
        cout << "  " << left << setw(9) << arr[i]->flightId << setw(12) << arr[i]->origin
             << setw(12) << arr[i]->destination
             << setw(7) << (arr[i]->departure.empty() ? string("--:--") : arr[i]->departure)
             << setw(10) << (long long)arr[i]->price
             << setw(7) << arr[i]->totalSeats << setw(6) << availableSeats(arr[i])
             << statusName(arr[i]->status) << "\n";
    }
}

bool AirlineSystem::bookingSummary(const string& bookingId, string& text) const {
    string flightId;
    if (!index.find(bookingId, flightId)) return false;
    Flight* f = flights.search(flightId);
    if (!f) return false;
    PassengerNode* p = f->passengers->findByBookingId(bookingId);
    if (p) {
        text = p->name + " on " + flightId + " (" + className(p->ticketClass) + ", seat " +
               to_string(p->seatNumber) + ", " + (p->boarded ? "boarded" : p->checkedIn ? "checked in" : "not checked in") + ")";
        return true;
    }
    QueueNode* w = f->waitlist->findByBookingId(bookingId);
    if (w) { text = w->name + " on " + flightId + " (" + className(w->ticketClass) + ", WAITING LIST)"; return true; }
    return false;
}

static bool parsePositive(const string& s, double& out) {
    if (s.empty() || s.length() > 12) return false;
    int dots = 0;
    for (size_t i = 0; i < s.length(); i++) {
        if (s[i] == '.') dots++;
        else if (s[i] < '0' || s[i] > '9') return false;
    }
    if (dots > 1) return false;
    out = atof(s.c_str());
    return out > 0;
}

// ---------------------------------------------------------------- flights
void AirlineSystem::flightsMenu() {
    while (true) {
        int codes[5];
        int n = 0;
        cout << "\n--- Flights ---\n";
        cout << " " << (n + 1) << ". View all flights (sorted)\n";  codes[n++] = 1;
        if (can(P_MANAGE_FLIGHTS)) {
            cout << " " << (n + 1) << ". Add a flight\n";            codes[n++] = 2;
            cout << " " << (n + 1) << ". Edit a flight (price / seats / time)\n"; codes[n++] = 3;
            cout << " " << (n + 1) << ". Remove a flight\n";         codes[n++] = 4;
        }
        cout << " " << (n + 1) << ". Back\n";                        codes[n++] = 5;

        int code = codes[readInt("Choice: ", 1, n) - 1];
        if (code == 1) viewFlightsUI();
        else if (code == 2) addFlightUI();
        else if (code == 3) editFlightUI();
        else if (code == 4) removeFlightUI();
        else return;
    }
}

void AirlineSystem::addFlightUI() {
    if (!can(P_MANAGE_FLIGHTS)) { cout << "You do not have permission to do that.\n"; return; }
    string id;
    while (true) {
        id = toUpper(readLine("Flight ID (e.g. PK-301, empty to cancel): "));
        if (id.empty()) return;
        bool bad = id.length() < 3 || id.length() > 10;
        for (size_t i = 0; i < id.length(); i++) {
            char c = id[i];
            if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-')) bad = true;
        }
        if (bad) { cout << "  ID must be 3-10 characters: letters, digits and '-' only.\n"; continue; }
        if (flights.search(id)) { cout << "  That flight ID already exists.\n"; continue; }
        break;
    }
    string from, to;
    while (true) {
        from = normalizeCity(removeCommas(readNonEmpty("Origin city: ")));
        to = normalizeCity(removeCommas(readNonEmpty("Destination city: ")));
        if (from == to) { cout << "  Origin and destination must be different.\n"; continue; }
        break;
    }
    string dep = readTime("Departure time (HH:MM, 24 hour): ");
    double price = readPositiveDouble("Base ticket price (Rs): ");
    int seats = readInt("Number of seats (1-500): ", 1, 500);

    if (addFlight(id, from, to, price, seats, dep)) {
        cout << "Flight " << id << " added (" << from << " -> " << to << ", departs " << dep << ").\n";
        logAction("FLIGHT_ADD", id + " " + from + "-" + to + " " + dep + " Rs" + to_string((long long)price) +
                                " seats " + to_string(seats));
        commit();
    } else {
        cout << "Could not add flight.\n";
    }
}

void AirlineSystem::editFlightUI() {
    if (!can(P_MANAGE_FLIGHTS)) { cout << "You do not have permission to do that.\n"; return; }
    Flight* f = askForFlight("Flight ID to edit (empty to cancel): ");
    if (!f) return;
    if (f->status != FS_SCHEDULED) { cout << "Only scheduled flights can be edited (this one is " << statusName(f->status) << ").\n"; return; }

    cout << "Press Enter to keep the current value. Price changes apply to NEW bookings only.\n";
    double price = f->price;
    int seats = f->totalSeats;
    string dep = f->departure;

    while (true) {
        string s = readLine("Base price [" + to_string((long long)f->price) + "]: ");
        if (s.empty()) break;
        if (parsePositive(s, price)) break;
        cout << "  Enter a positive number.\n";
    }
    while (true) {
        string s = readLine("Seats [" + to_string(f->totalSeats) + "]: ");
        if (s.empty()) break;
        double v;
        if (parsePositive(s, v) && v >= 1 && v <= 500 && v == (int)v) { seats = (int)v; break; }
        cout << "  Enter a whole number from 1 to 500.\n";
    }
    while (true) {
        string s = readLine("Departure HH:MM [" + (f->departure.empty() ? string("--:--") : f->departure) + "]: ");
        if (s.empty()) break;
        if (isValidTime(s)) { dep = s; break; }
        cout << "  Use 24-hour time as HH:MM.\n";
    }

    string id = f->flightId;
    string before = "Rs" + to_string((long long)f->price) + " seats " + to_string(f->totalSeats) + " dep " + f->departure;
    string err;
    int promoted = 0;
    if (!editFlight(f, price, seats, dep, err, promoted)) { cout << "Not changed: " << err << "\n"; return; }
    cout << "Flight " << id << " updated.\n";
    logAction("FLIGHT_EDIT", id + ": " + before + " -> Rs" + to_string((long long)price) + " seats " +
                             to_string(seats) + " dep " + dep);
    commit();
}

// Builds the list of flights that is shown on screen. The user never has to choose how it is
// sorted: the system picks the most useful order for each audience.
Flight** AirlineSystem::flightListForScreen(bool passengerView, int& n) const {
    int total = flights.size();
    Flight** list = new Flight*[total > 0 ? total : 1];

    // AVL TREE: toArray() is an in-order traversal of the flight catalog (AVL tree), so the
    // flights come out already ordered by flight ID in O(n) - no separate sort needed for that.
    flights.toArray(list, total);

    if (!passengerView) {
        // MERGE SORT (stable): staff see the departure board, ordered by departure time. Because
        // merge sort keeps equal elements in their original order, flights that leave at the same
        // time stay in flight-ID order from the AVL traversal above.
        n = total;
        Sorting::mergeSort(list, n, BY_DEPARTURE);
        return list;
    }

    // Passengers only see flights that are still open for sale.
    n = 0;
    for (int i = 0; i < total; i++)
        if (openForSale(list[i])) list[n++] = list[i];

    // QUICK SORT: passengers compare fares, so the cheapest flights are listed first. Quick sort
    // sorts the pointer array in place and is O(n log n) on average; the order of flights with
    // an identical price does not matter here, so its lack of stability is not a problem.
    Sorting::quickSort(list, n, BY_PRICE);
    return list;
}

void AirlineSystem::viewFlightsUI() {
    if (flights.isEmpty()) { cout << "No flights yet.\n"; return; }
    int n = 0;
    Flight** list = flightListForScreen(false, n);
    cout << "\n";
    printFlightTable(list, n);
    delete[] list;
}

// Passenger view of a flight: the three fares and how many seats are left.
void AirlineSystem::printPassengerFlightTable(Flight** arr, int n) {
    if (n == 0) { cout << "  No flights are available right now.\n"; return; }
    cout << "  " << left << setw(9) << "Flight" << setw(12) << "From" << setw(12) << "To" << setw(8) << "Departs"
         << setw(10) << "Economy" << setw(10) << "Business" << setw(10) << "First" << "Seats left\n";
    cout << "  " << string(80, '-') << "\n";
    for (int i = 0; i < n; i++) {
        Flight* f = arr[i];
        int free = availableSeats(f);
        cout << "  " << left << setw(9) << f->flightId << setw(12) << f->origin << setw(12) << f->destination
             << setw(8) << (f->departure.empty() ? string("--:--") : f->departure)
             << setw(10) << (long long)(f->price * classMultiplier(ECONOMY))
             << setw(10) << (long long)(f->price * classMultiplier(BUSINESS))
             << setw(10) << (long long)(f->price * classMultiplier(FIRST_CLASS));
        if (free > 0) cout << free;
        else          cout << "Full (waiting list)";
        cout << "\n";
    }
    cout << "  (fares in Rs)\n";
}

void AirlineSystem::browseFlightsUI() {
    int n = 0;
    Flight** list = flightListForScreen(true, n);
    cout << "\nAvailable flights (cheapest first):\n";
    printPassengerFlightTable(list, n);
    delete[] list;
}

void AirlineSystem::passengerSearchUI() {
    string from = normalizeCity(readNonEmpty("From: "));
    string to = normalizeCity(readNonEmpty("To: "));
    int n = 0;
    Flight** list = flightListForScreen(true, n);
    Flight** hit = new Flight*[n > 0 ? n : 1];
    int h = 0;
    for (int i = 0; i < n; i++)
        if (list[i]->origin == from && list[i]->destination == to) hit[h++] = list[i];
    if (h == 0) {
        cout << "No direct flights from " << from << " to " << to << ".\n"
             << "Try 'Find the cheapest route' to look for a connection.\n";
    } else {
        cout << "\nFlights from " << from << " to " << to << " (cheapest first):\n";
        printPassengerFlightTable(hit, h);
    }
    delete[] list;
    delete[] hit;
}

void AirlineSystem::removeFlightUI() {
    if (!can(P_MANAGE_FLIGHTS)) { cout << "You do not have permission to do that.\n"; return; }
    Flight* f = askForFlight("Flight ID to remove (empty to cancel): ");
    if (!f) return;
    int booked = f->passengers->size() + f->waitlist->size();
    string id = f->flightId;      // copy: f must not be used after removal
    if (booked > 0) {
        cout << "This flight (" << statusName(f->status) << ") has " << booked
             << " booking record(s) which will be PERMANENTLY deleted.\n";
        string typed = toUpper(readLine("Type the flight ID again to confirm: "));
        if (typed != id) { cout << "Cancelled.\n"; return; }
    } else if (!readYesNo("Remove flight " + id + "?")) { cout << "Cancelled.\n"; return; }
    int dropped = removeFlight(id);
    cout << "Flight " << id << " removed (" << dropped << " booking(s) deleted).\n";
    logAction("FLIGHT_REMOVE", id + ", " + to_string(dropped) + " booking(s) deleted");
    commit();
}

// ---------------------------------------------------------------- booking
void AirlineSystem::bookTicketUI() {
    if (flights.isEmpty()) { cout << "No flights available. Ask an administrator to add one.\n"; return; }

    cout << "\nFlights:\n";
    int n = 0;
    Flight** list = flightListForScreen(false, n);
    printFlightTable(list, n);
    delete[] list;

    Flight* f = askForFlight("\nFlight ID to book (Enter to go back): ");
    if (!f) return;
    if (!openForSale(f)) {
        cout << "Sales are closed: flight " << f->flightId << " is " << statusName(f->status) << ".\n";
        return;
    }

    int free = availableSeats(f);
    cout << f->flightId << ": " << f->origin << " -> " << f->destination << ", departs "
         << (f->departure.empty() ? string("--:--") : f->departure) << ", base fare Rs "
         << (long long)f->price << ", free seats: " << free << "\n";

    string name = removeCommas(readName("Passenger name: "));
    string cnic = readCnic("CNIC (13 digits): ");
    if (hasCnicOnFlight(f, cnic)) {
        cout << "This CNIC already has a booking (or is waiting) on " << f->flightId << ".\n";
        return;
    }
    cout << "Class: 1) Economy  2) Business (x1.5)  3) First Class (x2)\n";
    int cls = readInt("Choice: ", 1, 3);
    long long fare = (long long)(f->price * classMultiplier(cls));

    if (free > 0) {
        int seat = 0;
        string id = bookConfirmed(f, name, cnic, cls, seat);
        cout << "\n*** BOOKING CONFIRMED ***\n"
             << "  Booking ID : " << id << "\n  Passenger  : " << name << "\n  Flight     : "
             << f->flightId << " (" << f->origin << " -> " << f->destination << ")\n"
             << "  Class      : " << className(cls) << "\n  Seat       : " << seat
             << "\n  Fare       : Rs " << fare << "\n";
        logAction("BOOK", id + " " + name + " on " + f->flightId + " seat " + to_string(seat) + " " +
                          className(cls) + " Rs" + to_string(fare) + " CNIC " + maskCnic(cnic));
        commit();
    } else {
        cout << "This flight is FULL.\n";
        if (!readYesNo("Join the waiting list?")) { cout << "Not booked.\n"; return; }
        string id = bookWaitlisted(f, name, cnic, cls);
        cout << "\n*** ADDED TO WAITING LIST ***\n  Booking ID: " << id << "\n  Position  : #"
             << f->waitlist->size() << "\n  The passenger is confirmed automatically if a seat frees up.\n";
        logAction("WAITLIST", id + " " + name + " on " + f->flightId + " position " +
                              to_string(f->waitlist->size()) + " CNIC " + maskCnic(cnic));
        commit();
    }
}

// Passenger self-service booking: same rules as the staff screen, but the booking is stored
// on the passenger's own account so that only they can see, cancel or check in it later.
void AirlineSystem::passengerBookTicketUI() {
    int n = 0;
    Flight** list = flightListForScreen(true, n);
    if (n == 0) { delete[] list; cout << "No flights are available for booking right now.\n"; return; }
    cout << "\nAvailable flights (cheapest first):\n";
    printPassengerFlightTable(list, n);
    delete[] list;

    Flight* f = askForFlight("\nFlight ID to book (Enter to go back): ");
    if (!f) return;
    if (!openForSale(f)) {
        cout << "Sorry, bookings for flight " << f->flightId << " are closed.\n";
        return;
    }

    int free = availableSeats(f);
    cout << f->flightId << ": " << f->origin << " -> " << f->destination << ", departs "
         << (f->departure.empty() ? string("--:--") : f->departure) << ", seats left: " << free << "\n";

    string name = removeCommas(readName("Passenger name: "));
    string cnic = readCnic("CNIC (13 digits): ");
    if (hasCnicOnFlight(f, cnic)) {
        cout << "This CNIC already has a booking (or is waiting) on " << f->flightId << ".\n";
        return;
    }
    cout << "Class: 1) Economy Rs " << (long long)(f->price * classMultiplier(ECONOMY))
         << "  2) Business Rs " << (long long)(f->price * classMultiplier(BUSINESS))
         << "  3) First Class Rs " << (long long)(f->price * classMultiplier(FIRST_CLASS)) << "\n";
    int cls = readInt("Choice: ", 1, 3);
    long long fare = (long long)(f->price * classMultiplier(cls));

    if (free > 0) {
        if (!readYesNo("Confirm booking for " + name + " (" + className(cls) + ", Rs " + to_string(fare) + ")?")) {
            cout << "Booking cancelled.\n";
            return;
        }
        int seat = 0;
        string id = bookConfirmed(f, name, cnic, cls, seat, current->username);
        cout << "\n*** BOOKING CONFIRMED ***\n"
             << "  Booking ID : " << id << "   (keep this to cancel or check in)\n"
             << "  Passenger  : " << name << "\n  Flight     : " << f->flightId << " ("
             << f->origin << " -> " << f->destination << ")\n"
             << "  Departs    : " << (f->departure.empty() ? string("--:--") : f->departure) << "\n"
             << "  Class      : " << className(cls) << "\n  Seat       : " << seat
             << "\n  Fare       : Rs " << fare << "\n";
        logAction("BOOK", id + " " + name + " on " + f->flightId + " seat " + to_string(seat) + " " +
                          className(cls) + " Rs" + to_string(fare) + " CNIC " + maskCnic(cnic) + " (self-service)");
        commit();
    } else {
        cout << "This flight is FULL.\n";
        if (!readYesNo("Join the waiting list?")) { cout << "Not booked.\n"; return; }
        string id = bookWaitlisted(f, name, cnic, cls, current->username);
        cout << "\n*** ADDED TO WAITING LIST ***\n  Booking ID: " << id << "\n  Position  : #"
             << f->waitlist->size() << "\n  You are confirmed automatically if a seat frees up.\n";
        logAction("WAITLIST", id + " " + name + " on " + f->flightId + " position " +
                              to_string(f->waitlist->size()) + " CNIC " + maskCnic(cnic) + " (self-service)");
        commit();
    }
}

// Lists the bookings that belong to the signed-in passenger account.
void AirlineSystem::myBookingsUI() {
    int n = flights.size();
    Flight** list = new Flight*[n > 0 ? n : 1];
    flights.toArray(list, n);                        // AVL in-order traversal
    int found = 0;
    for (int i = 0; i < n; i++) {
        Flight* f = list[i];
        for (PassengerNode* p = f->passengers->getHead(); p; p = p->next) {
            if (p->owner != current->username) continue;
            if (found == 0) cout << "\n  " << left << setw(9) << "Booking" << setw(9) << "Flight" << setw(24) << "Route"
                                 << setw(8) << "Departs" << setw(13) << "Class" << setw(6) << "Seat"
                                 << "Status\n  " << string(86, '-') << "\n";
            found++;
            string status = f->status == FS_DEPARTED ? (p->boarded ? "Flew" : "Missed flight")
                          : p->boarded ? "Boarded" : p->checkedIn ? "Checked in" : "Confirmed";
            cout << "  " << left << setw(9) << p->bookingId << setw(9) << f->flightId
                 << setw(24) << (f->origin + " -> " + f->destination)
                 << setw(8) << (f->departure.empty() ? string("--:--") : f->departure)
                 << setw(13) << className(p->ticketClass) << setw(6) << p->seatNumber << status
                 << "  (Rs " << p->fare << ")\n";
        }
        for (QueueNode* w = f->waitlist->getFront(); w; w = w->next) {
            if (w->owner != current->username) continue;
            if (found == 0) cout << "\n  " << left << setw(9) << "Booking" << setw(9) << "Flight" << setw(24) << "Route"
                                 << setw(8) << "Departs" << setw(13) << "Class" << setw(6) << "Seat"
                                 << "Status\n  " << string(86, '-') << "\n";
            found++;
            cout << "  " << left << setw(9) << w->bookingId << setw(9) << f->flightId
                 << setw(24) << (f->origin + " -> " + f->destination)
                 << setw(8) << (f->departure.empty() ? string("--:--") : f->departure)
                 << setw(13) << className(w->ticketClass) << setw(6) << "-" << "Waiting list\n";
        }
    }
    delete[] list;
    if (found == 0) cout << "You have no bookings yet. Use 'Book a ticket' to make one.\n";
}

void AirlineSystem::cancelTicketUI() {
    string id = toUpper(readLine("Booking ID to cancel (e.g. B001, empty to go back): "));
    if (id.empty()) return;
    if (current->role == ROLE_USER && !ownedByCurrentUser(id)) {     // passengers: own bookings only
        cout << "No booking with ID '" << id << "' was found on your account.\n";
        return;
    }
    string summary;
    if (!bookingSummary(id, summary)) { cout << "No active booking with ID '" << id << "'.\n"; return; }
    if (!readYesNo("Cancel " + id + " - " + summary + "?")) { cout << "Not cancelled.\n"; return; }

    string promoted;
    int r = cancelBooking(id, promoted);
    if (r == 0) cout << "No active booking with ID '" << id << "'.\n";
    else if (r == 2) cout << "This passenger has already boarded and cannot cancel.\n";
    else if (r == 3) cout << "That flight has already departed; its bookings can no longer be changed.\n";
    else {
        logAction("CANCEL", id + " " + summary);
        if (!promoted.empty()) logAction("PROMOTE", promoted + " promoted from the waiting list after " + id + " cancelled");
        commit();
    }
}

void AirlineSystem::undoUI() {
    string bid, fid;
    while (undo.pop(bid, fid)) {
        string dummy;
        if (!index.find(bid, dummy)) continue;      // booking was already cancelled by hand
        cout << "Undoing booking " << bid << " on " << fid << "...\n";
        string promoted;
        int r = cancelBooking(bid, promoted);
        if (r == 2) cout << "Cannot undo: passenger already boarded.\n";
        else if (r == 3) cout << "Cannot undo: the flight has departed.\n";
        else if (r == 1) {
            logAction("UNDO", bid + " on " + fid + " reversed");
            if (!promoted.empty()) logAction("PROMOTE", promoted + " promoted from the waiting list after undo of " + bid);
            commit();
        }
        return;
    }
    cout << "Nothing to undo.\n";
}

void AirlineSystem::seatChangeUI() {
    string id = toUpper(readLine("Booking ID (empty to go back): "));
    if (id.empty()) return;
    string summary;
    if (!bookingSummary(id, summary)) { cout << "No active booking with ID '" << id << "'.\n"; return; }
    cout << id << ": " << summary << "\n";
    string flightId;
    index.find(id, flightId);
    Flight* f = flights.search(flightId);
    if (!f) return;
    int seat = readInt("New seat number (1-" + to_string(f->totalSeats) + "): ", 1, f->totalSeats);
    string msg;
    if (changeSeat(id, seat, msg)) {
        cout << msg << "\n";
        logAction("SEAT_CHANGE", id + ": " + msg);
        commit();
    } else {
        cout << "Not changed: " << msg << "\n";
    }
}

// ---------------------------------------------------------------- search
void AirlineSystem::showFlightPassengers(Flight* f) const {
    cout << "\nFlight " << f->flightId << ": " << f->origin << " -> " << f->destination
         << "  | " << statusName(f->status) << ", departs "
         << (f->departure.empty() ? string("--:--") : f->departure)
         << " | seats " << f->totalSeats << ", free " << availableSeats(f) << "\n";
    cout << "Confirmed passengers (" << f->passengers->size() << "):\n";
    f->passengers->display();
    cout << "Waiting list (" << f->waitlist->size() << "):\n";
    f->waitlist->display();
}

void AirlineSystem::searchMenu() {
    cout << "\n--- Search ---\n"
         << " 1. Flight by ID\n"
         << " 2. Booking by ID\n"
         << " 3. Passenger by CNIC (all flights)\n"
         << " 4. Flights between two cities\n"
         << " 5. Back\n";
    int c = readInt("Choice: ", 1, 5);

    if (c == 1) {
        Flight* f = askForFlight("Flight ID: ");
        if (f) showFlightPassengers(f);
    }
    else if (c == 2) {
        string id = toUpper(readLine("Booking ID: "));
        string flightId;
        if (!index.find(id, flightId)) { cout << "No booking with ID '" << id << "'.\n"; return; }
        Flight* f = flights.search(flightId);
        PassengerNode* p = f ? f->passengers->findByBookingId(id) : nullptr;
        QueueNode* w = (f && !p) ? f->waitlist->findByBookingId(id) : nullptr;
        if (p) {
            cout << "Booking " << id << ": " << p->name << ", CNIC " << maskCnic(p->cnic) << "\n  Flight "
                 << flightId << " (" << statusName(f->status) << "), " << className(p->ticketClass) << ", seat " << p->seatNumber
                 << ", fare Rs " << p->fare << ", "
                 << (p->boarded ? "boarded" : p->checkedIn ? "checked in" : "not checked in") << "\n";
        } else if (w) {
            cout << "Booking " << id << ": " << w->name << ", CNIC " << maskCnic(w->cnic) << "\n  WAITING LIST for "
                 << flightId << ", " << className(w->ticketClass) << "\n";
        }
    }
    else if (c == 3) {
        string cnic = readCnic("CNIC: ");
        int n = flights.size();
        if (n == 0) { cout << "No flights.\n"; return; }
        if (cnicIndex.countOf(cnic) == 0) {                 // O(1) hash lookup, no scan needed
            cout << "No bookings found for that CNIC.\n";
            logAction("SEARCH_CNIC", "CNIC " + maskCnic(cnic) + ": none");
            return;
        }
        Flight** list = new Flight*[n];
        flights.toArray(list, n);
        bool found = false;
        for (int i = 0; i < n; i++) {
            PassengerNode* p = list[i]->passengers->findByCnic(cnic);
            QueueNode* w = list[i]->waitlist->findByCnic(cnic);
            if (p) { found = true; cout << "  " << p->bookingId << "  " << p->name << "  on " << list[i]->flightId
                                         << "  seat " << p->seatNumber << " (" << className(p->ticketClass) << ", "
                                         << statusName(list[i]->status) << ")\n"; }
            if (w) { found = true; cout << "  " << w->bookingId << "  " << w->name << "  WAITING on "
                                         << list[i]->flightId << "\n"; }
        }
        if (!found) cout << "No bookings found for that CNIC.\n";
        logAction("SEARCH_CNIC", "CNIC " + maskCnic(cnic) + (found ? ": found" : ": none"));
        delete[] list;
    }
    else if (c == 4) {
        string from = normalizeCity(readNonEmpty("From: "));
        string to = normalizeCity(readNonEmpty("To: "));
        int n = flights.size();
        Flight** list = new Flight*[n > 0 ? n : 1];
        flights.toArray(list, n);
        Flight** hit = new Flight*[n > 0 ? n : 1];
        int h = 0;
        for (int i = 0; i < n; i++)
            if (list[i]->origin == from && list[i]->destination == to) hit[h++] = list[i];
        if (h == 0) cout << "No direct flights from " << from << " to " << to << ".\n";
        else printFlightTable(hit, h);
        delete[] list;
        delete[] hit;
    }
}

// ---------------------------------------------------------------- check-in & gate
void AirlineSystem::checkInUI() {
    string id = toUpper(readLine("Booking ID to check in (empty to go back): "));
    if (id.empty()) return;
    if (current->role == ROLE_USER && !ownedByCurrentUser(id)) {     // passengers: own bookings only
        cout << "No booking with ID '" << id << "' was found on your account.\n";
        return;
    }
    string msg;
    bool ok = checkInPassenger(id, msg);
    cout << msg << "\n";
    if (ok) { logAction("CHECKIN", id + " " + msg); commit(); }
}

void AirlineSystem::gateMenu() {
    while (true) {
        cout << "\n--- Gate Operations ---\n"
             << " 1. Board checked-in passengers (priority order)\n"
             << " 2. Close the flight and mark it departed\n"
             << " 3. Back\n";
        int c = readInt("Choice: ", 1, 3);
        if (c == 1) boardingUI();
        else if (c == 2) departUI();
        else return;
    }
}

void AirlineSystem::boardingUI() {
    Flight* f = askForFlight("Flight ID to board (empty to go back): ");
    if (!f) return;
    if (f->status == FS_DEPARTED) { cout << "Flight " << f->flightId << " has already departed.\n"; return; }

    int ready = 0, notReady = 0;
    for (PassengerNode* p = f->passengers->getHead(); p; p = p->next) {
        if (p->boarded) continue;
        if (p->checkedIn) ready++; else notReady++;
    }
    if (ready == 0) {
        cout << "No checked-in passengers are waiting to board " << f->flightId << ".\n";
        if (notReady > 0) cout << "(" << notReady << " booked passenger(s) have not checked in yet.)\n";
        return;
    }
    if (f->status == FS_SCHEDULED) {
        cout << "Boarding closes ticket sales for " << f->flightId << " (no more bookings or waiting-list entries).\n";
        if (!readYesNo("Start boarding?")) { cout << "Cancelled.\n"; return; }
        f->status = FS_BOARDING;
        logAction("BOARDING_OPEN", f->flightId + " sales closed");
    }

    // build the max-heap from POINTERS to this flight's checked-in passengers
    BoardingHeap heap(ready);
    for (PassengerNode* p = f->passengers->getHead(); p; p = p->next)
        if (p->checkedIn && !p->boarded) heap.insert(p);

    cout << "\n========== BOARDING ORDER: " << f->flightId << " ==========\n";
    int pos = 1;
    while (!heap.isEmpty()) {
        PassengerNode* p = heap.extractMax();
        p->boarded = true;
        cout << " " << pos++ << ". " << left << setw(20) << p->name << setw(13) << className(p->ticketClass)
             << "seat " << p->seatNumber << "  (" << p->bookingId << ")\n";
    }
    cout << "Boarding completed!\n";
    if (notReady > 0) cout << notReady << " passenger(s) had not checked in and were not boarded.\n";
    logAction("BOARD", f->flightId + ": " + to_string(ready) + " passenger(s) boarded, " + to_string(notReady) + " not checked in");
    commit();
}

void AirlineSystem::departUI() {
    Flight* f = askForFlight("Flight ID to close (empty to go back): ");
    if (!f) return;
    if (f->status == FS_DEPARTED) { cout << "Flight " << f->flightId << " has already departed.\n"; return; }
    if (f->status == FS_SCHEDULED) {
        cout << "Boarding has not started. Board the checked-in passengers first.\n";
        return;
    }
    int boarded = 0, noShows = 0;
    for (PassengerNode* p = f->passengers->getHead(); p; p = p->next) {
        if (p->boarded) boarded++; else noShows++;
    }
    cout << f->flightId << ": " << boarded << " boarded, " << noShows << " not boarded (no-show), "
         << f->waitlist->size() << " on the waiting list (will be released).\n";
    if (!readYesNo("Mark " + f->flightId + " as DEPARTED? This cannot be undone")) { cout << "Cancelled.\n"; return; }

    int cleared = 0;
    string id = f->flightId;
    departFlight(f, boarded, noShows, cleared);
    cout << "Flight " << id << " departed with " << boarded << " passenger(s).\n";
    logAction("DEPART", id + ": boarded " + to_string(boarded) + ", no-shows " + to_string(noShows) +
                        ", waiting list released " + to_string(cleared));
    commit();
}

// ---------------------------------------------------------------- routes
void AirlineSystem::routeUI() {
    if (graph.getCityCount() == 0) { cout << "No flights are open for sale, so there are no routes.\n"; return; }
    cout << "\n--- Routes (flights open for sale only) ---\n"
         << " 1. Find cheapest route between two cities\n"
         << " 2. Cheapest set of links connecting all cities\n"
         << " 3. Back\n";
    int c = readInt("Choice: ", 1, 3);
    if (c == 1) cheapestRouteUI();
    else if (c == 2) networkMstUI();
}

void AirlineSystem::cheapestRouteUI() {
    if (graph.getCityCount() == 0) { cout << "No flights are open for sale, so there are no routes.\n"; return; }
    cout << "\nFlight network (city -> city [price, flight]):\n";
    graph.printNetwork();

    string from = normalizeCity(readNonEmpty("\nFrom city: "));
    string to = normalizeCity(readNonEmpty("To city: "));
    if (!graph.hasCity(from)) { cout << "'" << from << "' has no flights open for sale.\n"; return; }
    if (!graph.hasCity(to))   { cout << "'" << to << "' has no flights open for sale.\n"; return; }
    if (from == to)           { cout << "Origin and destination are the same.\n"; return; }

    if (!graph.isReachable(from, to)) {
        cout << "No route exists from " << from << " to " << to << " (flights are one-way; full or closed flights are not used).\n";
        return;
    }
    string path[MAX_CITIES + 1], ids[MAX_CITIES + 1];
    int hops = 0;
    long long total = 0;
    if (!graph.cheapestRoute(from, to, path, ids, hops, total)) {
        cout << "No route found.\n";
        return;
    }
    cout << "\nCheapest route (" << (hops == 1 ? "direct" : to_string(hops - 1) + " connection(s)") << "):\n  ";
    for (int i = 0; i <= hops; i++) {
        cout << path[i];
        if (i < hops) cout << " --[" << ids[i] << "]--> ";
    }
    cout << "\nTotal cost (Economy): Rs " << total << "\n";
}

void AirlineSystem::networkMstUI() {
    string start = normalizeCity(readNonEmpty("Start city: "));
    if (!graph.hasCity(start)) { cout << "'" << start << "' has no flights open for sale.\n"; return; }

    string a[MAX_CITIES], b[MAX_CITIES], ids[MAX_CITIES];
    long long cost[MAX_CITIES];
    int edges = 0, reached = 0;
    long long total = 0;
    if (!graph.minimumSpanningTree(start, a, b, cost, ids, edges, total, reached)) {
        cout << "Could not build the spanning tree.\n";
        return;
    }
    cout << "\nCheapest links that connect the network (flight direction ignored):\n";
    for (int i = 0; i < edges; i++)
        cout << "  " << left << setw(12) << a[i] << "- " << setw(12) << b[i]
             << "Rs " << setw(8) << cost[i] << "(" << ids[i] << ")\n";
    cout << "Total cost of these links: Rs " << total << "\n";
    if (reached < graph.getCityCount())
        cout << "Note: only " << reached << " of " << graph.getCityCount()
             << " cities are connected to " << start << ".\n";
}
