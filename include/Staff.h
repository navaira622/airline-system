#pragma once
#include <string>
using namespace std;

// ---------------------------------------------------------------------------
// Staff accounts and permissions.
//
//   Reservation Agent : sells and changes tickets (book, cancel, seat change, undo, routes)
//   Gate Agent        : airport side (check-in, boarding, departure, manifests)
//   Administrator     : everything, plus flights, staff accounts, revenue, audit log
//   Passenger (user)  : customer self-service: browse available flights, book, view / cancel /
//                       check in their OWN bookings, find the cheapest route. Passengers create
//                       their own account on the sign-in screen (type REGISTER).
//
// Accounts (staff and passengers) live in a hash table with separate chaining (Week 14), keyed by user name.
// ---------------------------------------------------------------------------
enum Role { ROLE_AGENT = 1, ROLE_GATE = 2, ROLE_ADMIN = 3, ROLE_USER = 4 };

enum Permission {
    P_NONE = 0,            // every signed-in user
    P_VIEW_FLIGHTS, P_MANAGE_FLIGHTS,
    P_BOOK, P_CANCEL, P_SEARCH, P_SEAT_CHANGE, P_UNDO,
    P_CHECKIN, P_BOARD,
    P_ROUTES,
    P_MANIFEST,            // flight manifest + occupancy
    P_REVENUE,             // money figures
    P_STAFF_ADMIN, P_AUDIT,

    // Passenger-only permissions. Staff never get these: staff have their own screens.
    P_USER_BROWSE,         // available flights + search by route
    P_USER_BOOK,           // book a ticket for themselves
    P_USER_MY_BOOKINGS,    // list own bookings
    P_USER_CANCEL,         // cancel own booking
    P_USER_CHECKIN,        // online check-in for own booking
    P_USER_ROUTES          // cheapest route finder
};

string roleName(int role);
bool roleCan(int role, Permission p);

struct StaffAccount {
    string username;           // lower case, 3-20 chars of a-z 0-9 _
    int role;
    string salt;               // random text mixed into the password before hashing
    unsigned long long hash;   // salted, iterated hash. The password itself is never stored.
    int failedAttempts;        // consecutive wrong passwords
    long long lockedUntil;     // epoch seconds; 0 = not locked
    bool active;               // false = disabled by an administrator
    bool mustChange;           // true = must choose a new password at the next sign-in
    StaffAccount* next;        // chain inside the hash table

    StaffAccount()
        : role(ROLE_AGENT), hash(0), failedAttempts(0), lockedUntil(0),
          active(true), mustChange(false), next(nullptr) {}
};

enum AuthResult { AUTH_OK, AUTH_BAD_LOGIN, AUTH_LOCKED, AUTH_JUST_LOCKED, AUTH_DISABLED };

class StaffRegistry {
public:
    static const int MAX_FAILED = 3;          // wrong passwords before the account locks
    static const int LOCK_SECONDS = 300;      // 5 minutes

private:
    static const int TABLE_SIZE = 53;         // prime
    StaffAccount* table[TABLE_SIZE];
    int count;

    static int hashKey(const string& key);

public:
    StaffRegistry();
    ~StaffRegistry();
    StaffRegistry(const StaffRegistry&) = delete;
    StaffRegistry& operator=(const StaffRegistry&) = delete;

    // Educational salted + iterated 64-bit FNV-1a. Good enough to show the idea in a course
    // project; a production system would use bcrypt / scrypt / Argon2 from a vetted library.
    static unsigned long long hashPassword(const string& salt, const string& password);
    static string makeSalt();

    bool add(const string& username, int role, const string& password, bool mustChange);
    StaffAccount* find(const string& username) const;      // case-insensitive
    bool setPassword(StaffAccount* a, const string& password, bool mustChange);
    bool passwordMatches(const StaffAccount* a, const string& password) const;
    void unlock(StaffAccount* a);

    // Checks the password and applies the lockout rules. 'now' is passed in so tests can
    // move the clock. On AUTH_OK, 'out' points at the account.
    AuthResult authenticate(const string& username, const string& password, long long now,
                            StaffAccount*& out, int& minutesLeft);

    int activeAdmins() const;
    int size() const;
    int toArray(StaffAccount** arr, int maxSize) const;    // sorted by user name
    void clear();

    // data/staff.txt : username,role,salt,hash,failed,lockedUntil,active,mustChange
    int load(const string& filename, int& skipped);        // -1 if the file cannot be opened
    bool save(const string& filename) const;
};
