#include "PassengerList.h"
#include <iostream>
#include <iomanip>
using namespace std;

PassengerList::PassengerList() : head(nullptr), tail(nullptr), count(0) {}

PassengerList::~PassengerList() {
    PassengerNode* cur = head;
    while (cur) {
        PassengerNode* next = cur->next;
        delete cur;
        cur = next;
    }
}

PassengerNode* PassengerList::add(const string& bookingId, const string& name,
                                  const string& cnic, int ticketClass, int seat, long long fare) {
    PassengerNode* p = new PassengerNode(bookingId, name, cnic, ticketClass, seat, fare);
    if (!tail) {                 // empty list
        head = tail = p;
    } else {
        p->prev = tail;
        tail->next = p;
        tail = p;
    }
    count++;
    return p;
}

PassengerNode* PassengerList::findByBookingId(const string& id) const {
    for (PassengerNode* cur = head; cur; cur = cur->next)
        if (cur->bookingId == id) return cur;
    return nullptr;
}

PassengerNode* PassengerList::findByCnic(const string& cnic) const {
    for (PassengerNode* cur = head; cur; cur = cur->next)
        if (cur->cnic == cnic) return cur;
    return nullptr;
}

PassengerNode* PassengerList::findBySeat(int seat) const {
    for (PassengerNode* cur = head; cur; cur = cur->next)
        if (cur->seatNumber == seat) return cur;
    return nullptr;
}

int PassengerList::firstFreeSeat(int totalSeats) const {
    if (count >= totalSeats) return 0;
    bool* taken = new bool[totalSeats + 1];
    for (int i = 0; i <= totalSeats; i++) taken[i] = false;
    for (PassengerNode* cur = head; cur; cur = cur->next)
        if (cur->seatNumber >= 1 && cur->seatNumber <= totalSeats)
            taken[cur->seatNumber] = true;
    int seat = 0;
    for (int i = 1; i <= totalSeats; i++)
        if (!taken[i]) { seat = i; break; }
    delete[] taken;
    return seat;
}

// The two pointer updates from the guide, with special cases for head and tail.
void PassengerList::unlink(PassengerNode* p) {
    if (!p) return;
    if (p->prev) p->prev->next = p->next;
    else         head = p->next;          // p was the first node
    if (p->next) p->next->prev = p->prev;
    else         tail = p->prev;          // p was the last node
    delete p;
    count--;
}

int PassengerList::size() const { return count; }
PassengerNode* PassengerList::getHead() const { return head; }

void PassengerList::display() const {
    if (!head) { cout << "  (no confirmed passengers)\n"; return; }
    cout << "  " << left << setw(8) << "Booking" << setw(20) << "Name"
         << setw(15) << "CNIC" << setw(13) << "Class" << setw(6) << "Seat" << "Status\n";
    cout << "  " << string(72, '-') << "\n";
    for (PassengerNode* cur = head; cur; cur = cur->next) {
        string status = cur->boarded ? "Boarded" : (cur->checkedIn ? "Checked in" : "Booked");
        cout << "  " << left << setw(8) << cur->bookingId << setw(20) << cur->name
             << setw(15) << maskCnic(cur->cnic) << setw(13) << className(cur->ticketClass)
             << setw(6) << cur->seatNumber << status << "\n";
    }
}
