#include "FileManager.h"
#include "PassengerList.h"
#include "Waitlist.h"
#include "Utils.h"
#include <fstream>
#include <cstdlib>
using namespace std;

// Splits a line at commas into parts[]. Returns how many parts were found.
int FileManager::splitLine(const string& line, string parts[], int maxParts) {
    int count = 0;
    string current = "";
    for (int i = 0; i < (int)line.length(); i++) {
        char c = line[i];
        if (c == ',') {
            if (count < maxParts) parts[count++] = current;
            current = "";
        } else if (c != '\r') {
            current += c;
        }
    }
    if (count < maxParts) parts[count++] = current;
    return count;
}

static int bookingNumber(const string& id) {      // "B012" -> 12
    if (id.length() < 2 || id[0] != 'B') return 0;
    return atoi(id.substr(1).c_str());
}

// ---------- flights ----------
int FileManager::loadFlights(const string& filename, FlightTree& tree, int& skipped) {
    ifstream in(filename.c_str());
    if (!in) return -1;

    string line;
    string parts[7];
    int loaded = 0;
    while (getline(in, line)) {
        if (line.empty() || line[0] == '#' || line[0] == '\r') continue;
        int n = splitLine(line, parts, 7);
        if (n != 5 && n != 7) { skipped++; continue; }

        double price = atof(parts[3].c_str());
        int seats = atoi(parts[4].c_str());
        if (parts[0].empty() || parts[1].empty() || parts[2].empty() || price <= 0 || seats <= 0) {
            skipped++;
            continue;
        }
        Flight f(parts[0], parts[1], parts[2], price, seats);
        if (n == 7) {
            if (Utils::isValidTime(parts[5])) f.departure = parts[5];
            int st = atoi(parts[6].c_str());
            if (st >= FS_SCHEDULED && st <= FS_DEPARTED) f.status = st;
        }
        if (tree.insert(f)) loaded++;
        else skipped++;                                  // duplicate flight ID
    }
    return loaded;
}

bool FileManager::saveFlights(const string& filename, const FlightTree& tree) {
    string tmp = filename + ".tmp";
    ofstream out(tmp.c_str());
    if (!out) return false;
    out << "# flightId,origin,destination,price,seats,departure,status\n";
    int n = tree.size();
    if (n > 0) {
        Flight** list = new Flight*[n];
        tree.toArray(list, n);
        for (int i = 0; i < n; i++) {
            out << list[i]->flightId << "," << list[i]->origin << ","
                << list[i]->destination << "," << (long long)list[i]->price << ","
                << list[i]->totalSeats << "," << list[i]->departure << ","
                << list[i]->status << "\n";
        }
        delete[] list;
    }
    out.flush();
    if (!out) return false;
    out.close();
    return Utils::commitFile(tmp, filename);
}

// ---------- passengers ----------
int FileManager::loadPassengers(const string& filename, FlightTree& tree, PassengerHash& index,
                                int& maxBookingNum, int& maxCheckInOrder, int& skipped) {
    ifstream in(filename.c_str());
    if (!in) return -1;

    string line;
    string p[12];
    int loaded = 0;
    while (getline(in, line)) {
        if (line.empty() || line[0] == '#' || line[0] == '\r') continue;
        int n = splitLine(line, p, 12);

        bool confirmed = ((n >= 10 && n <= 12) && p[0] == "C");
        bool waiting = ((n == 6 || n == 7) && p[0] == "W");
        if (!confirmed && !waiting) { skipped++; continue; }

        Flight* f = tree.search(p[1]);
        if (!f || !f->passengers || !f->waitlist) { skipped++; continue; }     // unknown flight
        int cls = atoi(p[5].c_str());
        if (cls < ECONOMY || cls > FIRST_CLASS || p[2].empty()) { skipped++; continue; }

        if (confirmed) {
            int seat = atoi(p[6].c_str());
            if (seat < 1 || seat > f->totalSeats) { skipped++; continue; }
            if (f->passengers->size() >= f->totalSeats) { skipped++; continue; }
            // make sure this seat is not already taken
            bool taken = false;
            for (PassengerNode* c = f->passengers->getHead(); c; c = c->next)
                if (c->seatNumber == seat) taken = true;
            if (taken) { skipped++; continue; }
            if (!index.insert(p[2], p[1])) { skipped++; continue; }            // duplicate booking ID

            long long fare = (n >= 11) ? atoll(p[10].c_str())
                                       : (long long)(f->price * classMultiplier(cls));
            PassengerNode* node = f->passengers->add(p[2], p[3], p[4], cls, seat, fare);
            if (n == 12) node->owner = p[11];
            node->checkedIn = (p[7] == "1");
            node->boarded = (p[8] == "1");
            node->checkInOrder = atoi(p[9].c_str());
            if (node->checkInOrder > maxCheckInOrder) maxCheckInOrder = node->checkInOrder;
        } else {
            if (!index.insert(p[2], p[1])) { skipped++; continue; }
            f->waitlist->enqueue(p[2], p[3], p[4], cls, n == 7 ? p[6] : string());
        }
        int num = bookingNumber(p[2]);
        if (num > maxBookingNum) maxBookingNum = num;
        loaded++;
    }
    return loaded;
}

bool FileManager::savePassengers(const string& filename, const FlightTree& tree) {
    string tmp = filename + ".tmp";
    ofstream out(tmp.c_str());
    if (!out) return false;
    out << "# C,flightId,bookingId,name,cnic,class,seat,checkedIn,boarded,checkInOrder,fare,owner\n";
    out << "# W,flightId,bookingId,name,cnic,class,owner   (waiting list, front first)\n";

    int n = tree.size();
    if (n > 0) {
        Flight** list = new Flight*[n];
        tree.toArray(list, n);
        for (int i = 0; i < n; i++) {
            Flight* f = list[i];
            if (f->passengers) {
                for (PassengerNode* c = f->passengers->getHead(); c; c = c->next)
                    out << "C," << f->flightId << "," << c->bookingId << "," << c->name << ","
                        << c->cnic << "," << c->ticketClass << "," << c->seatNumber << ","
                        << (c->checkedIn ? 1 : 0) << "," << (c->boarded ? 1 : 0) << ","
                        << c->checkInOrder << "," << c->fare << "," << c->owner << "\n";
            }
            if (f->waitlist) {
                for (QueueNode* w = f->waitlist->getFront(); w; w = w->next)
                    out << "W," << f->flightId << "," << w->bookingId << "," << w->name << ","
                        << w->cnic << "," << w->ticketClass << "," << w->owner << "\n";
            }
        }
        delete[] list;
    }
    out.flush();
    if (!out) return false;
    out.close();
    return Utils::commitFile(tmp, filename);
}

bool FileManager::loadMeta(const string& filename, int& nextBooking, int& nextCheckIn) {
    ifstream in(filename.c_str());
    if (!in) return false;
    string line;
    while (getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        string p[2];
        if (splitLine(line, p, 2) != 2) return false;
        nextBooking = atoi(p[0].c_str());
        nextCheckIn = atoi(p[1].c_str());
        return true;
    }
    return false;
}

bool FileManager::saveMeta(const string& filename, int nextBooking, int nextCheckIn) {
    string tmp = filename + ".tmp";
    {
        ofstream out(tmp.c_str());
        if (!out) return false;
        out << "# nextBookingNumber,nextCheckInOrder\n" << nextBooking << "," << nextCheckIn << "\n";
        out.flush();
        if (!out) return false;
    }
    return Utils::commitFile(tmp, filename);
}
