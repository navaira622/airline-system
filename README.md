# Airline Reservation & Operations System (DSA Semester Project)

A console application for **airline staff and passengers**. Everyone signs in with a personal account and sees only
the functions their role allows. Every important action is recorded in an audit log, and data is saved after
every change. Built only with the data structures from the course (no STL containers such as `vector`).

## Roles
| Role | Can do |
|---|---|
| **Reservation Agent** | view flights, book, cancel, change seats, undo own bookings, search, routes, manifests / occupancy |
| **Gate Agent** | view flights, search, check-in, boarding, mark flight departed, manifests / occupancy |
| **Administrator** | everything above, plus add / edit / remove flights, staff and passenger accounts, revenue report, audit log |
| **Passenger** (user) | see available flights (cheapest first), search flights by route, book a ticket for themselves, view / cancel / check in **their own** bookings, find the cheapest route |

Anyone can create a **passenger** account from the start screen (*Create account*; they choose their own final password). Staff accounts can only be created by an
administrator, so creating an account can never give extra privileges. User IDs are unique: once taken, nobody else can
register the same ID, and every ID has its own password. Bookings are stored with the account that made them, so a
passenger can never see or cancel someone else's booking.

First start: there are no accounts yet, so the program asks you to create the administrator account (your own user ID and
password; no default password exists). Then sign in and add the real staff accounts under *Create & manage accounts* (menu 11, option 2). An administrator can only create Reservation and Gate Agent accounts, each with a temporary password that must be changed at first sign-in.
Accounts lock for 5 minutes after 3 wrong passwords (an administrator can unlock sooner).

## Flight life cycle
`Scheduled` (booking, cancelling, check-in) -> `Boarding` (sales closed, passengers boarded in priority order)
-> `Departed` (read-only history; no-shows and revenue stay in the reports; the waiting list is released).

## Features and data structures
| Feature | Data structure | Files |
|---|---|---|
| Flight catalog (search / add / edit / remove / sorted view) | **AVL tree** | `Flight.h`, `FlightTree.*` |
| Confirmed passengers of a flight | **Doubly linked list** | `PassengerList.*` |
| Waiting list; promotion when a seat frees up or capacity grows | **Queue** (FIFO, linked) | `Waitlist.*` |
| Boarding order (First > Business > Economy, then check-in order) | **Max-heap** (array) | `BoardingHeap.*` |
| Booking ID -> flight | **Hash table** (chaining) | `PassengerHash.*` |
| CNIC -> number of bookings | **Hash table** (open addressing) | `PassengerHash.*` |
| Staff accounts by user name | **Hash table** (chaining) | `Staff.h`, `StaffRegistry.cpp` |
| Undo last booking (per staff member) | **Stack** | `UndoStack.*` |
| Flight lists on screen: staff by departure time, passengers cheapest first (chosen automatically, see comments in `Menu.cpp`) | **Merge sort, Quick sort** | `Sorting.*` |
| Cheapest route among flights still open for sale | **Graph + BFS + Dijkstra** | `Graph.*` |
| Cheapest links connecting all cities | **Prim's MST** | `Graph.*` |
| Audit log (last N lines) | **Circular array** | `AuditLog.*` |
| Reports: manifest, occupancy, revenue | traversal + insertion sort by seat | `Reports.cpp` |
| Crash-safe save with backup | File handling | `FileManager.*`, `Utils.cpp` |

## Build and run
```
make                 (or: g++ -std=c++17 -Wall -Iinclude main.cpp src/*.cpp -o airline)
./airline            (Windows: run.bat)
./airline otherdir   (use a different data folder, e.g. for training or testing)
```
Run it from the project folder so it finds `data/`.

## Tests
```
make test    unit tests: 110 checks on every structure, staff accounts, lock-out, audit log, file formats
make e2e     end-to-end: drives the real program as admin, agent and gate agent (75 checks, needs bash;
             on Windows use Git Bash). Uses a temporary folder, never your real data.
make check   both
```
Details and the manual scenario table: `docs/test_plan.md`. Report: `docs/report.md`. Guide and viva answers: `docs/PROJECT_GUIDE.md`.

## Data files (`data/`)
`flights.txt`, `passengers.txt`, `meta.txt` (next booking number), `staff.txt` (accounts, password *hashes* only),
`audit.log`. Each save writes a `.tmp` file first and keeps the previous version as `.bak`, so a crash while saving
cannot destroy the data. Back up the whole `data/` folder regularly.
