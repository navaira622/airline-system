# Test Plan and Results

Airline Flight Reservation and Route Network Management System

Prepared by: Navaira Hamid and Fatima Rauf

## How we tested

We tested the project in three ways.

1. Unit tests (tests/test_structures.cpp, run with `make test`). These are 110 checks covering the AVL tree, doubly linked list, queue, max-heap, both hash tables, stack, sorting, the graph (BFS, Dijkstra, Prim), staff accounts (hashing, lock-out, permissions), the audit log, input validation and the file formats. In the last run, 110 passed and 0 failed.

2. End-to-end test (tests/e2e.sh, run with `make e2e`). This runs the real program as three different staff members against a temporary data folder. It covers first-run setup, forced password change, lock-out and unlock, booking, waiting list, promotion, seat change, undo, reports, routes, check-in, priority boarding, departure, blocked actions on a departed flight, revenue, the audit trail, restart persistence and an unexpected end of input. In the last run, 75 passed and 0 failed.

   We also ran both suites with AddressSanitizer and UBSan and got no errors and no leaks. The hidden password prompt was checked on a pseudo-terminal: echo is off while typing and comes back on afterwards.

3. Manual scenario tests (the table below). Each scenario was run through the real menu with scripted input, compiled with g++ (C++17) and `-Wall -Wextra`, with AddressSanitizer and UBSan switched on. No errors or leaks were reported.

   Before the demo, we still need to run these once by hand on our Windows machine and confirm the results ourselves.

## Scenario tests

| # | Test | Steps | Expected result | Result |
|---|---|---|---|---|
| 1 | Booking | Book Ali on PK-101 | Booking confirmed as B001 with seat 1, free seats drop to 2 | PASS |
| 2 | Full flight goes to waiting list | Fill PK-101 (3 seats), book 2 more and answer y | Waiting positions #1 and #2 | PASS (B004 is #1, B005 is #2) |
| 3 | Duplicate CNIC | Book the same CNIC twice on one flight | Second booking rejected | PASS |
| 4 | Cancel and promotion | Cancel B001 | Seat 1 is freed, the first waiting passenger gets seat 1, the second keeps waiting | PASS (Sara got seat 1, Ahmed is still #1) |
| 5 | Cancel a waiting passenger | Cancel a waiting booking | Removed from the queue only | PASS |
| 6 | Boarding priority | Check in Economy, Business, First (in that order), then board | Boarding order is First, Business, Economy | PASS (Hamza, Ayesha, Sara) |
| 7 | Cancel after boarding | Cancel a boarded passenger | Refused | PASS |
| 8 | Undo | Book, then undo | Booking removed, and a waiting passenger is promoted if there is one | PASS |
| 9 | Cheapest route | Quetta to Dubai | Quetta, Karachi, Dubai at Rs 77000 | PASS |
| 10 | No route | Muscat to Quetta (only one-way flights exist) | "No route" message | PASS |
| 11 | Persistence | Book, exit with option 9, restart, search the flight | Same passengers in the same waiting order | PASS |
| 12 | Remove flight | Remove a flight that has bookings | Asks for confirmation, deletes the bookings, updates the graph, frees the CNIC again | PASS |
| 13 | Bad input | Type letters, empty text or a short CNIC | Asks again without crashing, and Ctrl+D saves and exits | PASS |
| 14 | AVL balance | Add 15 flights with sorted IDs and show the tree | Height 4 (log2 of 16) | PASS (height 4) |
| 15 | Quick sort | View flights and sort by price with quick sort | Prices ascending, comparison count shown | PASS |
| 16 | Counting sort | View flights and use counting sort | Sorted by seats with 0 comparisons, equal seat counts keep their order | PASS |
| 17 | Prim's MST | Routes, option 2, starting from Quetta | Cheapest links that join all cities, with a warning if the network is not fully connected | PASS (Rs 126,000 with the demo network plus a Dubai to Muscat flight) |
| 18 | CNIC privacy | Show passengers and search bookings | Only the last 4 digits of the CNIC are shown | PASS |
| 19 | CNIC hash (open addressing) | Search a CNIC with no booking, then one with a booking | Instant "not found" and found results | PASS |
| 20 | Roles | Sign in as agent, gate agent and admin | Each sees only their own menu entries | PASS (e2e) |
| 21 | Lock-out | Enter 3 wrong passwords, then the right one | Locked for 5 minutes, and an admin can unlock | PASS (e2e) |
| 22 | Forced password change | First admin sign-in, plus new and reset accounts | Weak or reused passwords are refused | PASS (e2e) |
| 23 | Flight life cycle | Board, depart, then try to book, cancel and check in | All refused after departure | PASS (e2e) |
| 24 | Revenue | Book, cancel, promote, depart, then open the admin revenue report | Counts confirmed fares only | PASS (e2e: Rs 35,000) |
| 25 | Audit trail | Run the whole workflow and view the audit log | Every action is there with the staff ID | PASS (e2e) |
| 26 | Crash safety | Close the input mid-session and restart | Last booking is saved and booking numbers carry on | PASS (e2e) |
| 27 | Passenger role | Register, browse, book, then cancel and check in on own booking, and try another passenger's booking ID | Own bookings only, and staff screens are never shown | PASS (e2e section 10) |
| 28 | Flight lists | View flights as staff and as a passenger | No sort, algorithm or tree menus. Staff see departure order and passengers see cheapest first | PASS (e2e section 10) |

## Known limitations

- Booking IDs used to repeat after a restart. This is fixed: `data/meta.txt` now stores the next booking number.
- Quick sort is not stable, so flights with the same key (for example two flights at Rs 55,000) can swap places. Merge sort, insertion sort and counting sort are stable.
- Counting sort needs a whole-number key, so the menu always uses the seat count for it.
- The route network holds at most 50 cities. A warning is printed if any flights are left out.
- Route search used to ignore flight status. This is fixed: it now uses only scheduled flights that still have free seats, and it still shows the Economy fare.
- Undo only reverses bookings made by the signed-in staff member in the current session, and the history is cleared at log-out.