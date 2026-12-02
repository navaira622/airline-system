#include "PassengerHash.h"
using namespace std;

PassengerHash::PassengerHash() : count(0) {
    for (int i = 0; i < TABLE_SIZE; i++) table[i] = nullptr;
}

PassengerHash::~PassengerHash() { clear(); }

int PassengerHash::hashKey(const string& key) {
    unsigned long h = 0;
    for (size_t i = 0; i < key.length(); i++)
        h = h * 31 + (unsigned char)key[i];
    return (int)(h % TABLE_SIZE);
}

bool PassengerHash::insert(const string& bookingId, const string& flightId) {
    string dummy;
    if (find(bookingId, dummy)) return false;
    int i = hashKey(bookingId);
    HashEntry* e = new HashEntry(bookingId, flightId);
    e->next = table[i];          // insert at the head of the chain
    table[i] = e;
    count++;
    return true;
}

bool PassengerHash::find(const string& bookingId, string& flightIdOut) const {
    for (HashEntry* e = table[hashKey(bookingId)]; e; e = e->next) {
        if (e->bookingId == bookingId) { flightIdOut = e->flightId; return true; }
    }
    return false;
}

bool PassengerHash::remove(const string& bookingId) {
    int i = hashKey(bookingId);
    HashEntry* cur = table[i];
    HashEntry* prev = nullptr;
    while (cur) {
        if (cur->bookingId == bookingId) {
            if (prev) prev->next = cur->next;
            else      table[i] = cur->next;
            delete cur;
            count--;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

int PassengerHash::size() const { return count; }

void PassengerHash::clear() {
    for (int i = 0; i < TABLE_SIZE; i++) {
        HashEntry* cur = table[i];
        while (cur) { HashEntry* n = cur->next; delete cur; cur = n; }
        table[i] = nullptr;
    }
    count = 0;
}

// =========================================================================
// CnicIndex : open addressing with linear probing
// =========================================================================
CnicIndex::CnicIndex() : slots(nullptr), capacity(31), used(0), tombstones(0) {
    slots = new Slot[capacity];
}

CnicIndex::~CnicIndex() { delete[] slots; }

int CnicIndex::hashKey(const string& key, int cap) {
    unsigned long h = 0;
    for (size_t i = 0; i < key.length(); i++)
        h = h * 31 + (unsigned char)key[i];
    return (int)(h % cap);
}

int CnicIndex::findSlot(const string& cnic) const {
    int i = hashKey(cnic, capacity);
    for (int probes = 0; probes < capacity; probes++) {
        if (slots[i].state == EMPTY) return -1;                       // chain ends: not stored
        if (slots[i].state == USED && slots[i].cnic == cnic) return i;
        i = (i + 1) % capacity;                                       // taken or deleted: next slot
    }
    return -1;
}

void CnicIndex::rehash(int newCapacity) {
    Slot* old = slots;
    int oldCapacity = capacity;

    slots = new Slot[newCapacity];
    capacity = newCapacity;
    used = 0;
    tombstones = 0;                       // tombstones are not copied: they disappear here

    for (int i = 0; i < oldCapacity; i++) {
        if (old[i].state != USED) continue;
        int j = hashKey(old[i].cnic, capacity);
        while (slots[j].state == USED) j = (j + 1) % capacity;
        slots[j].cnic = old[i].cnic;
        slots[j].bookings = old[i].bookings;
        slots[j].state = USED;
        used++;
    }
    delete[] old;
}

void CnicIndex::add(const string& cnic) {
    int found = findSlot(cnic);
    if (found != -1) { slots[found].bookings++; return; }

    if ((used + tombstones + 1) * 2 > capacity)       // keep the table at most half full
        rehash(capacity * 2 + 1);

    int i = hashKey(cnic, capacity);
    int firstDeleted = -1;
    while (slots[i].state != EMPTY) {
        if (slots[i].state == DELETED && firstDeleted == -1) firstDeleted = i;
        i = (i + 1) % capacity;
    }
    int target = (firstDeleted != -1) ? firstDeleted : i;   // reuse a tombstone if we passed one
    if (slots[target].state == DELETED) tombstones--;
    slots[target].cnic = cnic;
    slots[target].bookings = 1;
    slots[target].state = USED;
    used++;
}

void CnicIndex::drop(const string& cnic) {
    int i = findSlot(cnic);
    if (i == -1) return;
    slots[i].bookings--;
    if (slots[i].bookings <= 0) {
        slots[i].state = DELETED;         // tombstone, so other probe chains keep working
        slots[i].cnic = "";
        slots[i].bookings = 0;
        used--;
        tombstones++;
    }
}

int CnicIndex::countOf(const string& cnic) const {
    int i = findSlot(cnic);
    return (i == -1) ? 0 : slots[i].bookings;
}

void CnicIndex::clear() {
    delete[] slots;
    capacity = 31;
    slots = new Slot[capacity];
    used = 0;
    tombstones = 0;
}

int CnicIndex::size() const { return used; }
