#include "AirlineSystem.h"
#include "PassengerList.h"
#include "Waitlist.h"
#include "Utils.h"
#include <iostream>
#include <iomanip>
#include <fstream>
using namespace std;
using namespace Utils;

static string timeOf(const Flight* f) { return f->departure.empty() ? string("--:--") : f->departure; }

// ---------------------------------------------------------------- writers (screen or file)
void AirlineSystem::writeManifest(ostream& out, Flight* f) const {
    int n = f->passengers->size();
    PassengerNode** arr = new PassengerNode*[n > 0 ? n : 1];
    int k = 0;
    for (PassengerNode* p = f->passengers->getHead(); p; p = p->next) arr[k++] = p;
    for (int i = 1; i < k; i++) {                       // insertion sort by seat number
        PassengerNode* key = arr[i];
        int j = i - 1;
        while (j >= 0 && arr[j]->seatNumber > key->seatNumber) { arr[j + 1] = arr[j]; j--; }
        arr[j + 1] = key;
    }

    int checkedIn = 0, boarded = 0;
    for (int i = 0; i < k; i++) { if (arr[i]->boarded) boarded++; else if (arr[i]->checkedIn) checkedIn++; }

    out << "FLIGHT MANIFEST  " << f->flightId << "   " << f->origin << " -> " << f->destination
        << "   departs " << timeOf(f) << "   [" << statusName(f->status) << "]\n"
        << "Generated " << timestamp() << (current ? " by " + current->username : string("")) << "\n"
        << string(78, '=') << "\n";
    if (k == 0) out << "  (no confirmed passengers)\n";
    else {
        out << left << setw(6) << "Seat" << setw(9) << "Booking" << setw(22) << "Name" << setw(15) << "CNIC"
            << setw(13) << "Class" << "Status\n" << string(78, '-') << "\n";
        for (int i = 0; i < k; i++) {
            PassengerNode* p = arr[i];
            out << left << setw(6) << p->seatNumber << setw(9) << p->bookingId << setw(22) << p->name
                << setw(15) << maskCnic(p->cnic) << setw(13) << className(p->ticketClass)
                << (p->boarded ? "Boarded" : p->checkedIn ? "Checked in" : (f->status == FS_DEPARTED ? "No-show" : "Booked")) << "\n";
        }
    }
    out << string(78, '-') << "\n"
        << "Confirmed " << k << " / " << f->totalSeats << " seats | boarded " << boarded
        << " | checked in, not yet boarded " << checkedIn << " | waiting list " << f->waitlist->size() << "\n";
    if (f->waitlist->size() > 0) {
        out << "Waiting list (front first):\n";
        int pos = 1;
        for (QueueNode* w = f->waitlist->getFront(); w; w = w->next, pos++)
            out << "  #" << pos << " " << w->bookingId << " " << w->name << " (" << className(w->ticketClass) << ")\n";
    }
    delete[] arr;
}

void AirlineSystem::writeOccupancy(ostream& out) const {
    int n = flights.size();
    out << "FLIGHT OCCUPANCY   generated " << timestamp() << "\n" << string(86, '=') << "\n";
    if (n == 0) { out << "  No flights.\n"; return; }
    Flight** list = new Flight*[n];
    flights.toArray(list, n);
    out << left << setw(9) << "Flight" << setw(23) << "Route" << setw(7) << "Dep" << setw(11) << "Status"
        << setw(7) << "Seats" << setw(8) << "Booked" << setw(8) << "Boarded" << setw(6) << "Wait" << "Load\n"
        << string(86, '-') << "\n";
    long long seats = 0, booked = 0, boarded = 0, waiting = 0;
    for (int i = 0; i < n; i++) {
        Flight* f = list[i];
        int b = f->passengers->size(), bd = 0;
        for (PassengerNode* p = f->passengers->getHead(); p; p = p->next) if (p->boarded) bd++;
        int load = f->totalSeats > 0 ? (b * 100) / f->totalSeats : 0;
        out << left << setw(9) << f->flightId << setw(23) << (f->origin + " -> " + f->destination)
            << setw(7) << timeOf(f) << setw(11) << statusName(f->status) << setw(7) << f->totalSeats
            << setw(8) << b << setw(8) << bd << setw(6) << f->waitlist->size() << load << "%\n";
        seats += f->totalSeats; booked += b; boarded += bd; waiting += f->waitlist->size();
    }
    out << string(86, '-') << "\n" << left << setw(39) << "TOTAL" << setw(11) << "" << setw(7) << seats
        << setw(8) << booked << setw(8) << boarded << setw(6) << waiting
        << (seats > 0 ? (booked * 100) / seats : 0) << "%\n";
    delete[] list;
}

void AirlineSystem::writeRevenue(ostream& out) const {
    int n = flights.size();
    out << "REVENUE REPORT   generated " << timestamp() << "\n"
        << "Counts confirmed bookings only (waiting-list entries have not paid yet).\n" << string(70, '=') << "\n";
    if (n == 0) { out << "  No flights.\n"; return; }
    Flight** list = new Flight*[n];
    flights.toArray(list, n);
    out << left << setw(9) << "Flight" << setw(23) << "Route" << setw(11) << "Status" << setw(8) << "Booked"
        << "Revenue (Rs)\n" << string(70, '-') << "\n";
    long long total = 0, byClass[4] = {0, 0, 0, 0}, countByClass[4] = {0, 0, 0, 0}, tickets = 0;
    for (int i = 0; i < n; i++) {
        Flight* f = list[i];
        long long rev = 0;
        for (PassengerNode* p = f->passengers->getHead(); p; p = p->next) {
            rev += p->fare;
            byClass[p->ticketClass] += p->fare;
            countByClass[p->ticketClass]++;
            tickets++;
        }
        total += rev;
        out << left << setw(9) << f->flightId << setw(23) << (f->origin + " -> " + f->destination)
            << setw(11) << statusName(f->status) << setw(8) << f->passengers->size() << rev << "\n";
    }
    out << string(70, '-') << "\n"
        << "By class:  First Class Rs " << byClass[FIRST_CLASS] << " (" << countByClass[FIRST_CLASS] << " tickets)"
        << " | Business Rs " << byClass[BUSINESS] << " (" << countByClass[BUSINESS] << ")"
        << " | Economy Rs " << byClass[ECONOMY] << " (" << countByClass[ECONOMY] << ")\n"
        << "TOTAL REVENUE: Rs " << total << " from " << tickets << " ticket(s)";
    if (tickets > 0) out << ", average fare Rs " << (total / tickets);
    out << "\n";
    delete[] list;
}

// ---------------------------------------------------------------- menus

void AirlineSystem::manifestUI() {
    Flight* f = askForFlight("Flight ID (empty to go back): ");
    if (!f) return;
    cout << "\n";
    writeManifest(cout, f);
    logAction("REPORT", "manifest " + f->flightId + " viewed");
    if (readYesNo("\nSave a copy to a file?")) {
        string path = dataDir + "/manifest_" + f->flightId + ".txt";
        ofstream file(path.c_str());
        if (!file) { cout << "Could not write " << path << ".\n"; return; }
        writeManifest(file, f);
        cout << "Saved to " << path << "\n";
        logAction("EXPORT", "manifest " + f->flightId + " saved to " + path);
    }
}

void AirlineSystem::reportsMenu() {
    while (true) {
        int codes[4];
        int n = 0;
        cout << "\n--- Reports ---\n";
        cout << " " << (n + 1) << ". Flight manifest (passenger list by seat)\n"; codes[n++] = 1;
        cout << " " << (n + 1) << ". Occupancy of all flights\n";                 codes[n++] = 2;
        if (can(P_REVENUE)) { cout << " " << (n + 1) << ". Revenue report\n";      codes[n++] = 3; }
        cout << " " << (n + 1) << ". Back\n";                                      codes[n++] = 4;
        int code = codes[readInt("Choice: ", 1, n) - 1];
        if (code == 4) return;
        if (code == 1) { manifestUI(); continue; }

        cout << "\n";
        string name = (code == 2) ? "occupancy_report" : "revenue_report";
        if (code == 2) writeOccupancy(cout);
        else if (can(P_REVENUE)) writeRevenue(cout);
        else continue;
        logAction("REPORT", name + " viewed");
        if (readYesNo("\nSave a copy to a file?")) {
            string path = dataDir + "/" + name + ".txt";
            ofstream file(path.c_str());
            if (!file) { cout << "Could not write " << path << ".\n"; continue; }
            if (code == 2) writeOccupancy(file); else writeRevenue(file);
            cout << "Saved to " << path << "\n";
            logAction("EXPORT", name + " saved to " + path);
        }
    }
}
