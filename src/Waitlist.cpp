#include "Waitlist.h"
#include <iostream>
#include <iomanip>
using namespace std;

Waitlist::Waitlist() : front(nullptr), rear(nullptr), count(0) {}

Waitlist::~Waitlist() {
    while (front) {
        QueueNode* next = front->next;
        delete front;
        front = next;
    }
}

void Waitlist::enqueue(const string& bookingId, const string& name,
                       const string& cnic, int ticketClass, const string& owner) {
    QueueNode* n = new QueueNode(bookingId, name, cnic, ticketClass);
    n->owner = owner;
    if (!rear) front = rear = n;
    else { rear->next = n; rear = n; }
    count++;
}

bool Waitlist::dequeue(QueueNode& out) {
    if (!front) return false;
    QueueNode* old = front;
    out.bookingId = old->bookingId;
    out.name = old->name;
    out.cnic = old->cnic;
    out.ticketClass = old->ticketClass;
    out.owner = old->owner;
    front = old->next;
    if (!front) rear = nullptr;      // queue became empty
    delete old;
    count--;
    return true;
}

bool Waitlist::isEmpty() const { return front == nullptr; }
int Waitlist::size() const { return count; }
QueueNode* Waitlist::getFront() const { return front; }

QueueNode* Waitlist::findByBookingId(const string& id) const {
    for (QueueNode* c = front; c; c = c->next)
        if (c->bookingId == id) return c;
    return nullptr;
}

QueueNode* Waitlist::findByCnic(const string& cnic) const {
    for (QueueNode* c = front; c; c = c->next)
        if (c->cnic == cnic) return c;
    return nullptr;
}

bool Waitlist::removeByBookingId(const string& id) {
    QueueNode* cur = front;
    QueueNode* prev = nullptr;
    while (cur) {
        if (cur->bookingId == id) {
            if (prev) prev->next = cur->next;
            else      front = cur->next;
            if (cur == rear) rear = prev;
            delete cur;
            count--;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

void Waitlist::display() const {
    if (!front) { cout << "  (waiting list is empty)\n"; return; }
    int pos = 1;
    for (QueueNode* c = front; c; c = c->next, pos++)
        cout << "  #" << pos << "  " << left << setw(8) << c->bookingId << setw(20) << c->name
             << className(c->ticketClass) << "\n";
}
