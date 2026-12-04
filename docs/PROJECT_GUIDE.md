# Project Guide

Airline Flight Reservation and Route Network Management System

Prepared by: Navaira Hamid and Fatima Rauf

## 1. How the pieces connect

```
FlightTree (AVL)
   each Flight holds a PassengerList* (doubly linked list) and a Waitlist* (queue)
   PassengerHash maps bookingId to flightId

Graph: cities are vertices, flights are directed edges, price is the weight.
It is rebuilt from the tree after every add or remove, and Dijkstra runs on it.
```

`AirlineSystem` owns the tree, the graph, the hash tables (booking ID, CNIC and staff accounts), the undo stack and the audit log. The user interface is split into three files: `Menu.cpp` (main menu, flights, booking, gate), `StaffMenu.cpp` (sign-in, accounts, audit viewer) and `Reports.cpp`.

### Key design decisions (we should be ready to explain these)

- Each flight has its own passenger list and waiting list, so a passenger can never end up with a seat on the wrong flight.
- A booking is identified by its booking ID (B001, B002 and so on), not by the passenger's name or CNIC.
- The graph is rebuilt from the flight tree, so it can never disagree with the flight catalog. Flights are one-way, so the edges are directed. The edge weight is the ticket price, which means Dijkstra finds the cheapest route.
- The heap stores pointers to passengers, and boarding never deletes a booking record. Ties are broken by check-in order.
- Files store plain records, not pointers. Lists and queues are rebuilt when the files are loaded, and the waiting-list order is kept.
- Access is based on staff roles. `roleCan(role, permission)` in `Staff.h` is the one place that decides who may do what. The main menu is built from it, so a role never sees functions it cannot use.
- Passwords are never stored. Each account keeps a random salt and a salted, iterated hash. An account locks for 5 minutes after 3 wrong passwords, and a forced password change protects the default and reset passwords. This is course-level hashing, and a real system would use bcrypt or Argon2.
- The audit log records every sign-in, booking, cancellation, promotion, seat change, boarding, departure, flight change and account change. Each line goes into `data/audit.log` with the staff ID and the time.
- The flight life cycle (Scheduled, then Boarding, then Departed) stops staff from selling a flight that is already boarding or gone.
- The route network only holds flights that can still be sold (scheduled and not full), so staff are never offered a connection they cannot book.
- Data is saved after every change, not only on exit, using a `.tmp` file and a `.bak` copy. `meta.txt` remembers the next booking number so IDs are never reused.
- `FlightTree` does not own the passengers or waiting lists. `AirlineSystem::removeFlight` frees them before it removes the node.

## 2. Complexity

| Operation | Structure | Time |
|---|---|---|
| Search, insert or delete a flight | AVL tree | O(log n) |
| List flights in order | AVL inorder traversal | O(n) |
| Add a passenger | Doubly linked list (tail pointer) | O(1) |
| Find a passenger by booking ID within a flight | Doubly linked list | O(n) |
| Delete a passenger node that is already found | Doubly linked list | O(1) |
| Find the flight of a booking ID | Hash table | O(1) average |
| Enqueue or dequeue a waiting passenger | Queue | O(1) |
| Insert or extract a boarding passenger | Max-heap | O(log n) |
| Undo (push and pop) | Stack | O(1) |
| Sort flights | Merge, insertion, quick and counting sort | O(n log n), O(n^2), O(n log n) average, O(n + k) |
| Check whether a CNIC has a booking | Hash table (open addressing) | O(1) average |
| Cheapest route | Dijkstra, array version | O(V^2 + E) |
| Reachability | BFS | O(V + E) |
| Cheapest links joining all cities | Prim's MST, array version | O(V^2) |

## 3. Work split

We divided everything so that each of us has the same amount of code and the same number of test scenarios. Each of us owns, explains and tests our own half, and should also understand the other's data structures at a basic level.

### Code

| | Navaira Hamid | Fatima Rauf |
|---|---|---|
| Main topic | Sorting, routes, boarding and staff security | Flight catalog, bookings and staff screens |
| Data structures and algorithms | Sorting (merge, insertion, quick, counting), graph (BFS, Dijkstra, Prim), doubly linked list, boarding max-heap, salted password hashing | AVL tree, waiting-list queue, booking ID hash table, CNIC hash table, undo stack |
| Files | `Sorting.*`, `Graph.*`, `PassengerList.*`, `BoardingHeap.*`, `Staff.h`, `StaffRegistry.cpp`, `Utils.*` | `Flight.h`, `FlightTree.*`, `Passenger.h`, `Waitlist.*`, `PassengerHash.*`, `UndoStack.*`, `StaffMenu.cpp`, `AuditLog.*`, `Reports.cpp` |
| Menus and logic | `viewFlightsUI`, `routeUI`, check-in and boarding, role permissions (`roleCan`) | `flightsMenu`, flight life cycle, booking, cancel and seat change in `AirlineSystem.cpp` and `Menu.cpp` |
| File handling | `FileManager::loadPassengers/savePassengers` | `FileManager::loadFlights/saveFlights` |
| Documents | Project report | Presentation slides |

We wrote `docs/test_plan.md` and this guide together, and we will do the final integration and the demo run-through together as well.

### Test scenarios (14 each, numbers from the test plan)

- Navaira: 6, 9, 10, 12, 15, 16, 17, 20, 21, 22, 23, 24, 26 and 28
- Fatima: 1, 2, 3, 4, 5, 7, 8, 11, 13, 14, 18, 19, 25 and 27

## 4. Possible extensions

- Bubble, selection or radix sort in `Sorting`
- Shortest-distance routing, using a second weight on the edges
- Dijkstra with a binary heap
- Undo for cancellations
- Flight dates, instead of only a daily departure time
- Real password hashing (bcrypt or Argon2) from a trusted library