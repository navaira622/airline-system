#include "FlightTree.h"
#include <iostream>
#include <iomanip>
using namespace std;

// ---------- small print helper (does not touch passengers/waitlist) ----------
static void printFlight(const Flight& f) {
    cout << left << setw(10) << f.flightId
         << setw(14) << f.origin
         << "-> " << setw(14) << f.destination
         << "Rs " << setw(10) << fixed << setprecision(0) << f.price
         << "Seats: " << f.totalSeats << "\n";
}

// ---------- constructor / destructor ----------
FlightTree::FlightTree() : root(nullptr), count(0) {}

FlightTree::~FlightTree() {
    destroy(root);
    root = nullptr;
}

// ---------- AVL helpers ----------
int FlightTree::height(FlightNode* n) const {
    return n ? n->height : 0;
}

int FlightTree::balanceFactor(FlightNode* n) const {
    return n ? height(n->left) - height(n->right) : 0;
}

void FlightTree::updateHeight(FlightNode* n) {
    if (!n) return;
    int hl = height(n->left), hr = height(n->right);
    n->height = 1 + (hl > hr ? hl : hr);      // height = 1 + taller child
}

FlightNode* FlightTree::rotateRight(FlightNode* y) {
    FlightNode* x = y->left;
    FlightNode* t2 = x->right;

    x->right = y;
    y->left = t2;

    updateHeight(y);   // y is now lower, update it first
    updateHeight(x);
    return x;          // new root of this subtree
}

FlightNode* FlightTree::rotateLeft(FlightNode* x) {
    FlightNode* y = x->right;
    FlightNode* t2 = y->left;

    y->left = x;
    x->right = t2;

    updateHeight(x);
    updateHeight(y);
    return y;
}

FlightNode* FlightTree::rebalance(FlightNode* n) {
    if (!n) return nullptr;
    updateHeight(n);
    int bf = balanceFactor(n);

    // left heavy
    if (bf > 1) {
        if (balanceFactor(n->left) < 0)          // Left-Right case
            n->left = rotateLeft(n->left);
        return rotateRight(n);                   // Left-Left case
    }
    // right heavy
    if (bf < -1) {
        if (balanceFactor(n->right) > 0)         // Right-Left case
            n->right = rotateRight(n->right);
        return rotateLeft(n);                    // Right-Right case
    }
    return n;
}

// ---------- insert ----------
FlightNode* FlightTree::insertNode(FlightNode* node, const Flight& f, bool& inserted) {
    if (!node) {
        inserted = true;
        return new FlightNode(f);
    }
    if (f.flightId < node->data.flightId)
        node->left = insertNode(node->left, f, inserted);
    else if (f.flightId > node->data.flightId)
        node->right = insertNode(node->right, f, inserted);
    else
        inserted = false;       // duplicate ID, change nothing

    return rebalance(node);
}

bool FlightTree::insert(const Flight& f) {
    bool inserted = false;
    root = insertNode(root, f, inserted);
    if (inserted) count++;
    return inserted;
}

// ---------- search ----------
Flight* FlightTree::search(const string& id) const {
    FlightNode* cur = root;
    while (cur) {
        if (id == cur->data.flightId) return &cur->data;
        cur = (id < cur->data.flightId) ? cur->left : cur->right;
    }
    return nullptr;
}

// ---------- remove ----------
FlightNode* FlightTree::minNode(FlightNode* node) const {
    while (node && node->left) node = node->left;
    return node;
}

FlightNode* FlightTree::removeNode(FlightNode* node, const string& id, bool& removed) {
    if (!node) return nullptr;      // not found, removed stays false

    if (id < node->data.flightId) {
        node->left = removeNode(node->left, id, removed);
    }
    else if (id > node->data.flightId) {
        node->right = removeNode(node->right, id, removed);
    }
    else {
        removed = true;
        // 0 or 1 child
        if (!node->left || !node->right) {
            FlightNode* child = node->left ? node->left : node->right;
            delete node;            // note: passengers/waitlist are NOT deleted here
            return child;           // may be nullptr (leaf)
        }
        // 2 children: copy in-order successor, then remove it from the right subtree
        FlightNode* succ = minNode(node->right);
        string succId = succ->data.flightId;   // copy before the node is deleted
        node->data = succ->data;
        bool dummy = false;
        node->right = removeNode(node->right, succId, dummy);
    }
    return rebalance(node);
}

bool FlightTree::remove(const string& id) {
    bool removed = false;
    root = removeNode(root, id, removed);
    if (removed) count--;
    return removed;
}

// ---------- destroy ----------
void FlightTree::destroy(FlightNode* node) {
    if (!node) return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

// ---------- traversals ----------
void FlightTree::inorderHelper(FlightNode* node) const {
    if (!node) return;
    inorderHelper(node->left);
    printFlight(node->data);
    inorderHelper(node->right);
}

void FlightTree::preorderHelper(FlightNode* node) const {
    if (!node) return;
    printFlight(node->data);
    preorderHelper(node->left);
    preorderHelper(node->right);
}

void FlightTree::postorderHelper(FlightNode* node) const {
    if (!node) return;
    postorderHelper(node->left);
    postorderHelper(node->right);
    printFlight(node->data);
}

void FlightTree::inorder() const {
    if (!root) { cout << "No flights.\n"; return; }
    inorderHelper(root);
}

void FlightTree::preorder() const {
    if (!root) { cout << "No flights.\n"; return; }
    preorderHelper(root);
}

void FlightTree::postorder() const {
    if (!root) { cout << "No flights.\n"; return; }
    postorderHelper(root);
}

// ---------- toArray (in-order, pointers to the real flights) ----------
void FlightTree::fillArray(FlightNode* node, Flight** arr, int& index, int maxSize) const {
    if (!node) return;
    fillArray(node->left, arr, index, maxSize);
    if (index < maxSize) {
        arr[index] = &node->data;
        index++;
    }
    fillArray(node->right, arr, index, maxSize);
}

int FlightTree::toArray(Flight** arr, int maxSize) const {
    int index = 0;
    fillArray(root, arr, index, maxSize);
    return index;
}

// ---------- small getters ----------
int FlightTree::size() const { return count; }
bool FlightTree::isEmpty() const { return root == nullptr; }
int FlightTree::getHeight() const { return height(root); }
