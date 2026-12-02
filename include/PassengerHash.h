#pragma once
#include <string>
using namespace std;

// Hash table (separate chaining): booking ID -> flight ID.
// Lets us find which flight a booking belongs to in O(1) average time,
// instead of searching every flight's passenger list.
struct HashEntry {
    string bookingId;
    string flightId;
    HashEntry* next;
    HashEntry(const string& b, const string& f) : bookingId(b), flightId(f), next(nullptr) {}
};

class PassengerHash {
private:
    static const int TABLE_SIZE = 101;     // prime number
    HashEntry* table[TABLE_SIZE];
    int count;

    static int hashKey(const string& key);

public:
    PassengerHash();
    ~PassengerHash();
    PassengerHash(const PassengerHash&) = delete;
    PassengerHash& operator=(const PassengerHash&) = delete;

    bool insert(const string& bookingId, const string& flightId);   // false if ID exists
    bool find(const string& bookingId, string& flightIdOut) const;
    bool remove(const string& bookingId);
    int size() const;
    void clear();
};


// ---------------------------------------------------------------------------
// Second hash table, this time with OPEN ADDRESSING (linear probing).
// Key = CNIC, value = how many active bookings (confirmed or waiting) that CNIC has.
// It answers "does this CNIC have any booking at all?" in O(1) average time,
// so the CNIC search and the duplicate-booking check can skip scanning every flight.
//
//  - Linear probing: if a slot is taken, try the next slot (wrap around).
//  - Deleting must not break a probe chain, so a removed slot is marked DELETED
//    (a "tombstone"), not EMPTY.
//  - When the table is more than half full it is rehashed into a bigger array.
// ---------------------------------------------------------------------------
class CnicIndex {
private:
    enum SlotState { EMPTY = 0, USED = 1, DELETED = 2 };
    struct Slot {
        string cnic;
        int bookings;
        int state;
        Slot() : bookings(0), state(EMPTY) {}
    };

    Slot* slots;
    int capacity;
    int used;          // slots in state USED
    int tombstones;    // slots in state DELETED

    static int hashKey(const string& key, int cap);
    int findSlot(const string& cnic) const;      // index of the USED slot, or -1
    void rehash(int newCapacity);

public:
    CnicIndex();
    ~CnicIndex();
    CnicIndex(const CnicIndex&) = delete;
    CnicIndex& operator=(const CnicIndex&) = delete;

    void add(const string& cnic);                // bookings++ (creates the entry if new)
    void drop(const string& cnic);               // bookings-- (removes the entry at 0)
    int countOf(const string& cnic) const;       // 0 if the CNIC is unknown
    void clear();
    int size() const;                            // number of different CNICs stored
};
