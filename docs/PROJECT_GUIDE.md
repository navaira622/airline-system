# Project Guide

## 1. How the pieces connect
```
FlightTree (AVL)  --each Flight holds-->  PassengerList* (doubly linked list)  + Waitlist* (queue)
       |                                        |
       | rebuilt after every add/remove         | PassengerHash: bookingId -> flightId
       v                                        v
     Graph (cities = vertices, flights = directed edges, price = weight) -> Dijkstra
```
`AirlineSystem` owns the tree, graph, the hash tables (booking ID, CNIC, staff accounts), the undo stack and the audit log. The user interface is split into `Menu.cpp` (main menu, flights, booking, gate), `StaffMenu.cpp` (sign-in, accounts, audit viewer) and `Reports.cpp`.

Key design decisions (be ready to explain these):
- **Each flight has its own passenger list and waiting list**, so people never get seats on the wrong flight.
- **Booking ID (B001, B002...)** identifies a booking, not the name or CNIC.
- **The graph is rebuilt from the flight tree**, so it can never disagree with the catalog. Flights are one-way, so edges are directed. Edge weight = ticket price, so Dijkstra finds the cheapest route.
- **The heap stores pointers** to passengers; boarding never deletes booking records. Ties are broken by check-in order.
- **Files store records, not pointers.** Lists and queues are rebuilt on load; waiting-list order is preserved.
- **Staff-based access:** `roleCan(role, permission)` in `Staff.h` is the single place that decides who may do what. The main menu is built from it, so a role never even sees functions it cannot use.
- **Passwords are never stored.** Each account keeps a random salt and a salted, iterated hash. Accounts lock for 5 minutes after 3 wrong passwords; a forced password change protects the default and reset passwords. (Course-level hashing: a real system would use bcrypt/Argon2.)
- **Audit log:** every sign-in, booking, cancellation, promotion, seat change, boarding, departure, flight change and account change is appended to `data/audit.log` with the staff ID and time.
- **Flight life cycle** (Scheduled -> Boarding -> Departed) stops staff selling a flight that is already boarding or gone.
- **The route network only holds flights that can still be sold** (scheduled, not full), so staff are never offered a connection they cannot book.
- **Saving:** after every change (not only on exit), via a `.tmp` file and a `.bak` copy. `meta.txt` remembers the next booking number so IDs are never re-used.
- `FlightTree` does not own passengers/waitlists: `AirlineSystem::removeFlight` frees them *before* removing the node.

## 2. Complexity
| Operation | Structure | Time |
|---|---|---|
| Search / insert / delete flight | AVL | O(log n) |
| List flights in order | AVL inorder | O(n) |
| Add passenger | Doubly linked list (tail pointer) | O(1) |
| Find passenger by booking ID in a flight | List | O(n) |
| Delete a passenger node already found | List | O(1) |
| Find flight of a booking ID | Hash table | O(1) average |
| Enqueue / dequeue waiting passenger | Queue | O(1) |
| Insert / extract boarding passenger | Max-heap | O(log n) |
| Undo (push / pop) | Stack | O(1) |
| Sort flights | Merge / Insertion / Quick / Counting | O(n log n) / O(n^2) / O(n log n) avg / O(n + k) |
| CNIC has a booking? | Hash table (open addressing) | O(1) average |
| Cheapest route | Dijkstra, array version | O(V^2 + E) |
| Reachability | BFS | O(V + E) |
| Cheapest links joining all cities | Prim's MST, array version | O(V^2) |

## 3. Suggested work split
Everything now exists, so each person should *own, explain and test* their half:

**Partner 1 - Flights & Routes:** `Flight.h`, `FlightTree.*` (AVL rotations, remove), `Sorting.*`, `Graph.*` (BFS, Dijkstra), flight menus in `Menu.cpp` (`flightsMenu`, `viewFlightsUI`, `routeUI`), `FileManager::loadFlights/saveFlights`.

**Partner 2 - Passengers & Operations:** `Passenger.h`, `PassengerList.*`, `Waitlist.*`, `BoardingHeap.*`, `PassengerHash.*`, `UndoStack.*`, booking/cancel/check-in/boarding in `AirlineSystem.cpp` and `Menu.cpp`, `FileManager::loadPassengers/savePassengers`.

**Together:** `Staff.h`, `StaffRegistry.cpp`, `StaffMenu.cpp`, `AuditLog.*`, `Reports.cpp`, `Utils.*`, integration, `docs/test_plan.md`, report, presentation. Each person should be able to explain the other's data structure at a basic level.

## 4. Viva answers
1. **Why AVL?** It rebalances with rotations (LL, RR, LR, RL), keeping height O(log n); a plain BST can degrade to a linked list (O(n)) when IDs arrive sorted.
2. **Why a doubly linked list for passengers?** Cancelling needs removing from the middle: update `prev->next` and `next->prev`, no shifting like an array. Finding is O(n), deleting a found node is O(1).
3. **Stack vs queue?** Stack is LIFO (undo: last booking is undone first). Queue is FIFO (waiting list: first waiting passenger gets the seat).
4. **Why a queue for standby?** Fairness: first come, first served.
5. **Why a max-heap for boarding?** We need the highest priority repeatedly, not arrival order. Extract-max is O(log n).
6. **BST vs AVL?** AVL is a BST plus a balance rule (balance factor in -1..1) maintained by rotations.
7. **Dijkstra?** Single-source cheapest path with non-negative weights: repeatedly pick the unvisited city with the smallest known cost and relax its outgoing edges.
8. **Why pointers?** Nodes are created at run time (`new`), linked together, and removed without moving other data; memory is released with `delete`.
9. **What happens on cancel?** Hash finds the flight; the node is unlinked; the seat is freed; if the waiting list is non-empty the front passenger is dequeued and gets that seat.
10. **Why a hash table if you have lists?** To find a booking's flight in O(1) average instead of scanning every flight.

11. **Quick sort vs merge sort?** Both divide and conquer. Merge sort is always O(n log n) and stable but needs a temp array. Quick sort sorts in place and is O(n log n) on average, but O(n^2) in the worst case and not stable. We pick the middle element as pivot so already-sorted input (what the AVL tree gives) is not the worst case.
12. **Why does counting sort use 0 comparisons?** It never compares two flights: it counts how many flights have each seat number, turns the counts into positions, and places each flight directly. It needs a small whole-number key, so we use seats.
13. **Chaining vs open addressing?** Chaining keeps a linked list in each slot (booking ID table). Open addressing stores everything in the array and probes to the next slot on a collision (CNIC table); deleting leaves a tombstone so probe chains do not break, and the table is rehashed when it is half full.
14. **What does Prim's algorithm do here?** It starts at one city and keeps adding the cheapest link to a city not yet connected, so every city gets connected with the smallest total cost. Flight direction is ignored, because a link can be flown either way.
15. **Why mask the CNIC?** Privacy: staff screens only need the last 4 digits; the full number stays in the data file only to catch duplicate bookings.

16. **How do you protect passwords?** We store only a random salt and a salted, iterated hash, never the password. The same password gives different hashes for different users because of the salt, and the login screen shows the same message for an unknown user and a wrong password. It is course-level hashing; production systems use bcrypt/scrypt/Argon2.
17. **How does role-based access work?** Each role maps to a set of permissions (`roleCan`). The menu is built only from entries the role has permission for, and sensitive actions (add flight, revenue) check the permission again.
18. **Why an audit log?** Accountability: when a booking is wrong we can see which staff member did it and when. It is append-only and flushed on every line.
19. **Why save after every change?** If the program or computer crashes, only the action in progress is lost. Saving writes a temporary file first and swaps it in, so a crash while saving cannot leave a half-written file.
20. **Why does the route finder skip full flights?** The network is rebuilt from flights that are scheduled and have free seats, so Dijkstra never suggests a connection staff cannot sell.
21. **Which structure is used for staff accounts?** A hash table with chaining keyed by user name, the same technique as the booking-ID table (Week 14).

## 5. If you want to extend it
Bubble, selection or radix sort in `Sorting`; shortest-distance routing with a second weight on edges; Dijkstra with a binary heap; undo for cancellations; flight dates (not only daily departure times); real password hashing (bcrypt/Argon2) from a vetted library.
