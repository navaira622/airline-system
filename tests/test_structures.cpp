// Unit tests for every data structure (no menus, no files).
// Build and run:   make test        (or see the g++ line in the Makefile)
#include "FlightTree.h"
#include "PassengerList.h"
#include "Waitlist.h"
#include "BoardingHeap.h"
#include "PassengerHash.h"
#include "UndoStack.h"
#include "Sorting.h"
#include "Graph.h"
#include "Staff.h"
#include "AuditLog.h"
#include "FileManager.h"
#include "Utils.h"
#include <iostream>
#include <cstdio>
#include <fstream>
using namespace std;

static int passed = 0, failed = 0;

static void check(bool ok, const string& what) {
    if (ok) { passed++; cout << "  PASS  " << what << "\n"; }
    else    { failed++; cout << "  FAIL  " << what << "\n"; }
}

static bool isSortedBy(Flight** a, int n, SortKey key) {
    for (int i = 1; i < n; i++) {
        bool inOrder = true;
        if (key == BY_PRICE) inOrder = a[i - 1]->price <= a[i]->price;
        else if (key == BY_SEATS) inOrder = a[i - 1]->totalSeats <= a[i]->totalSeats;
        else inOrder = a[i - 1]->flightId <= a[i]->flightId;
        if (!inOrder) return false;
    }
    return true;
}

void testAVL() {
    cout << "\n[AVL tree]\n";
    FlightTree t;
    char id[16];
    for (int i = 1; i <= 1000; i++) { sprintf(id, "F%05d", i); t.insert(Flight(id, "A", "B", 100 + i, 10)); }
    check(t.size() == 1000, "1000 sorted inserts stored");
    check(t.getHeight() <= 14, "height stays about log2(n) after sorted inserts");
    check(!t.insert(Flight("F00001", "A", "B", 1, 1)), "duplicate ID rejected");
    check(t.search("F00500") != nullptr && t.search("X") == nullptr, "search finds / misses");
    for (int i = 1; i <= 1000; i += 2) { sprintf(id, "F%05d", i); t.remove(id); }
    check(t.size() == 500 && t.search("F00001") == nullptr && t.search("F00002") != nullptr, "remove keeps the rest");
    check(t.getHeight() <= 11, "still balanced after 500 removals");
    check(!t.remove("NOPE"), "remove of unknown ID returns false");
    Flight* arr[600];
    int n = t.toArray(arr, 600);
    check(n == 500 && isSortedBy(arr, n, BY_ID), "toArray is in ID order");
}

void testList() {
    cout << "\n[Doubly linked list]\n";
    PassengerList l;
    PassengerNode* a = l.add("B001", "Ali", "1", 1, 1);
    PassengerNode* b = l.add("B002", "Ayesha", "2", 2, 2);
    PassengerNode* c = l.add("B003", "Hamza", "3", 3, 3);
    check(l.size() == 3 && l.getHead() == a, "three added, head is first");
    l.unlink(b);
    check(l.size() == 2 && a->next == c && c->prev == a, "middle node unlinked, neighbours reconnected");
    l.unlink(a);
    check(l.getHead() == c && c->prev == nullptr, "head removal");
    l.unlink(c);
    check(l.size() == 0 && l.getHead() == nullptr, "last node removal leaves empty list");
    l.add("B004", "X", "4", 1, 2);
    check(l.firstFreeSeat(3) == 1, "firstFreeSeat gives lowest free seat");
    l.add("B005", "Y", "5", 1, 1);
    l.add("B006", "Z", "6", 1, 3);
    check(l.firstFreeSeat(3) == 0, "firstFreeSeat is 0 when full");
    check(l.findByBookingId("B005") != nullptr && l.findByCnic("6") != nullptr && l.findByCnic("9") == nullptr, "find by booking ID / CNIC");
}

void testQueue() {
    cout << "\n[Waitlist queue]\n";
    Waitlist w;
    w.enqueue("B1", "Sara", "1", 1);
    w.enqueue("B2", "Ahmed", "2", 1);
    w.enqueue("B3", "Zain", "3", 1);
    check(w.size() == 3, "three enqueued");
    QueueNode out("", "", "", 1);
    w.dequeue(out);
    check(out.bookingId == "B1", "FIFO: first in comes out first");
    check(w.removeByBookingId("B3") && w.size() == 1, "remove from the rear");
    w.dequeue(out);
    check(out.bookingId == "B2" && w.isEmpty(), "queue becomes empty");
    check(!w.dequeue(out), "dequeue on empty queue returns false");
    w.enqueue("B4", "New", "4", 1);
    check(w.getFront()->bookingId == "B4", "queue works again after emptying");
}

void testHeap() {
    cout << "\n[Max-heap]\n";
    PassengerNode e1("B1", "E1", "1", 1, 1), e2("B2", "E2", "2", 1, 2), bz("B3", "Biz", "3", 2, 3), f1("B4", "F1", "4", 3, 4), f2("B5", "F2", "5", 3, 5);
    e1.checkInOrder = 1; e2.checkInOrder = 2; bz.checkInOrder = 3; f1.checkInOrder = 4; f2.checkInOrder = 5;
    BoardingHeap h(5);
    h.insert(&e1); h.insert(&e2); h.insert(&bz); h.insert(&f1); h.insert(&f2);
    check(h.size() == 5, "five inserted");
    check(h.extractMax() == &f1 && h.extractMax() == &f2, "First Class first, earlier check-in first");
    check(h.extractMax() == &bz, "then Business");
    check(h.extractMax() == &e1 && h.extractMax() == &e2, "then Economy in check-in order");
    check(h.extractMax() == nullptr && h.isEmpty(), "empty heap returns nullptr");
    BoardingHeap small(1);
    check(small.insert(&e1) && !small.insert(&e2), "insert refused when full");
}

void testHashes() {
    cout << "\n[Hash tables]\n";
    PassengerHash h;
    check(h.insert("B001", "PK-1") && !h.insert("B001", "PK-2"), "chaining: duplicate key rejected");
    string f;
    check(h.find("B001", f) && f == "PK-1", "chaining: find");
    for (int i = 0; i < 500; i++) { char k[12]; sprintf(k, "K%d", i); h.insert(k, "F"); }
    check(h.size() == 501 && h.find("K499", f), "chaining: 500 more keys with collisions");
    check(h.remove("K10") && !h.find("K10", f) && h.find("K11", f), "chaining: remove does not break the chain");

    CnicIndex c;
    c.add("111"); c.add("111"); c.add("222");
    check(c.countOf("111") == 2 && c.countOf("222") == 1 && c.countOf("333") == 0, "open addressing: counts");
    c.drop("111");
    check(c.countOf("111") == 1, "open addressing: drop decrements");
    c.drop("111"); c.drop("111");
    check(c.countOf("111") == 0 && c.size() == 1, "open addressing: entry removed at zero");
    char k[16];
    for (int i = 0; i < 300; i++) { sprintf(k, "%013d", i); c.add(k); }       // forces several rehashes
    bool all = true;
    for (int i = 0; i < 300; i++) { sprintf(k, "%013d", i); if (c.countOf(k) != 1) all = false; }
    check(all && c.countOf("222") == 1, "open addressing: 300 keys survive rehashing");
    for (int i = 0; i < 300; i += 2) { sprintf(k, "%013d", i); c.drop(k); }
    bool odd = true;
    for (int i = 1; i < 300; i += 2) { sprintf(k, "%013d", i); if (c.countOf(k) != 1) odd = false; }
    check(odd, "open addressing: tombstones do not hide later keys");
}

void testStack() {
    cout << "\n[Undo stack]\n";
    UndoStack s;
    s.push("B1", "F1"); s.push("B2", "F2");
    string b, f;
    check(s.pop(b, f) && b == "B2", "LIFO: last pushed comes out first");
    check(s.pop(b, f) && b == "B1" && s.isEmpty(), "second pop, stack empty");
    check(!s.pop(b, f), "pop on empty stack returns false");
}

void testSorting() {
    cout << "\n[Sorting]\n";
    Flight data[8] = {
        Flight("F3", "A", "B", 300, 50), Flight("F1", "A", "B", 100, 10), Flight("F7", "A", "B", 700, 10),
        Flight("F2", "A", "B", 200, 120), Flight("F5", "A", "B", 500, 50), Flight("F4", "A", "B", 400, 10),
        Flight("F6", "A", "B", 600, 300), Flight("F8", "A", "B", 100, 50)
    };
    Flight* arr[8];
    SortKey keys[3] = { BY_ID, BY_PRICE, BY_SEATS };
    const char* names[3] = { "ID", "price", "seats" };
    for (int k = 0; k < 3; k++) {
        for (int i = 0; i < 8; i++) arr[i] = &data[i];
        Sorting::mergeSort(arr, 8, keys[k]);
        check(isSortedBy(arr, 8, keys[k]), string("merge sort by ") + names[k]);
        for (int i = 0; i < 8; i++) arr[i] = &data[i];
        Sorting::insertionSort(arr, 8, keys[k]);
        check(isSortedBy(arr, 8, keys[k]), string("insertion sort by ") + names[k]);
        for (int i = 0; i < 8; i++) arr[i] = &data[i];
        Sorting::quickSort(arr, 8, keys[k]);
        check(isSortedBy(arr, 8, keys[k]), string("quick sort by ") + names[k]);
    }
    for (int i = 0; i < 8; i++) arr[i] = &data[i];
    check(Sorting::countingSortBySeats(arr, 8) && isSortedBy(arr, 8, BY_SEATS), "counting sort by seats");
    check(Sorting::getComparisons() == 0, "counting sort makes 0 comparisons");
    // stability: seats 10 appear in the order F1, F7, F4 in the input
    check(arr[0]->flightId == "F1" && arr[1]->flightId == "F7" && arr[2]->flightId == "F4", "counting sort is stable");
    Flight* one[1] = { &data[0] };
    Sorting::quickSort(one, 1, BY_ID);
    Sorting::quickSort(one, 0, BY_ID);
    check(true, "quick sort handles 0 and 1 elements");
    // already sorted input (what the AVL tree produces) must not break quick sort
    Flight many[400];
    Flight* big[400];
    for (int i = 0; i < 400; i++) { char id[12]; sprintf(id, "F%04d", i); many[i] = Flight(id, "A", "B", i, 7); big[i] = &many[i]; }
    Sorting::quickSort(big, 400, BY_ID);
    check(isSortedBy(big, 400, BY_ID), "quick sort on 400 already-sorted flights");
    Sorting::quickSort(big, 400, BY_SEATS);                // 400 equal keys
    check(isSortedBy(big, 400, BY_SEATS), "quick sort on 400 equal keys");
}

void testGraph() {
    cout << "\n[Graph: BFS, Dijkstra, Prim]\n";
    Graph g;
    g.addRoute("Quetta", "Islamabad", 18000, "PK-101");
    g.addRoute("Quetta", "Karachi", 22000, "PK-105");
    g.addRoute("Islamabad", "Lahore", 8000, "PK-106");
    g.addRoute("Islamabad", "Dubai", 70000, "PK-107");
    g.addRoute("Karachi", "Dubai", 55000, "PK-103");
    g.addRoute("Lahore", "Dubai", 60000, "PK-104");
    g.addRoute("Islamabad", "Karachi", 15000, "PK-102");
    g.addRoute("Dubai", "Muscat", 30000, "EK-1");
    check(g.getCityCount() == 6, "six cities created");
    check(g.isReachable("Quetta", "Muscat") && !g.isReachable("Muscat", "Quetta"), "BFS respects one-way flights");

    string path[MAX_CITIES + 1], ids[MAX_CITIES + 1];
    int hops = 0; long long total = 0;
    check(g.cheapestRoute("Quetta", "Dubai", path, ids, hops, total) && total == 77000 && hops == 2 && path[1] == "Karachi",
          "Dijkstra: Quetta -> Karachi -> Dubai = 77000");
    check(g.cheapestRoute("Quetta", "Lahore", path, ids, hops, total) && total == 26000, "Dijkstra: Quetta -> Islamabad -> Lahore = 26000");
    check(!g.cheapestRoute("Dubai", "Lahore", path, ids, hops, total), "Dijkstra: no route returns false");

    string a[MAX_CITIES], b[MAX_CITIES], f[MAX_CITIES];
    long long c[MAX_CITIES];
    int edges = 0, reached = 0;
    check(g.minimumSpanningTree("Quetta", a, b, c, f, edges, total, reached), "Prim: runs from Quetta");
    // links: Islamabad-Lahore 8000, Islamabad-Karachi 15000, Quetta-Islamabad 18000, Karachi-Dubai 55000, Dubai-Muscat 30000
    check(edges == 5 && reached == 6 && total == 8000 + 15000 + 18000 + 55000 + 30000, "Prim: 5 links, total 126000");
    check(!g.minimumSpanningTree("Atlantis", a, b, c, f, edges, total, reached), "Prim: unknown city returns false");

    Graph lonely;
    lonely.addRoute("A", "B", 10, "X1");
    lonely.addRoute("C", "D", 5, "X2");
    lonely.minimumSpanningTree("A", a, b, c, f, edges, total, reached);
    check(edges == 1 && reached == 2 && total == 10, "Prim: disconnected network only reaches its own part");
}


void testStaff() {
    cout << "\n[Staff accounts]\n";
    StaffRegistry r;
    check(r.add("Admin", ROLE_ADMIN, "Admin@123", true), "add account (name is lower-cased)");
    check(!r.add("admin", ROLE_AGENT, "x1234567", false), "duplicate user name rejected");
    check(!r.add("a b", ROLE_AGENT, "x1234567", false) && !r.add("ab", ROLE_AGENT, "x1234567", false), "invalid user names rejected");
    check(r.add("agent1", ROLE_AGENT, "Passw0rd1", false) && r.add("gate1", ROLE_GATE, "Passw0rd2", false), "agent and gate accounts added");
    StaffAccount* a = r.find("AGENT1");
    check(a != nullptr && a->role == ROLE_AGENT && a->hash != 0, "find is case-insensitive");
    check(a->hash != StaffRegistry::hashPassword("other", "Passw0rd1"), "salt changes the hash");
    check(StaffRegistry::hashPassword(a->salt, "Passw0rd1") == a->hash && r.passwordMatches(a, "Passw0rd1") && !r.passwordMatches(a, "passw0rd1"), "hash is repeatable and case-sensitive");

    StaffAccount* out = nullptr; int mins = 0; long long t = 1000000;
    check(r.authenticate("agent1", "Passw0rd1", t, out, mins) == AUTH_OK && out == a, "correct password signs in");
    check(r.authenticate("nobody", "x", t, out, mins) == AUTH_BAD_LOGIN && out == nullptr, "unknown user rejected");
    check(r.authenticate("agent1", "bad1", t, out, mins) == AUTH_BAD_LOGIN, "wrong password #1");
    check(r.authenticate("agent1", "bad2", t, out, mins) == AUTH_BAD_LOGIN, "wrong password #2");
    check(r.authenticate("agent1", "bad3", t, out, mins) == AUTH_JUST_LOCKED, "third wrong password locks the account");
    check(r.authenticate("agent1", "Passw0rd1", t + 10, out, mins) == AUTH_LOCKED && mins >= 1, "locked even with the right password");
    check(r.authenticate("agent1", "Passw0rd1", t + StaffRegistry::LOCK_SECONDS + 1, out, mins) == AUTH_OK, "lock expires after 5 minutes");
    r.authenticate("agent1", "x", t, out, mins); r.authenticate("agent1", "x", t, out, mins);
    r.authenticate("agent1", "Passw0rd1", t, out, mins);
    check(a->failedAttempts == 0, "a good sign-in resets the failure counter");
    for (int i = 0; i < 3; i++) r.authenticate("gate1", "wrong", t, out, mins);
    r.unlock(r.find("gate1"));
    check(r.authenticate("gate1", "Passw0rd2", t, out, mins) == AUTH_OK, "administrator unlock works");
    a->active = false;
    check(r.authenticate("agent1", "Passw0rd1", t, out, mins) == AUTH_DISABLED, "disabled account cannot sign in");
    check(r.activeAdmins() == 1, "active administrators counted");
    r.setPassword(r.find("gate1"), "NewPass99", true);
    check(r.passwordMatches(r.find("gate1"), "NewPass99") && r.find("gate1")->mustChange, "password reset forces a change");

    StaffAccount* arr[10];
    int n = r.toArray(arr, 10);
    check(n == 3 && arr[0]->username == "admin" && arr[1]->username == "agent1" && arr[2]->username == "gate1", "toArray sorted by user name");

    const char* path = "/tmp/test_staff.txt";
    check(r.save(path), "staff file saved");
    StaffRegistry r2; int skipped = 0;
    check(r2.load(path, skipped) == 3 && skipped == 0, "staff file loaded back");
    check(r2.passwordMatches(r2.find("admin"), "Admin@123") && !r2.find("agent1")->active, "passwords and flags survive save/load");
    remove(path); remove("/tmp/test_staff.txt.bak");

    check(roleCan(ROLE_ADMIN, P_STAFF_ADMIN) && !roleCan(ROLE_AGENT, P_STAFF_ADMIN) && !roleCan(ROLE_GATE, P_STAFF_ADMIN), "only admin manages staff");
    check(roleCan(ROLE_AGENT, P_BOOK) && !roleCan(ROLE_GATE, P_BOOK), "agents book, gate staff do not");
    check(roleCan(ROLE_GATE, P_BOARD) && !roleCan(ROLE_AGENT, P_BOARD), "gate staff board, agents do not");
    check(roleCan(ROLE_ADMIN, P_REVENUE) && !roleCan(ROLE_AGENT, P_REVENUE) && !roleCan(ROLE_GATE, P_REVENUE), "only admin sees revenue");
    check(roleCan(ROLE_AGENT, P_MANIFEST) && roleCan(ROLE_GATE, P_MANIFEST) && !roleCan(ROLE_AGENT, P_MANAGE_FLIGHTS), "manifest for all, flight changes admin only");

    // passenger (user) role
    StaffRegistry pr;
    check(pr.add("pax1", ROLE_USER, "Passw0rd1", false) && pr.find("pax1")->role == ROLE_USER, "passenger account can be created");
    check(!pr.add("pax2", ROLE_USER + 1, "Passw0rd1", false), "unknown role numbers are refused");
    check(roleCan(ROLE_USER, P_USER_BROWSE) && roleCan(ROLE_USER, P_USER_BOOK) && roleCan(ROLE_USER, P_USER_MY_BOOKINGS) &&
          roleCan(ROLE_USER, P_USER_CANCEL) && roleCan(ROLE_USER, P_USER_CHECKIN) && roleCan(ROLE_USER, P_USER_ROUTES),
          "passengers get the self-service permissions");
    check(!roleCan(ROLE_USER, P_VIEW_FLIGHTS) && !roleCan(ROLE_USER, P_BOOK) && !roleCan(ROLE_USER, P_BOARD) &&
          !roleCan(ROLE_USER, P_MANAGE_FLIGHTS) && !roleCan(ROLE_USER, P_STAFF_ADMIN) && !roleCan(ROLE_USER, P_REVENUE) &&
          !roleCan(ROLE_USER, P_AUDIT) && !roleCan(ROLE_USER, P_MANIFEST), "passengers get no staff permission");
    check(!roleCan(ROLE_ADMIN, P_USER_BOOK) && !roleCan(ROLE_AGENT, P_USER_BROWSE) && !roleCan(ROLE_GATE, P_USER_CANCEL),
          "staff do not see the passenger-only screens");
}

void testAudit() {
    cout << "\n[Audit log]\n";
    const char* path = "/tmp/test_audit.log";
    remove(path);
    AuditLog log(path);
    check(log.readLast(5, nullptr, 0) == 0, "missing log reads as empty");
    string lines[10];
    for (int i = 1; i <= 7; i++) log.record("agent1", "BOOK", "entry " + to_string(i) + "\nline2 | pipe");
    int n = log.readLast(3, lines, 10);
    check(n == 3 && lines[0].find("entry 5") != string::npos && lines[2].find("entry 7") != string::npos, "readLast returns the newest lines, oldest first");
    check(lines[0].find("| agent1 | BOOK |") != string::npos, "line has user and action");
    int bars = 0;
    for (size_t i = 0; i < lines[2].length(); i++) if (lines[2][i] == '|') bars++;
    check(lines[2].find("line2") != string::npos && lines[2].find("pipe") != string::npos && bars == 3,
          "new lines and stray | in details cannot break the line format");
    check(log.readLast(100, lines, 10) == 7 || log.readLast(10, lines, 10) == 7, "all lines readable");
    AuditLog bad("/nonexistent_dir/x.log");
    bad.record("a", "B", "c");
    check(!bad.lastWriteWorked(), "write failure is reported");
    remove(path);
}

void testUtilsAndFiles() {
    cout << "\n[Validation and files]\n";
    string why;
    check(Utils::isValidTime("07:45") && Utils::isValidTime("23:59") && !Utils::isValidTime("24:00") && !Utils::isValidTime("7:45") && !Utils::isValidTime("12:60") && !Utils::isValidTime("ab:cd"), "time validation");
    check(Utils::passwordStrongEnough("Passw0rd", why) && !Utils::passwordStrongEnough("short1", why) && !Utils::passwordStrongEnough("alllettersss", why) && !Utils::passwordStrongEnough("12345678", why) && !Utils::passwordStrongEnough("with,comma1", why), "password policy");
    check(Utils::isValidUsername("agent_01") && !Utils::isValidUsername("Agent") && !Utils::isValidUsername("ab") && !Utils::isValidUsername("a-b-c"), "user name rules");

    // flights file: new 7-field format, old 5-field format, damaged lines
    const char* fpath = "/tmp/test_flights.txt";
    {
        ofstream o(fpath);
        o << "# comment\nPK-1,Quetta,Lahore,1000,10,08:30,1\nPK-2,Lahore,Quetta,2000,20\nBAD LINE\nPK-3,A,B,-5,10,09:00,0\nPK-1,Dup,Dup,1,1,10:00,0\n";
    }
    FlightTree t; int skipped = 0;
    check(FileManager::loadFlights(fpath, t, skipped) == 2 && skipped == 3, "2 flights loaded, 3 damaged/duplicate lines counted");
    Flight* f = t.search("PK-1");
    check(f && f->departure == "08:30" && f->status == FS_BOARDING, "departure time and status read");
    check(t.search("PK-2")->status == FS_SCHEDULED && t.search("PK-2")->departure.empty(), "old format defaults");
    check(FileManager::saveFlights(fpath, t), "flights saved");
    FlightTree t2; skipped = 0;
    check(FileManager::loadFlights(fpath, t2, skipped) == 2 && skipped == 0 && t2.search("PK-1")->departure == "08:30", "saved flights round-trip");
    remove(fpath); remove("/tmp/test_flights.txt.bak");

    const char* mpath = "/tmp/test_meta.txt";
    int nb = 0, no = 0;
    check(!FileManager::loadMeta("/tmp/no_such_meta.txt", nb, no), "missing meta file reported");
    check(FileManager::saveMeta(mpath, 42, 17) && FileManager::loadMeta(mpath, nb, no) && nb == 42 && no == 17, "meta round-trip (booking numbers survive restarts)");
    remove(mpath); remove("/tmp/test_meta.txt.bak");

    // commitFile keeps a backup of the previous version
    const char* cpath = "/tmp/test_commit.txt";
    { ofstream o(cpath); o << "old"; }
    { ofstream o(string(cpath) + ".tmp"); o << "new"; }
    check(Utils::commitFile(string(cpath) + ".tmp", cpath), "commitFile succeeds");
    string a, b;
    { ifstream i(cpath); getline(i, a); ifstream j(string(cpath) + ".bak"); getline(j, b); }
    check(a == "new" && b == "old", "new data in place, old data kept as .bak");
    remove(cpath); remove("/tmp/test_commit.txt.bak");

    // passenger list additions
    PassengerList l;
    l.add("B1", "Ali", "1", 1, 5, 12345);
    check(l.findBySeat(5) && l.findBySeat(5)->fare == 12345 && !l.findBySeat(6), "findBySeat and stored fare");
}

int main() {
    cout << "=== Data structure tests ===";
    testAVL();
    testList();
    testQueue();
    testHeap();
    testHashes();
    testStack();
    testSorting();
    testGraph();
    testStaff();
    testAudit();
    testUtilsAndFiles();
    cout << "\nResult: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
