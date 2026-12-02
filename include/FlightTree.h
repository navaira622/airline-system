#pragma once
#include "Flight.h"

// NOTES FOR EVERYONE USING THIS CLASS
// 1) remove() deletes only the tree node. It does NOT delete the flight's
//    passengers or waitlist pointers: AirlineSystem must free them first.
// 2) Do not keep a Flight* across a remove(). Removing a node with two
//    children copies another flight's data into that node, so an old pointer
//    may then point at a different flight. Search again by ID instead.
class FlightTree {
private:
    FlightNode* root;
    int count;

    // ---- AVL helpers ----
    int height(FlightNode* n) const;
    int balanceFactor(FlightNode* n) const;   // left height - right height
    void updateHeight(FlightNode* n);
    FlightNode* rotateRight(FlightNode* y);
    FlightNode* rotateLeft(FlightNode* x);
    FlightNode* rebalance(FlightNode* n);

    // ---- recursive workers ----
    FlightNode* insertNode(FlightNode* node, const Flight& f, bool& inserted);
    FlightNode* removeNode(FlightNode* node, const string& id, bool& removed);
    FlightNode* minNode(FlightNode* node) const;
    void destroy(FlightNode* node);
    void inorderHelper(FlightNode* node) const;
    void preorderHelper(FlightNode* node) const;
    void postorderHelper(FlightNode* node) const;
    void fillArray(FlightNode* node, Flight** arr, int& index, int maxSize) const;

public:
    FlightTree();
    ~FlightTree();
    FlightTree(const FlightTree&) = delete;             // no accidental copies
    FlightTree& operator=(const FlightTree&) = delete;

    bool insert(const Flight& f);            // false if the ID already exists
    bool remove(const string& id);           // false if the ID is not found
    Flight* search(const string& id) const;  // nullptr if not found

    // Fills arr with pointers to every flight in ID order (at most maxSize).
    // Returns how many were stored. Used by Sorting and FileManager.
    int toArray(Flight** arr, int maxSize) const;

    void inorder() const;     // sorted by flight ID
    void preorder() const;
    void postorder() const;

    int size() const;
    bool isEmpty() const;
    int getHeight() const;
};