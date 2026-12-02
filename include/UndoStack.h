#pragma once
#include <string>
using namespace std;

// LIFO stack of bookings made in this session, so the last one can be undone.
struct UndoNode {
    string bookingId;
    string flightId;
    UndoNode* next;
    UndoNode(const string& b, const string& f) : bookingId(b), flightId(f), next(nullptr) {}
};

class UndoStack {
private:
    UndoNode* top;
public:
    UndoStack();
    ~UndoStack();
    UndoStack(const UndoStack&) = delete;
    UndoStack& operator=(const UndoStack&) = delete;

    void push(const string& bookingId, const string& flightId);
    bool pop(string& bookingId, string& flightId);
    bool isEmpty() const;
    void clear();                 // forget everything (used when a different staff member signs in)
};
