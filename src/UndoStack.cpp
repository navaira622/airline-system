#include "UndoStack.h"
using namespace std;

UndoStack::UndoStack() : top(nullptr) {}

UndoStack::~UndoStack() {
    string a, b;
    while (pop(a, b)) {}
}

void UndoStack::push(const string& bookingId, const string& flightId) {
    UndoNode* n = new UndoNode(bookingId, flightId);
    n->next = top;
    top = n;
}

bool UndoStack::pop(string& bookingId, string& flightId) {
    if (!top) return false;
    UndoNode* old = top;
    bookingId = old->bookingId;
    flightId = old->flightId;
    top = old->next;
    delete old;
    return true;
}

bool UndoStack::isEmpty() const { return top == nullptr; }

void UndoStack::clear() {
    string a, b;
    while (pop(a, b)) {}
}
