// Web server for the Airline Management System (round 1: sign in, accounts, audit log).
// Uses only the standard library + sockets. Build: see run_web.bat / Makefile target "web".
// Windows headers must come BEFORE anything that has "using namespace std" (avoids the 'byte' clash).
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
typedef SOCKET sock_t;
#define CLOSESOCK closesocket
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
typedef int sock_t;
#define CLOSESOCK close
#endif
#include "AirlineSystem.h"
#include "PassengerList.h"
#include "Waitlist.h"
#include "BoardingHeap.h"
#include "Utils.h"
#include <iostream>
#include <fstream>
#include <sstream>
#include <map>
#include <cstdlib>
using namespace std;

static string dataDir = "data", staffPath;
static map<string, string> sessions;                 // token -> username

static string esc(const string& s) {
    string o;
    for (size_t i = 0; i < s.size(); i++) {
        char c = s[i];
        if (c == '"' || c == '\\') { o += '\\'; o += c; }
        else if (c == '\n') o += "\\n";
        else if ((unsigned char)c >= 32) o += c;
    }
    return o;
}
static string jget(const string& b, const string& key) {          // flat JSON string field
    size_t p = b.find("\"" + key + "\"");
    if (p == string::npos) return "";
    p = b.find(':', p); if (p == string::npos) return "";
    p = b.find('"', p); if (p == string::npos) return "";
    string v;
    for (p++; p < b.size() && b[p] != '"'; p++) {
        if (b[p] == '\\' && p + 1 < b.size()) p++;
        v += b[p];
    }
    return v;
}
static string slurp(const string& path) { ifstream f(path.c_str(), ios::binary); stringstream s; s << f.rdbuf(); return s.str(); }
static string err(const string& m) { return "{\"error\":\"" + esc(m) + "\"}"; }
static string statusOf(StaffAccount* a, long long now) {
    return !a->active ? "Disabled" : (a->lockedUntil > now ? "Locked" : (a->mustChange ? "Pending first sign-in" : "Active"));
}

struct Req { string method, path, body, cookie; };
struct Res { int code; string type, body, cookie; Res(int c = 200, string t = "application/json", string b = "") : code(c), type(t), body(b) {} };


struct Cap { ostringstream o; streambuf* old; Cap() : old(cout.rdbuf(o.rdbuf())) {} ~Cap() { cout.rdbuf(old); } };   // captures text the core prints
struct WebApi {                                   // friend of AirlineSystem: reuses the real booking rules
    static AirlineSystem*& S() { static AirlineSystem* s = nullptr; return s; }
    static void boot(AirlineSystem& a) { a.load(); }
    static StaffRegistry& st() { return S()->staff; }
    static AuditLog& au() { return S()->audit; }
    static Res bad(const string& m, int c = 400) { return Res(c, "application/json", err(m)); }
    static bool may(StaffAccount* u, Permission staffP, Permission userP) { return roleCan(u->role, u->role == ROLE_USER ? userP : staffP); }
    static string bj(Flight* f, const string& id, const string& name, const string& cnic, int seat, int cls, long long fare, const string& status) {
        return "{\"id\":\"" + esc(id) + "\",\"flight\":\"" + esc(f->flightId) + "\",\"route\":\"" + esc(f->origin + " → " + f->destination) +
               "\",\"dep\":\"" + esc(f->departure) + "\",\"name\":\"" + esc(name) + "\",\"cnic\":\"" + maskCnic(cnic) + "\",\"seat\":" + to_string(seat) +
               ",\"cls\":\"" + className(cls) + "\",\"fare\":" + to_string(fare) + ",\"status\":\"" + status + "\"}";
    }
    static string pj(Flight* f, PassengerNode* p) { return bj(f, p->bookingId, p->name, p->cnic, p->seatNumber, p->ticketClass, p->fare, p->boarded ? "Boarded" : (p->checkedIn ? "Checked in" : "Confirmed")); }
    static string wj(Flight* f, QueueNode* q) { return bj(f, q->bookingId, q->name, q->cnic, 0, q->ticketClass, (long long)(f->price * classMultiplier(q->ticketClass)), "Waitlisted"); }
    static string all(const string& owner, const string& cnic) {            // owner "" = no filter
        int n = S()->flights.size(); Flight** L = new Flight*[n > 0 ? n : 1]; S()->flights.toArray(L, n); string o = "["; bool first = true;
        for (int i = 0; i < n; i++) {
            for (PassengerNode* p = L[i]->passengers->getHead(); p; p = p->next)
                if ((owner.empty() || p->owner == owner) && (cnic.empty() || p->cnic == cnic)) { o += (first ? "" : ",") + pj(L[i], p); first = false; }
            for (QueueNode* q = L[i]->waitlist->getFront(); q; q = q->next)
                if ((owner.empty() || q->owner == owner) && (cnic.empty() || q->cnic == cnic)) { o += (first ? "" : ",") + wj(L[i], q); first = false; }
        }
        delete[] L; return o + "]";
    }
    static bool route(const Req& r, const string& p, StaffAccount* u, Res& out) {
        AirlineSystem* s = S(); s->current = u; const string& b = r.body; bool user = u->role == ROLE_USER;
        if (r.method == "GET" && p == "/api/flights") {
            if (!may(u, P_VIEW_FLIGHTS, P_USER_BROWSE)) { out = bad("Not allowed for your role.", 403); return true; }
            int n = 0; Flight** L = s->flightListForScreen(user, n); string o = "[";
            for (int i = 0; i < n; i++) {
                Flight* f = L[i];
                o += string(i ? "," : "") + "{\"id\":\"" + esc(f->flightId) + "\",\"origin\":\"" + esc(f->origin) + "\",\"destination\":\"" + esc(f->destination) +
                     "\",\"dep\":\"" + esc(f->departure) + "\",\"price\":" + to_string((long long)f->price) + ",\"seats\":" + to_string(f->totalSeats) +
                     ",\"free\":" + to_string(AirlineSystem::availableSeats(f)) + ",\"status\":" + to_string(f->status) + ",\"statusName\":\"" + statusName(f->status) +
                     "\",\"waiting\":" + to_string(f->waitlist->size()) + "}";
            }
            delete[] L; out = Res(200, "application/json", o + "]"); return true;
        }
        if (r.method == "GET" && p == "/api/bookings") {
            if (!user) { out = bad("Passengers only.", 403); return true; }
            out = Res(200, "application/json", all(u->username, "")); return true;
        }
        if (r.method == "POST" && p == "/api/search") {
            if (!may(u, P_SEARCH, P_NONE) || user) { out = bad("Not allowed for your role.", 403); return true; }
            string q = Utils::toUpper(Utils::trim(jget(b, "q")));
            bool digits = q.size() == 13; for (size_t i = 0; i < q.size(); i++) if (q[i] < '0' || q[i] > '9') digits = false;
            if (digits) { out = Res(200, "application/json", all("", q)); return true; }
            string fid; Flight* f = s->index.find(q, fid) ? s->flights.search(fid) : nullptr; string o = "[";
            if (f) { PassengerNode* pn = f->passengers->findByBookingId(q); QueueNode* wn = f->waitlist->findByBookingId(q); o += pn ? pj(f, pn) : (wn ? wj(f, wn) : ""); }
            out = Res(200, "application/json", o + "]"); return true;
        }
        if (r.method == "POST" && p == "/api/book") {
            if (!may(u, P_BOOK, P_USER_BOOK)) { out = bad("Not allowed for your role.", 403); return true; }
            Flight* f = s->flights.search(Utils::toUpper(Utils::trim(jget(b, "flight"))));
            string name = Utils::removeCommas(Utils::trim(jget(b, "name"))), cnic = Utils::trim(jget(b, "cnic")); int cls = atoi(jget(b, "cls").c_str());
            bool digits = cnic.size() == 13; for (size_t i = 0; i < cnic.size(); i++) if (cnic[i] < '0' || cnic[i] > '9') digits = false;
            if (!f) { out = bad("Flight not found."); return true; }
            if (!AirlineSystem::openForSale(f)) { out = bad("Bookings for this flight are closed."); return true; }
            if (name.size() < 2) { out = bad("Enter the passenger's name."); return true; }
            if (!digits) { out = bad("CNIC must be exactly 13 digits."); return true; }
            if (cls < 1 || cls > 3) { out = bad("Choose a ticket class."); return true; }
            if (s->hasCnicOnFlight(f, cnic)) { out = bad("This CNIC already has a booking (or is waiting) on this flight."); return true; }
            string owner = user ? u->username : ""; long long fare = (long long)(f->price * classMultiplier(cls));
            if (AirlineSystem::availableSeats(f) > 0) {
                int seat = 0; string id = s->bookConfirmed(f, name, cnic, cls, seat, owner);
                s->logAction("BOOK", id + " " + name + " on " + f->flightId + " seat " + to_string(seat) + " " + className(cls) + " Rs" + to_string(fare) + " CNIC " + maskCnic(cnic));
                s->commit();
                out = Res(200, "application/json", "{\"ok\":true,\"waitlisted\":false,\"id\":\"" + id + "\",\"seat\":" + to_string(seat) + ",\"fare\":" + to_string(fare) + ",\"flight\":\"" + f->flightId + "\"}"); return true;
            }
            if (jget(b, "waitlist") != "1") { out = Res(409, "application/json", err("This flight is full.")); return true; }
            string id = s->bookWaitlisted(f, name, cnic, cls, owner);
            s->logAction("WAITLIST", id + " " + name + " on " + f->flightId + " position " + to_string(f->waitlist->size()) + " CNIC " + maskCnic(cnic));
            s->commit();
            out = Res(200, "application/json", "{\"ok\":true,\"waitlisted\":true,\"id\":\"" + id + "\",\"position\":" + to_string(f->waitlist->size()) + ",\"fare\":" + to_string(fare) + ",\"flight\":\"" + f->flightId + "\"}"); return true;
        }
        if (r.method == "POST" && (p == "/api/cancel" || p == "/api/checkin")) {
            bool cancel = p == "/api/cancel"; string id = Utils::toUpper(Utils::trim(jget(b, "id")));
            if (!(cancel ? may(u, P_CANCEL, P_USER_CANCEL) : may(u, P_CHECKIN, P_USER_CHECKIN))) { out = bad("Not allowed for your role.", 403); return true; }
            if (user && !s->ownedByCurrentUser(id)) { out = bad("No booking with that ID on your account.", 404); return true; }
            string msg, promoted;
            if (cancel) {
                int c = s->cancelBooking(id, promoted);
                if (c == 0) { out = bad("No booking with that ID.", 404); return true; }
                if (c == 2) { out = bad("That passenger has already boarded."); return true; }
                if (c == 3) { out = bad("That flight has already departed."); return true; }
                s->logAction("CANCEL", id + (promoted.empty() ? "" : " (waiting list promoted: " + promoted + ")")); s->commit();
                msg = "Booking " + id + " cancelled." + (promoted.empty() ? "" : " A waiting passenger was confirmed on the freed seat.");
            } else {
                if (!s->checkInPassenger(id, msg)) { out = bad(msg); return true; }
                s->logAction("CHECKIN", id); s->commit();
            }
            out = Res(200, "application/json", "{\"ok\":true,\"message\":\"" + esc(msg) + "\"}"); return true;
        }

        // ---------------- flight management (administrator) ----------------
        #define NEEDR(p) if (!roleCan(u->role, p)) { out = bad("Not allowed for your role.", 403); return true; }
        #define BADR(m) { out = bad(m); return true; }
        #define OKR(body) { out = Res(200, "application/json", body); return true; }
        #define FOUND(k) Flight* f = s->flights.search(Utils::toUpper(Utils::trim(jget(b, k)))); if (!f) BADR("Flight not found.")
        if (r.method == "POST" && p == "/api/flights/add") {
            NEEDR(P_MANAGE_FLIGHTS)
            string id = Utils::toUpper(Utils::trim(jget(b, "id"))); bool badId = id.size() < 3 || id.size() > 10;
            for (size_t i = 0; i < id.size(); i++) { char c = id[i]; if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-')) badId = true; }
            if (badId) BADR("Flight ID must be 3-10 characters: letters, digits and '-' only.")
            if (s->flights.search(id)) BADR("That flight ID already exists.")
            string from = Utils::normalizeCity(Utils::removeCommas(Utils::trim(jget(b, "origin")))), to = Utils::normalizeCity(Utils::removeCommas(Utils::trim(jget(b, "destination")))), dep = Utils::trim(jget(b, "dep"));
            double price = atof(jget(b, "price").c_str()); int seats = atoi(jget(b, "seats").c_str());
            if (from.empty() || to.empty()) BADR("Enter the origin and destination cities.")
            if (from == to) BADR("Origin and destination must be different.")
            if (!Utils::isValidTime(dep)) BADR("Use 24-hour departure time as HH:MM.")
            if (price <= 0) BADR("Price must be a positive number.")
            if (seats < 1 || seats > 500) BADR("Seats must be a whole number from 1 to 500.")
            s->addFlight(id, from, to, price, seats, dep);
            s->logAction("FLIGHT_ADD", id + " " + from + "-" + to + " " + dep + " Rs" + to_string((long long)price) + " seats " + to_string(seats)); s->commit();
            OKR("{\"ok\":true,\"message\":\"Flight " + id + " added (" + esc(from + " → " + to) + ", departs " + dep + ").\"}")
        }
        if (r.method == "POST" && p == "/api/flights/edit") {
            NEEDR(P_MANAGE_FLIGHTS) FOUND("id")
            if (f->status != FS_SCHEDULED) BADR("Only scheduled flights can be edited.")
            double price = jget(b, "price").empty() ? f->price : atof(jget(b, "price").c_str()); int seats = jget(b, "seats").empty() ? f->totalSeats : atoi(jget(b, "seats").c_str());
            string dep = jget(b, "dep").empty() ? f->departure : Utils::trim(jget(b, "dep"));
            if (price <= 0) BADR("Price must be a positive number.")
            if (seats < 1 || seats > 500) BADR("Seats must be a whole number from 1 to 500.")
            if (!Utils::isValidTime(dep)) BADR("Use 24-hour departure time as HH:MM.")
            string id = f->flightId, before = "Rs" + to_string((long long)f->price) + " seats " + to_string(f->totalSeats) + " dep " + f->departure, e; int promoted = 0;
            if (!s->editFlight(f, price, seats, dep, e, promoted)) BADR(e)
            s->logAction("FLIGHT_EDIT", id + ": " + before + " -> Rs" + to_string((long long)price) + " seats " + to_string(seats) + " dep " + dep); s->commit();
            OKR("{\"ok\":true,\"message\":\"Flight " + id + " updated." + (promoted ? " " + to_string(promoted) + " waiting passenger(s) were confirmed on the new seats." : "") + "\"}")
        }
        if (r.method == "POST" && p == "/api/flights/remove") {
            NEEDR(P_MANAGE_FLIGHTS) FOUND("id")
            string id = f->flightId; int booked = f->passengers->size() + f->waitlist->size();
            if (booked > 0 && Utils::toUpper(Utils::trim(jget(b, "confirm"))) != id) BADR("Type the flight ID to confirm. " + to_string(booked) + " booking record(s) would be deleted.")
            int dropped = s->removeFlight(id); s->logAction("FLIGHT_REMOVE", id + ", " + to_string(dropped) + " booking(s) deleted"); s->commit();
            OKR("{\"ok\":true,\"message\":\"Flight " + id + " removed (" + to_string(dropped) + " booking(s) deleted).\"}")
        }
        // ---------------- seat change, undo ----------------
        if (r.method == "POST" && p == "/api/seat") {
            NEEDR(P_SEAT_CHANGE) string id = Utils::toUpper(Utils::trim(jget(b, "id"))), msg;
            if (!s->changeSeat(id, atoi(jget(b, "seat").c_str()), msg)) BADR(msg)
            s->logAction("SEAT_CHANGE", id + ": " + msg); s->commit(); OKR("{\"ok\":true,\"message\":\"" + esc(msg) + "\"}")
        }
        if (r.method == "POST" && p == "/api/undo") {
            NEEDR(P_UNDO) string bid, fid, msg = "Nothing to undo.";
            while (s->undo.pop(bid, fid)) {
                string d; if (!s->index.find(bid, d)) continue;
                string promoted; int c = s->cancelBooking(bid, promoted);
                if (c == 2) msg = "Cannot undo " + bid + ": passenger already boarded.";
                else if (c == 3) msg = "Cannot undo " + bid + ": the flight has departed.";
                else if (c == 1) { s->logAction("UNDO", bid + " on " + fid + " reversed"); s->commit(); msg = "Booking " + bid + " on " + fid + " was undone."; }
                break;
            }
            OKR("{\"ok\":true,\"message\":\"" + esc(msg) + "\"}")
        }
        // ---------------- gate operations ----------------
        if (r.method == "POST" && p == "/api/board") {
            NEEDR(P_BOARD) FOUND("id")
            if (f->status == FS_DEPARTED) BADR("Flight " + f->flightId + " has already departed.")
            int ready = 0, notReady = 0;
            for (PassengerNode* q = f->passengers->getHead(); q; q = q->next) { if (q->boarded) continue; if (q->checkedIn) ready++; else notReady++; }
            if (ready == 0) BADR("No checked-in passengers are waiting to board " + f->flightId + "." + (notReady ? " (" + to_string(notReady) + " booked passenger(s) have not checked in yet.)" : ""))
            if (f->status == FS_SCHEDULED) { f->status = FS_BOARDING; s->logAction("BOARDING_OPEN", f->flightId + " sales closed"); }
            BoardingHeap heap(ready);
            for (PassengerNode* q = f->passengers->getHead(); q; q = q->next) if (q->checkedIn && !q->boarded) heap.insert(q);
            string o = "["; int pos = 1;
            while (!heap.isEmpty()) {
                PassengerNode* q = heap.extractMax(); q->boarded = true; int at = pos++;
                o += string(at > 1 ? "," : "") + "{\"pos\":" + to_string(at) + ",\"name\":\"" + esc(q->name) + "\",\"cls\":\"" + className(q->ticketClass) + "\",\"seat\":" + to_string(q->seatNumber) + ",\"id\":\"" + q->bookingId + "\"}";
            }
            s->logAction("BOARD", f->flightId + ": " + to_string(ready) + " passenger(s) boarded, " + to_string(notReady) + " not checked in"); s->commit();
            OKR("{\"ok\":true,\"order\":" + o + "],\"notReady\":" + to_string(notReady) + "}")
        }
        if (r.method == "POST" && p == "/api/depart") {
            NEEDR(P_BOARD) FOUND("id")
            if (f->status == FS_DEPARTED) BADR("Flight " + f->flightId + " has already departed.")
            if (f->status == FS_SCHEDULED) BADR("Boarding has not started. Board the checked-in passengers first.")
            int bd = 0, ns = 0, cl = 0; string id = f->flightId; s->departFlight(f, bd, ns, cl);
            s->logAction("DEPART", id + ": boarded " + to_string(bd) + ", no-shows " + to_string(ns) + ", waiting list released " + to_string(cl)); s->commit();
            OKR("{\"ok\":true,\"message\":\"Flight " + id + " departed with " + to_string(bd) + " passenger(s). No-shows: " + to_string(ns) + ". Waiting list released: " + to_string(cl) + ".\"}")
        }
        // ---------------- search ----------------
        if (r.method == "POST" && p == "/api/lookup") {
            string type = jget(b, "type");
            if (type == "flight") {
                if (user) { out = bad("Not allowed for your role.", 403); return true; } NEEDR(P_SEARCH) FOUND("q")
                string rows = "["; bool first = true;
                for (PassengerNode* q = f->passengers->getHead(); q; q = q->next) { rows += (first ? "" : ",") + pj(f, q); first = false; }
                for (QueueNode* q = f->waitlist->getFront(); q; q = q->next) { rows += (first ? "" : ",") + wj(f, q); first = false; }
                OKR("{\"flight\":{\"id\":\"" + f->flightId + "\",\"route\":\"" + esc(f->origin + " → " + f->destination) + "\",\"dep\":\"" + f->departure + "\",\"status\":" + to_string(f->status) + ",\"statusName\":\"" + statusName(f->status) +
                    "\",\"seats\":" + to_string(f->totalSeats) + ",\"free\":" + to_string(AirlineSystem::availableSeats(f)) + ",\"confirmed\":" + to_string(f->passengers->size()) + ",\"waiting\":" + to_string(f->waitlist->size()) + "},\"rows\":" + rows + "]}")
            }
            if (type == "between") {
                if (!may(u, P_SEARCH, P_USER_BROWSE)) { out = bad("Not allowed for your role.", 403); return true; }
                string from = Utils::normalizeCity(jget(b, "from")), to = Utils::normalizeCity(jget(b, "to")); int n = 0; Flight** L = s->flightListForScreen(user, n); string o = "["; bool first = true;
                for (int i = 0; i < n; i++) if (L[i]->origin == from && L[i]->destination == to) {
                    Flight* f = L[i]; o += string(first ? "" : ",") + "{\"id\":\"" + f->flightId + "\",\"origin\":\"" + esc(f->origin) + "\",\"destination\":\"" + esc(f->destination) + "\",\"dep\":\"" + f->departure + "\",\"price\":" + to_string((long long)f->price) +
                        ",\"seats\":" + to_string(f->totalSeats) + ",\"free\":" + to_string(AirlineSystem::availableSeats(f)) + ",\"status\":" + to_string(f->status) + ",\"statusName\":\"" + statusName(f->status) + "\",\"waiting\":" + to_string(f->waitlist->size()) + "}"; first = false;
                }
                delete[] L; OKR("{\"from\":\"" + esc(from) + "\",\"to\":\"" + esc(to) + "\",\"flights\":" + o + "]}")
            }
            BADR("Unknown search type.")
        }
        // ---------------- routes ----------------
        if (r.method == "POST" && p == "/api/network") {
            NEEDR(P_NONE) if (!may(u, P_ROUTES, P_USER_ROUTES)) { out = bad("Not allowed for your role.", 403); return true; }
            if (s->graph.getCityCount() == 0) BADR("No flights are open for sale, so there are no routes.")
            Cap c; s->graph.printNetwork(); string t = c.o.str(); OKR("{\"text\":\"" + esc(t) + "\"}")
        }
        if (r.method == "POST" && p == "/api/route") {
            if (!may(u, P_ROUTES, P_USER_ROUTES)) { out = bad("Not allowed for your role.", 403); return true; }
            string from = Utils::normalizeCity(jget(b, "from")), to = Utils::normalizeCity(jget(b, "to"));
            if (!s->graph.hasCity(from)) BADR("'" + from + "' has no flights open for sale.")
            if (!s->graph.hasCity(to)) BADR("'" + to + "' has no flights open for sale.")
            if (from == to) BADR("Origin and destination are the same.")
            if (!s->graph.isReachable(from, to)) BADR("No route exists from " + from + " to " + to + " (flights are one-way; full or closed flights are not used).")
            string path[MAX_CITIES + 1], ids[MAX_CITIES + 1]; int hops = 0; long long total = 0;
            if (!s->graph.cheapestRoute(from, to, path, ids, hops, total)) BADR("No route found.")
            string pj2 = "[", ij = "["; for (int i = 0; i <= hops; i++) pj2 += string(i ? "," : "") + "\"" + esc(path[i]) + "\""; for (int i = 0; i < hops; i++) ij += string(i ? "," : "") + "\"" + esc(ids[i]) + "\"";
            OKR("{\"hops\":" + to_string(hops) + ",\"total\":" + to_string(total) + ",\"path\":" + pj2 + "],\"ids\":" + ij + "]}")
        }
        if (r.method == "POST" && p == "/api/mst") {
            if (user || !roleCan(u->role, P_ROUTES)) { out = bad("Not allowed for your role.", 403); return true; }
            string start = Utils::normalizeCity(jget(b, "start"));
            if (!s->graph.hasCity(start)) BADR("'" + start + "' has no flights open for sale.")
            string a[MAX_CITIES], c2[MAX_CITIES], ids[MAX_CITIES]; long long cost[MAX_CITIES]; int edges = 0, reached = 0; long long total = 0;
            if (!s->graph.minimumSpanningTree(start, a, c2, cost, ids, edges, total, reached)) BADR("Could not build the spanning tree.")
            string o = "["; for (int i = 0; i < edges; i++) o += string(i ? "," : "") + "{\"a\":\"" + esc(a[i]) + "\",\"b\":\"" + esc(c2[i]) + "\",\"cost\":" + to_string(cost[i]) + ",\"id\":\"" + esc(ids[i]) + "\"}";
            OKR("{\"edges\":" + o + "],\"total\":" + to_string(total) + ",\"reached\":" + to_string(reached) + ",\"cities\":" + to_string(s->graph.getCityCount()) + ",\"start\":\"" + esc(start) + "\"}")
        }
        // ---------------- reports ----------------
        if (r.method == "POST" && p == "/api/report") {
            string kind = jget(b, "kind"); NEEDR(P_MANIFEST) ostringstream t;
            if (kind == "revenue") { NEEDR(P_REVENUE) s->writeRevenue(t); }
            else if (kind == "occupancy") s->writeOccupancy(t);
            else if (kind == "manifest") { FOUND("id") s->writeManifest(t, f); }
            else BADR("Unknown report.")
            s->logAction("REPORT", kind); OKR("{\"text\":\"" + esc(t.str()) + "\"}")
        }
        return false;
    }
};
#define staff WebApi::st()
#define AUD WebApi::au()
static void log(const string& who, const string& act, const string& d) { AUD.record(who, act, d); }

static StaffAccount* sessionUser(const Req& r) {
    size_t p = r.cookie.find("sid=");
    if (p == string::npos) return nullptr;
    string tok = r.cookie.substr(p + 4, 32);
    map<string, string>::iterator it = sessions.find(tok);
    return it == sessions.end() ? nullptr : staff.find(it->second);
}
static Res startSession(StaffAccount* a) {
    string tok = StaffRegistry::makeSalt() + StaffRegistry::makeSalt();
    sessions[tok] = a->username;
    Res r(200, "application/json", "{\"ok\":true}");
    r.cookie = "sid=" + tok + "; Path=/; HttpOnly; SameSite=Strict";
    return r;
}
static string me(StaffAccount* a) {
    return "{\"username\":\"" + esc(a->username) + "\",\"role\":" + to_string(a->role) + ",\"roleName\":\"" +
           roleName(a->role) + "\",\"mustChange\":" + (a->mustChange ? "true" : "false") + "}";
}

static Res handle(const Req& r) {
    long long now = Utils::nowSeconds();
    StaffAccount* cur = sessionUser(r);
    string p = r.path;

    if (r.method == "GET" && (p == "/" || p == "/index.html")) return Res(200, "text/html; charset=utf-8", slurp("web/index.html"));
    if (r.method == "GET" && p == "/style.css") return Res(200, "text/css", slurp("web/style.css"));
    if (r.method == "GET" && p == "/app.js") return Res(200, "application/javascript", slurp("web/app.js"));

    if (r.method == "GET" && p == "/api/state")
        return Res(200, "application/json", string("{\"setup\":") + (staff.size() == 0 ? "true" : "false") +
                   ",\"user\":" + (cur ? me(cur) : "null") + "}");

    if (r.method == "POST" && p == "/api/setup") {
        if (staff.size() != 0) return Res(403, "application/json", err("Setup is already complete."));
        string u = Utils::toLower(jget(r.body, "username")), pw = jget(r.body, "password"), pr;
        if (!Utils::isValidUsername(u)) return Res(400, "application/json", err("User ID must be 3-20 characters: a-z, 0-9, _"));
        if (!Utils::passwordStrongEnough(pw, pr)) return Res(400, "application/json", err(pr));
        staff.add(u, ROLE_ADMIN, pw, false); staff.save(staffPath);
        log(u, "FIRST_RUN", "administrator account created");
        return startSession(staff.find(u));
    }
    if (r.method == "POST" && p == "/api/login") {
        string u = jget(r.body, "username"), pw = jget(r.body, "password");
        StaffAccount* a = nullptr; int mins = 0;
        AuthResult res = staff.authenticate(u, pw, now, a, mins);
        string who = Utils::toLower(u), msg;
        if (res == AUTH_OK) { log(who, "LOGIN", "role=" + roleName(a->role)); staff.save(staffPath); return startSession(a); }
        if (res == AUTH_LOCKED) { log(who, "LOGIN_BLOCKED", "account is locked"); msg = "This account is locked. Try again in about " + to_string(mins) + " minute(s) or ask an administrator."; }
        else if (res == AUTH_JUST_LOCKED) { log(who, "LOCKOUT", "too many wrong passwords"); msg = "Too many wrong passwords. Account locked for " + to_string(mins) + " minutes."; }
        else if (res == AUTH_DISABLED) { log(who, "LOGIN_BLOCKED", "account is disabled"); msg = "This account has been disabled. Contact an administrator."; }
        else { log(who, "LOGIN_FAILED", "wrong ID or password"); msg = "Invalid user ID or password."; }
        staff.save(staffPath);
        return Res(401, "application/json", err(msg));
    }
    if (r.method == "POST" && p == "/api/register") {
        string u = Utils::toLower(jget(r.body, "username")), pw = jget(r.body, "password"), pr;
        if (!Utils::isValidUsername(u)) return Res(400, "application/json", err("User ID must be 3-20 characters: a-z, 0-9, _"));
        if (staff.find(u)) return Res(400, "application/json", err("That user ID is already taken."));
        if (!Utils::passwordStrongEnough(pw, pr)) return Res(400, "application/json", err(pr));
        staff.add(u, ROLE_USER, pw, false); staff.save(staffPath);
        log(u, "REGISTER", "passenger account created");
        return startSession(staff.find(u));
    }
    if (r.method == "POST" && p == "/api/logout") {
        size_t s = r.cookie.find("sid=");
        if (s != string::npos) sessions.erase(r.cookie.substr(s + 4, 32));
        if (cur) log(cur->username, "LOGOUT", "");
        Res o(200, "application/json", "{\"ok\":true}"); o.cookie = "sid=; Path=/; Max-Age=0"; return o;
    }
    if (!cur) return Res(401, "application/json", err("Please sign in."));

    if (r.method == "POST" && p == "/api/password") {
        string np = jget(r.body, "password"), pr;
        if (!cur->mustChange && !staff.passwordMatches(cur, jget(r.body, "current"))) return Res(400, "application/json", err("Your current password is wrong."));
        if (!Utils::passwordStrongEnough(np, pr)) return Res(400, "application/json", err(pr));
        if (staff.passwordMatches(cur, np)) return Res(400, "application/json", err("The new password must be different from the old one."));
        staff.setPassword(cur, np, false); staff.save(staffPath);
        log(cur->username, "PASSWORD_CHANGE", "password changed");
        return Res(200, "application/json", "{\"ok\":true}");
    }
    if (cur->mustChange) return Res(403, "application/json", err("Change your temporary password first."));
    { Res w; if (WebApi::route(r, p, cur, w)) return w; }
    if (cur->role != ROLE_ADMIN) return Res(403, "application/json", err("Not allowed for your role."));

    if (r.method == "GET" && p == "/api/accounts") {
        int n = staff.size(); StaffAccount** l = new StaffAccount*[n > 0 ? n : 1]; staff.toArray(l, n);
        string o = "[";
        for (int i = 0; i < n; i++)
            o += string(i ? "," : "") + "{\"username\":\"" + esc(l[i]->username) + "\",\"role\":" + to_string(l[i]->role) +
                 ",\"roleName\":\"" + roleName(l[i]->role) + "\",\"status\":\"" + statusOf(l[i], now) + "\",\"active\":" +
                 (l[i]->active ? "true" : "false") + ",\"self\":" + (l[i] == cur ? "true" : "false") + "}";
        delete[] l;
        return Res(200, "application/json", o + "]");
    }
    if (r.method == "POST" && p == "/api/accounts") {                 // staff only: agent, gate, admin
        string u = Utils::toLower(jget(r.body, "username")), pw = jget(r.body, "password"), pr;
        int role = atoi(jget(r.body, "role").c_str());
        if (role < ROLE_AGENT || role > ROLE_ADMIN) return Res(400, "application/json", err("Choose a role."));
        if (!Utils::isValidUsername(u)) return Res(400, "application/json", err("User ID must be 3-20 characters: a-z, 0-9, _"));
        if (staff.find(u)) return Res(400, "application/json", err("That user ID already exists."));
        if (!Utils::passwordStrongEnough(pw, pr)) return Res(400, "application/json", err(pr));
        staff.add(u, role, pw, true); staff.save(staffPath);
        log(cur->username, "STAFF_ADD", u + " as " + roleName(role));
        return Res(200, "application/json", "{\"ok\":true}");
    }
    if (r.method == "POST" && p == "/api/accounts/action") {
        StaffAccount* a = staff.find(jget(r.body, "username")); string act = jget(r.body, "action"), pr;
        if (!a) return Res(404, "application/json", err("No such account."));
        if (act == "unlock") { staff.unlock(a); log(cur->username, "UNLOCK", a->username); }
        else if (act == "toggle") {
            if (a == cur) return Res(400, "application/json", err("You cannot disable your own account."));
            if (a->active && a->role == ROLE_ADMIN && staff.activeAdmins() <= 1) return Res(400, "application/json", err("That is the last active administrator."));
            a->active = !a->active; log(cur->username, a->active ? "STAFF_ENABLE" : "STAFF_DISABLE", a->username);
        } else if (act == "reset") {
            if (a->role == ROLE_USER) return Res(400, "application/json", err("A passenger's password belongs to the passenger."));
            string pw = jget(r.body, "password");
            if (!Utils::passwordStrongEnough(pw, pr)) return Res(400, "application/json", err(pr));
            staff.setPassword(a, pw, true); staff.unlock(a); log(cur->username, "PASSWORD_RESET", a->username);
        } else return Res(400, "application/json", err("Unknown action."));
        staff.save(staffPath);
        return Res(200, "application/json", "{\"ok\":true}");
    }
    if (r.method == "GET" && p == "/api/audit") {
        string lines[100]; int n = AUD.readLast(100, lines, 100); string o = "[";
        for (int i = n - 1; i >= 0; i--) o += string(i < n - 1 ? "," : "") + "\"" + esc(lines[i]) + "\"";
        return Res(200, "application/json", o + "]");
    }
    return Res(404, "application/json", err("Not found."));
}

int main(int argc, char* argv[]) {
    if (argc > 1) dataDir = argv[1];
    staffPath = dataDir + "/staff.txt";
    AirlineSystem sys(dataDir); WebApi::S() = &sys; WebApi::boot(sys);
#ifdef _WIN32
    WSADATA w; WSAStartup(MAKEWORD(2, 2), &w);
#endif
    sock_t srv = socket(AF_INET, SOCK_STREAM, 0);
    int yes = 1; setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, (const char*)&yes, sizeof yes);
    sockaddr_in addr; addr.sin_family = AF_INET; addr.sin_port = htons(8080); addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (bind(srv, (sockaddr*)&addr, sizeof addr) != 0 || listen(srv, 16) != 0) { cerr << "Cannot listen on port 8080 (is another copy running?)\n"; return 1; }
    cout << "Airline web server running. Open  http://localhost:8080  in your browser. Ctrl+C to stop.\n";
    while (true) {
        sock_t c = accept(srv, nullptr, nullptr);
        if (c == (sock_t)-1) continue;
        string raw; char buf[4096]; size_t hdrEnd = string::npos;
        while (hdrEnd == string::npos) {
            int n = recv(c, buf, sizeof buf, 0); if (n <= 0) break;
            raw.append(buf, n); hdrEnd = raw.find("\r\n\r\n");
        }
        if (hdrEnd == string::npos) { CLOSESOCK(c); continue; }
        Req q; istringstream first(raw.substr(0, raw.find("\r\n"))); first >> q.method >> q.path;
        size_t qm = q.path.find('?'); if (qm != string::npos) q.path.erase(qm);
        string head = Utils::toLower(raw.substr(0, hdrEnd)); size_t len = 0;
        size_t cl = head.find("content-length:"); if (cl != string::npos) len = (size_t)atoi(head.c_str() + cl + 15);
        size_t ck = head.find("cookie:"); if (ck != string::npos) { size_t e = raw.find("\r\n", ck); q.cookie = raw.substr(ck + 7, e - ck - 7); }
        if (len > 65536) len = 65536;
        while (raw.size() < hdrEnd + 4 + len) { int n = recv(c, buf, sizeof buf, 0); if (n <= 0) break; raw.append(buf, n); }
        q.body = raw.substr(hdrEnd + 4);
        Res s = handle(q);
        const char* st = s.code == 200 ? "200 OK" : s.code == 400 ? "400 Bad Request" : s.code == 401 ? "401 Unauthorized" : s.code == 403 ? "403 Forbidden" : s.code == 409 ? "409 Conflict" : "404 Not Found";
        string out = string("HTTP/1.1 ") + st + "\r\nContent-Type: " + s.type + "\r\nContent-Length: " + to_string(s.body.size()) +
                     "\r\nCache-Control: no-store\r\nConnection: close\r\n" + (s.cookie.empty() ? "" : "Set-Cookie: " + s.cookie + "\r\n") + "\r\n" + s.body;
        send(c, out.data(), (int)out.size(), 0);
        CLOSESOCK(c);
    }
}
