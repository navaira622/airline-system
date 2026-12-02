# Airline Flight Reservation System - Project Report

**Course:** Data Structures and Algorithms (C++)   **Instructor:** Dr. Adnan Idris
**Team:** Member 1 - Nav (Flights, Routes, Sorting)   |   Member 2 - [partner's name] (Passengers, Operations)
*(Fill in the partner's name and check the role list in section 2 before submitting.)*

## 1. Objective
The system lets airline staff manage flights, bookings, cancellations, waiting lists, check-in, boarding, departure, reports and connecting
routes in one console application. Each employee signs in with a personal account and sees only what their role allows
(Reservation Agent, Gate Agent, Administrator) plus a self-service Passenger role; all important actions are written to an audit log. The three main objectives are:

1. **Choose the right data structure for each real problem (CLO 1 and 2).** Every part of the application uses a different
   structure and we can explain why: AVL tree (flight catalog), doubly linked list (confirmed passengers), queue (waiting list),
   max-heap (boarding priority), hash tables (fast lookups), graph with BFS, Dijkstra and Prim (routes).
2. **Build it the way professional software is built (CLO 3).** Custom pointer-based code with no STL containers, split into
   modules, tested (unit tests + scenario tests), documented, built with a Makefile, and kept in version control.
3. **Work as a team and respect ethics and privacy (CLO 4 and 5).** Both members own and can explain the whole system;
   passenger identity numbers are masked on screen and only fictional data is used for testing.

## 2. Team roles
| Member | Responsibility |
|---|---|
| Member 1 (Nav) | `Flight.h`, `FlightTree` (AVL), `Sorting` (merge, insertion, quick, counting), `Graph` (BFS, Dijkstra, Prim), flight and route menus, flight file loading/saving, complexity analysis |
| Member 2 | `Passenger.h`, `PassengerList`, `Waitlist`, `BoardingHeap`, `PassengerHash` (chaining + open addressing), `UndoStack`, booking / cancel / check-in / boarding, passenger file loading/saving |
| Both | `Utils`, integration, unit and scenario tests, this report, the presentation |

## 3. Data structures and why
| Feature | Structure | Why this one |
|---|---|---|
| Flight catalog | AVL tree keyed by flight ID | Search, insert and delete in O(log n); stays balanced with rotations; inorder gives sorted output |
| Confirmed passengers of a flight | Doubly linked list with tail pointer | Cancelling a middle passenger is two pointer updates, no shifting; adding at the tail is O(1) |
| Waiting list | Linked FIFO queue, one per flight | First to wait is first to get a freed seat; separate queues stop passengers getting seats on the wrong flight |
| Boarding order | Max-heap stored in an array | Highest class must come out first regardless of arrival; extract-max is O(log n); the heap holds pointers, so booking records are never touched |
| Booking ID -> flight | Hash table, separate chaining | Finds the flight of a booking in O(1) average instead of scanning every flight |
| CNIC -> number of bookings | Hash table, open addressing (linear probing, tombstones, rehashing) | Instant "no booking" answer for CNIC search and duplicate-booking check |
| Undo last booking | Linked stack | LIFO: the most recent booking is undone first |
| Sort flights | Merge, insertion, quick and counting sort | Compare the algorithms by comparison count; counting sort sorts by seats without comparing flights |
| Routes | Graph as adjacency list (cities = vertices, flights = directed edges, price = weight) | Models the network; BFS checks reachability, Dijkstra finds the cheapest route, Prim finds the cheapest links that connect all cities |
| Staff accounts | Hash table, separate chaining, keyed by user name | Same technique as the booking table; O(1) average lookup at sign-in; passwords stored only as salted hashes |
| Audit log | Append-only file read through a circular array | Shows the newest N entries without loading the whole history |
| Saving | Plain text files in `data/` written via a temporary file with a `.bak` copy | Records are saved and the pointers are rebuilt on load; waiting-list order is preserved |

Design decisions: each flight has its own passenger list and waiting list; bookings are identified by a booking ID (B001, B002...)
and not by name or CNIC; the graph is rebuilt from the flight tree so it can never disagree with the catalog; the edge weight
is the ticket price, so "cheapest" is what Dijkstra measures; a boarded passenger can no longer cancel; flights follow a
Scheduled -> Boarding -> Departed life cycle that blocks sales and changes once boarding starts; the route graph contains only flights
still open for sale; data is saved after every change and booking numbers are never re-used.

## 4. Complexity
See `docs/complexity_table.md` for the full table. Key points: AVL operations O(log n); list delete of a known node O(1) but
searching O(n); queue and stack O(1); heap insert and extract O(log n); chaining O(1) average; Dijkstra and Prim (array versions)
O(V^2); merge sort O(n log n); quick sort O(n log n) average and O(n^2) worst; counting sort O(n + k).

## 5. Testing
Unit tests: `make test` runs 110 checks (110 passed) on every structure and algorithm plus staff accounts, lock-out, the audit
log, input validation and the file formats. End-to-end test: `make e2e` drives the real program as an administrator, a reservation
agent and a gate agent (75 checks, all passed). Both suites also ran under AddressSanitizer and UBSan with no errors or leaks, and the
hidden password prompt was tested on a pseudo-terminal. Manual scenario table: `docs/test_plan.md`.

## 6. Ethics, privacy and professional standards (CLO 4)
- **Privacy:** screens show only the last 4 digits of a CNIC. The full number is kept in `data/passengers.txt` because the
  system needs it to stop duplicate bookings; in a real deployment that file would have to be encrypted and access-controlled.
- **Test data:** only fictional CNICs and names were used. No real personal data is included in the repository.
- **Access control and accountability:** personal staff accounts, role-based menus, lock-out after repeated wrong passwords, forced password change for default and reset passwords, and an audit log of every important action.
- **Honesty about scope:** this is an academic prototype. The password hashing is course-level (salted, iterated FNV-1a) and a real system would use bcrypt or Argon2; passenger data files are not encrypted; there is no payment and no concurrent multi-user access (one console, staff take turns and log out).
- **Intellectual property:** all data structures are written by the team for this course; textbook and lecture ideas are credited
  in the reference list. Any code taken from outside must be cited here.

## 7. Limitations
Quick sort is not stable; the network holds at most 50 cities; route costs are shown at the Economy fare; undo only covers the
bookings made by the signed-in staff member in the current session; flights have a daily departure time but no calendar date; a
promoted waiting-list passenger pays the flight's price at promotion time; the data files are not encrypted; the program is
single-user (staff take turns).

## 8. Future work
Distance-based routing with a second edge weight, a Dijkstra version with a binary heap, undo for cancellations, flight dates,
vetted password hashing and encrypted data files, multi-user access over a network, and a web or mobile front end so passengers could
book for themselves.

## 9. References
Goodrich, Tamassia and Mount (2011), *Data Structures and Algorithms in C++*, 2nd ed., Wiley. Course lecture notes and lab manuals.
