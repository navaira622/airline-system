#include "Staff.h"
#include "Utils.h"
#include <fstream>
#include <cstdlib>
#include <ctime>
using namespace std;

// ---------------------------------------------------------------- roles
string roleName(int role) {
    if (role == ROLE_ADMIN) return "Administrator";
    if (role == ROLE_GATE)  return "Gate Agent";
    if (role == ROLE_USER)  return "Passenger";
    return "Reservation Agent";
}

bool roleCan(int role, Permission p) {
    if (p == P_NONE) return true;
    if (p >= P_USER_BROWSE) return role == ROLE_USER;      // passenger-only screens
    if (role == ROLE_ADMIN) return true;
    if (role == ROLE_AGENT) {
        switch (p) {
            case P_VIEW_FLIGHTS: case P_BOOK: case P_CANCEL: case P_SEARCH:
            case P_SEAT_CHANGE: case P_UNDO: case P_ROUTES: case P_MANIFEST: return true;
            default: return false;
        }
    }
    if (role == ROLE_GATE) {
        switch (p) {
            case P_VIEW_FLIGHTS: case P_SEARCH: case P_CHECKIN: case P_BOARD:
            case P_MANIFEST: return true;
            default: return false;
        }
    }
    return false;       // passengers (ROLE_USER) only get the P_USER_* permissions handled above
}

// ---------------------------------------------------------------- hashing
unsigned long long StaffRegistry::hashPassword(const string& salt, const string& password) {
    const unsigned long long FNV_OFFSET = 1469598103934665603ULL;
    const unsigned long long FNV_PRIME = 1099511628211ULL;
    string material = salt + ":" + password;
    unsigned long long h = FNV_OFFSET;
    for (int round = 0; round < 20000; round++) {        // slows down guessing
        for (size_t i = 0; i < material.length(); i++) {
            h ^= (unsigned char)material[i];
            h *= FNV_PRIME;
        }
        for (int b = 0; b < 8; b++) {                    // feed the previous result back in
            h ^= (h >> (b * 8)) & 0xFF;
            h *= FNV_PRIME;
        }
    }
    return h;
}

string StaffRegistry::makeSalt() {
    static unsigned long long counter = 0;
    unsigned long long x = (unsigned long long)time(nullptr) * 6364136223846793005ULL
                         + (unsigned long long)clock() * 1442695040888963407ULL
                         + (++counter) * 2862933555777941757ULL + 88172645463325252ULL;
    string s;
    const char* hex = "0123456789abcdef";
    for (int i = 0; i < 16; i++) {                       // xorshift64
        x ^= x << 13; x ^= x >> 7; x ^= x << 17;
        s += hex[x & 0xF];
    }
    return s;
}

// ---------------------------------------------------------------- table
int StaffRegistry::hashKey(const string& key) {
    unsigned long h = 5381;
    for (size_t i = 0; i < key.length(); i++) h = h * 33 + (unsigned char)key[i];
    return (int)(h % TABLE_SIZE);
}

StaffRegistry::StaffRegistry() : count(0) {
    for (int i = 0; i < TABLE_SIZE; i++) table[i] = nullptr;
}

StaffRegistry::~StaffRegistry() { clear(); }

void StaffRegistry::clear() {
    for (int i = 0; i < TABLE_SIZE; i++) {
        StaffAccount* cur = table[i];
        while (cur) { StaffAccount* nx = cur->next; delete cur; cur = nx; }
        table[i] = nullptr;
    }
    count = 0;
}

StaffAccount* StaffRegistry::find(const string& username) const {
    string key = Utils::toLower(Utils::trim(username));
    for (StaffAccount* a = table[hashKey(key)]; a; a = a->next)
        if (a->username == key) return a;
    return nullptr;
}

bool StaffRegistry::add(const string& username, int role, const string& password, bool mustChange) {
    string key = Utils::toLower(Utils::trim(username));
    if (!Utils::isValidUsername(key) || find(key)) return false;
    if (role < ROLE_AGENT || role > ROLE_USER) return false;
    StaffAccount* a = new StaffAccount();
    a->username = key;
    a->role = role;
    a->salt = makeSalt();
    a->hash = hashPassword(a->salt, password);
    a->mustChange = mustChange;
    int slot = hashKey(key);
    a->next = table[slot];
    table[slot] = a;
    count++;
    return true;
}

bool StaffRegistry::setPassword(StaffAccount* a, const string& password, bool mustChange) {
    if (!a) return false;
    a->salt = makeSalt();
    a->hash = hashPassword(a->salt, password);
    a->mustChange = mustChange;
    return true;
}

bool StaffRegistry::passwordMatches(const StaffAccount* a, const string& password) const {
    return a && hashPassword(a->salt, password) == a->hash;
}

void StaffRegistry::unlock(StaffAccount* a) {
    if (!a) return;
    a->failedAttempts = 0;
    a->lockedUntil = 0;
}

AuthResult StaffRegistry::authenticate(const string& username, const string& password,
                                       long long now, StaffAccount*& out, int& minutesLeft) {
    out = nullptr;
    minutesLeft = 0;
    StaffAccount* a = find(username);
    if (!a) {
        hashPassword("none", password);               // same work as a real check: no timing hint
        return AUTH_BAD_LOGIN;
    }
    if (!a->active) return AUTH_DISABLED;
    if (a->lockedUntil > now) {
        minutesLeft = (int)((a->lockedUntil - now + 59) / 60);
        return AUTH_LOCKED;
    }
    if (a->lockedUntil != 0) { a->lockedUntil = 0; a->failedAttempts = 0; }   // lock has expired

    if (passwordMatches(a, password)) {
        a->failedAttempts = 0;
        out = a;
        return AUTH_OK;
    }
    a->failedAttempts++;
    if (a->failedAttempts >= MAX_FAILED) {
        a->lockedUntil = now + LOCK_SECONDS;
        a->failedAttempts = 0;
        minutesLeft = LOCK_SECONDS / 60;
        return AUTH_JUST_LOCKED;
    }
    return AUTH_BAD_LOGIN;
}

int StaffRegistry::activeAdmins() const {
    int n = 0;
    for (int i = 0; i < TABLE_SIZE; i++)
        for (StaffAccount* a = table[i]; a; a = a->next)
            if (a->role == ROLE_ADMIN && a->active) n++;
    return n;
}

int StaffRegistry::size() const { return count; }

int StaffRegistry::toArray(StaffAccount** arr, int maxSize) const {
    int n = 0;
    for (int i = 0; i < TABLE_SIZE && n < maxSize; i++)
        for (StaffAccount* a = table[i]; a && n < maxSize; a = a->next) arr[n++] = a;
    for (int i = 1; i < n; i++) {                      // insertion sort by user name
        StaffAccount* key = arr[i];
        int j = i - 1;
        while (j >= 0 && arr[j]->username > key->username) { arr[j + 1] = arr[j]; j--; }
        arr[j + 1] = key;
    }
    return n;
}

// ---------------------------------------------------------------- file
int StaffRegistry::load(const string& filename, int& skipped) {
    ifstream in(filename.c_str());
    if (!in) return -1;
    string line;
    int loaded = 0;
    while (getline(in, line)) {
        if (line.empty() || line[0] == '#' || line[0] == '\r') continue;
        string p[8];
        int n = 0;
        string cur;
        for (size_t i = 0; i <= line.length(); i++) {
            if (i == line.length() || line[i] == ',') { if (n < 8) p[n++] = cur; cur = ""; }
            else if (line[i] != '\r') cur += line[i];
        }
        int role = atoi(p[1].c_str());
        bool good = (n == 8) && Utils::isValidUsername(p[0]) && !find(p[0]) &&
                    role >= ROLE_AGENT && role <= ROLE_USER && !p[2].empty() && !p[3].empty();
        if (!good) { skipped++; continue; }
        StaffAccount* a = new StaffAccount();
        a->username = p[0];
        a->role = role;
        a->salt = p[2];
        a->hash = strtoull(p[3].c_str(), nullptr, 10);
        a->failedAttempts = atoi(p[4].c_str());
        a->lockedUntil = atoll(p[5].c_str());
        a->active = (p[6] == "1");
        a->mustChange = (p[7] == "1");
        int slot = hashKey(a->username);
        a->next = table[slot];
        table[slot] = a;
        count++;
        loaded++;
    }
    return loaded;
}

bool StaffRegistry::save(const string& filename) const {
    string tmp = filename + ".tmp";
    {
        ofstream out(tmp.c_str());
        if (!out) return false;
        out << "# username,role,salt,passwordHash,failedAttempts,lockedUntil,active,mustChange\n";
        int n = count;
        StaffAccount** list = new StaffAccount*[n > 0 ? n : 1];
        toArray(list, n);
        for (int i = 0; i < n; i++) {
            StaffAccount* a = list[i];
            out << a->username << "," << a->role << "," << a->salt << "," << a->hash << ","
                << a->failedAttempts << "," << a->lockedUntil << ","
                << (a->active ? 1 : 0) << "," << (a->mustChange ? 1 : 0) << "\n";
        }
        delete[] list;
        out.flush();
        if (!out) return false;
    }
    return Utils::commitFile(tmp, filename);
}
