# Airline Flight Reservation System: Project Report

**Course:** Data Structures and Algorithms (C++)

**Instructor:** Dr. Adnan Idris

**Group Members:** Navaira Hamid and Fatima Rauf

## 1. Objective

We built a console application that lets airline staff handle the everyday work of running flights. It covers flights, bookings, cancellations, waiting lists, check in, boarding, departure, reports and connecting routes, all in one place. Every employee signs in with a personal account and only sees what their role allows. The roles are Reservation Agent, Gate Agent and Administrator, plus a self service Passenger role. Every important action is also written to an audit log, so it is always clear who did what.

We worked toward three main goals:

1. **Choose the right data structure for each real problem (CLO 1 and 2).** Each part of the system uses a different structure, and we can explain why we picked it. The flight catalog is an AVL tree, confirmed passengers sit in a doubly linked list, the waiting list is a queue, boarding priority uses a max heap, fast lookups use hash tables, and routes use a graph with BFS, Dijkstra and Prim.
2. **Build the system the way professional software is built (CLO 3).** We wrote all pointer based code ourselves without any STL containers. The project is split into modules, tested with unit tests and scenario tests, documented, built with a Makefile and kept in version control.
3. **Work as a team and respect ethics and privacy (CLO 4 and 5).** Both of us own the whole system and can explain any part of it. Passenger identity numbers are masked on screen, and we only used fictional data for testing.

## 2. Team Roles

The coding was split by module, and the harder topics were then shared evenly so that each of us presents and can explain an equal mix of difficult and simpler parts.

| Member | Code written | Topics presented and explained |
|---|---|---|
| Navaira Hamid | `Flight.h`, `FlightTree` (AVL), `Sorting`, `Graph`, flight and route menus, flight file loading and saving | Max heap, hash table with open addressing, merge sort, BFS, insertion sort, counting sort, flight and route menus |
| Fatima Rauf | `Passenger.h`, `PassengerList`, `Waitlist`, `BoardingHeap`, `PassengerHash`, `UndoStack`, booking, cancelling, check in and boarding, passenger file loading and saving | AVL tree and rotations, Dijkstra, Prim, quick sort, hash table with chaining, waiting list queue, undo stack, booking and boarding flow |
| Both of us | `Utils`, integration, unit and scenario tests, this report and the presentation | Complexity analysis, testing, ethics and privacy, limitations and future work |

## 3. Data Structures and Why We Chose Them

| Feature | Structure | Why this one |
|---|---|---|
| Flight catalog | AVL tree keyed by flight ID | Search, insert and delete take O(log n). The tree stays balanced through rotations, and an inorder walk gives sorted output. |
| Confirmed passengers of a flight | Doubly linked list with a tail pointer | Cancelling a passenger in the middle only needs two pointer updates and no shifting. Adding at the tail is O(1). |
| Waiting list | Linked FIFO queue, one per flight | The first passenger to wait is the first to get a freed seat. Separate queues stop anyone from being given a seat on the wrong flight. |
| Boarding order | Max heap stored in an array | The highest class has to board first no matter when the booking was made. Extracting the maximum is O(log n), and because the heap holds pointers, the booking records are never touched. |
| Booking ID to flight | Hash table with separate chaining | Finds the flight of a booking in O(1) on average instead of scanning every flight. |
| CNIC to number of bookings | Hash table with open addressing (linear probing, tombstones and rehashing) | Gives an instant answer when a CNIC has no booking and makes the duplicate booking check quick. |
| Undo last booking | Linked stack | It is last in, first out, so the most recent booking is undone first. |
| Sorting flights | Merge, insertion, quick and counting sort | We compare the algorithms by counting comparisons. Counting sort orders flights by seats without comparing flights at all. |
| Routes | Graph as an adjacency list (cities are vertices, flights are directed edges, price is the weight) | It models the real network. BFS checks whether a city can be reached, Dijkstra finds the cheapest route, and Prim finds the cheapest set of links that connects all cities. |
| Staff accounts | Hash table with separate chaining, keyed by user name | It uses the same technique as the booking table and gives O(1) average lookup at sign in. Passwords are stored only as salted hashes. |
| Audit log | Append only file read through a circular array | Lets us show the newest N entries without loading the whole history. |
| Saving | Plain text files in `data/`, written through a temporary file with a `.bak` copy | Records are saved safely and the pointers are rebuilt on load. The order of the waiting list is preserved. |

We also made several design decisions along the way:

- Each flight has its own passenger list and its own waiting list.
- Bookings are identified by a booking ID (B001, B002 and so on) and never by name or CNIC.
- The graph is rebuilt from the flight tree, so it can never disagree with the catalog.
- The edge weight is the ticket price, so "cheapest" is exactly what Dijkstra measures.
- A boarded passenger can no longer cancel.
- Flights move through a life cycle of Scheduled, then Boarding, then Departed. Once boarding starts, sales and changes are blocked.
- The route graph only contains flights that are still open for sale.
- Data is saved after every change, and booking numbers are never reused.

## 4. Complexity

The full table is in `docs/complexity_table.md`. The key points are:

- AVL tree operations take O(log n).
- Deleting a known node from the list is O(1), but searching the list is O(n).
- Queue and stack operations are O(1).
- Heap insert and extract are O(log n).
- Hash tables with chaining are O(1) on average.
- Dijkstra and Prim, in their array versions, take O(V^2).
- Merge sort takes O(n log n).
- Quick sort takes O(n log n) on average and O(n^2) in the worst case.
- Counting sort takes O(n + k).

## 5. Testing

We tested the system in three ways. First, `make test` runs 110 unit checks on every structure and algorithm, and all 110 passed. These checks also cover staff accounts, lock out, the audit log, input validation and the file formats. Second, `make e2e` drives the real program as an administrator, a reservation agent and a gate agent. It runs 75 checks and all of them passed. Third, both suites were also run under AddressSanitizer and UBSan, and they reported no errors or memory leaks. We also tested the hidden password prompt on a pseudo terminal. The manual scenario table is in `docs/test_plan.md`.

## 6. Ethics, Privacy and Professional Standards (CLO 4)

- **Privacy:** Screens only show the last 4 digits of a CNIC. The full number is kept in `data/passengers.txt` because the system needs it to stop duplicate bookings. In a real deployment that file would have to be encrypted and access controlled.
- **Test data:** We only used fictional CNICs and names, and the repository contains no real personal data.
- **Access control and accountability:** Staff have personal accounts and role based menus. An account locks after repeated wrong passwords, default and reset passwords must be changed, and every important action is written to the audit log.
- **Honesty about scope:** This is an academic prototype. Our password hashing is at course level (salted and iterated FNV1a), and a real system would use bcrypt or Argon2. Passenger data files are not encrypted, there is no payment feature, and only one person can use the console at a time, so staff take turns and log out.
- **Intellectual property:** All data structures were written by us for this course. Ideas from textbooks and lectures are credited in the reference list, and any code taken from outside must be cited here.

## 7. Limitations

- Quick sort is not stable.
- The network holds at most 50 cities.
- Route costs are shown at the Economy fare.
- Undo only covers bookings made by the signed in staff member in the current session.
- Flights have a daily departure time but no calendar date.
- A passenger promoted from the waiting list pays the flight's price at the time of promotion.
- The data files are not encrypted.
- The program is single user, so staff take turns.

## 8. Future Work

If we continued this project, we would add distance based routing with a second edge weight and a Dijkstra version that uses a binary heap. We would also add undo for cancellations, flight dates, vetted password hashing, encrypted data files, multi user access over a network, and a web or mobile front end so passengers could book for themselves.

## 9. References

Goodrich, Tamassia and Mount (2011), *Data Structures and Algorithms in C++*, 2nd ed., Wiley. Course lecture notes and lab manuals.