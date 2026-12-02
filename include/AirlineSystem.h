#pragma once
#include <string>
#include <iosfwd>
#include "FlightTree.h"
#include "Graph.h"
#include "PassengerHash.h"
#include "UndoStack.h"
#include "Staff.h"
#include "AuditLog.h"
using namespace std;

// The staff-facing application. Staff sign in with a personal account; what they can see and do
// depends on their role (see Staff.h). Every important action is written to the audit log and the
// data files are saved after each change, not only when the program exits.
class AirlineSystem {
    friend struct WebApi;      // the web server (server/web_server.cpp) reuses the private operations
private:
    FlightTree flights;      // AVL tree   : flight catalog
    Graph graph;             // graph      : network of flights that are open for sale (rebuilt)
    PassengerHash index;     // hash table (chaining)        : booking ID -> flight ID
    CnicIndex cnicIndex;     // hash table (open addressing) : CNIC -> number of bookings
    UndoStack undo;          // stack      : bookings made by the signed-in staff member
    StaffRegistry staff;     // hash table (chaining)        : staff accounts
    AuditLog audit;          // append-only history of who did what

    string dataDir;
    StaffAccount* current;   // signed-in staff member, nullptr at the login screen
    bool firstRun;           // no staff file existed: a default administrator was created
    int nextBookingNum;
    int nextCheckInOrder;
    int graphWarned;


    // ---------- paths ----------
    string flightsFile() const;
    string passengersFile() const;
    string metaFile() const;
    string staffFile() const;

    // ---------- core operations (AirlineSystem.cpp) ----------
    static int availableSeats(const Flight* f);
    static bool openForSale(const Flight* f);          // scheduled and at least the flight exists
    void attachContainers();                 // give every flight a PassengerList + Waitlist
    void freeContainers(Flight* f);
    void freeAllContainers();
    void rebuildGraph();
    void rebuildCnicIndex();                 // after loading the passenger file
    string newBookingId();
    bool can(Permission p) const;
    void logAction(const string& action, const string& detail);
    void commit();                           // rebuild derived data + save quietly after a change

    bool addFlight(const string& id, const string& from, const string& to, double price,
                   int seats, const string& departure);
    int removeFlight(const string& id);                 // returns bookings dropped, -1 if not found
    bool editFlight(Flight* f, double price, int seats, const string& departure,
                    string& error, int& promoted);
    // 'owner' is the passenger account that makes the booking ("" when staff book for a customer).
    string bookConfirmed(Flight* f, const string& name, const string& cnic, int cls, int& seat,
                         const string& owner = "");
    string bookWaitlisted(Flight* f, const string& name, const string& cnic, int cls,
                          const string& owner = "");
    bool ownedByCurrentUser(const string& bookingId) const;   // passenger accounts may only touch their own bookings
    int promoteWaitlist(Flight* f, string& promotedIds);  // fills free seats from the queue
    int cancelBooking(const string& bookingId, string& promotedIds);
                                             // 0 not found, 1 cancelled, 2 already boarded, 3 flight departed
    bool checkInPassenger(const string& bookingId, string& message);
    bool changeSeat(const string& bookingId, int newSeat, string& message);
    bool departFlight(Flight* f, int& boarded, int& noShows, int& waitlistCleared);
    bool hasCnicOnFlight(Flight* f, const string& cnic) const;

    bool load();
    bool save(bool verbose);

    // ---------- sign-in and accounts (StaffMenu.cpp) ----------
    bool firstTimeSetup();                   // first start: create the administrator account
    bool signInUI();                         // true = signed in
    bool loginScreen();                      // false = the user chose to quit the program
    bool registerPassengerUI();              // creates a passenger account and signs it in
    bool forcePasswordChange();              // required when mustChange is set
    void changeOwnPasswordUI();
    void staffAdminMenu();
    void listStaffUI();
    void addStaffUI();
    void resetPasswordUI();
    void unlockStaffUI();
    void toggleActiveUI();
    void changeRoleUI();
    void auditUI();
    StaffAccount* askForStaff(const string& prompt);

    // ---------- menus (Menu.cpp) ----------
    void sessionMenu();                      // main menu loop; returns on log out / exit
    bool exitRequested;
    void flightsMenu();
    void addFlightUI();
    void editFlightUI();
    void viewFlightsUI();
    void browseFlightsUI();                  // passenger: available flights
    // The flight list shown on screen. Staff: every flight by departure time. Passenger: only
    // flights that are open for sale, cheapest first. Caller must delete[] the returned array.
    Flight** flightListForScreen(bool passengerView, int& n) const;
    static void printPassengerFlightTable(Flight** arr, int n);
    void passengerSearchUI();                // flights between two cities
    void myBookingsUI();
    void removeFlightUI();
    void bookTicketUI();                     // staff: books for a customer
    void passengerBookTicketUI();            // passenger: books for themselves
    void cancelTicketUI();
    void seatChangeUI();
    void searchMenu();
    void showFlightPassengers(Flight* f) const;
    void checkInUI();
    void gateMenu();
    void boardingUI();
    void departUI();
    void routeUI();                          // routes menu
    void cheapestRouteUI();                  // Dijkstra
    void networkMstUI();                     // Prim's MST
    void undoUI();
    bool bookingSummary(const string& bookingId, string& text) const;   // one-line description
    Flight* askForFlight(const string& prompt) const;
    static void printFlightTable(Flight** arr, int n);

    // ---------- reports (Reports.cpp) ----------
    void reportsMenu();
    void manifestUI();
    void writeManifest(ostream& out, Flight* f) const;
    void writeOccupancy(ostream& out) const;
    void writeRevenue(ostream& out) const;

public:
    explicit AirlineSystem(const string& dataFolder = "data");
    ~AirlineSystem();
    AirlineSystem(const AirlineSystem&) = delete;
    AirlineSystem& operator=(const AirlineSystem&) = delete;

    void run();
};
