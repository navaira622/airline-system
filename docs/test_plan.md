# Test Plan and Results

Two layers of testing:

1. **Unit tests** (`tests/test_structures.cpp`, run with `make test`): 110 checks on the AVL tree, doubly linked list,
   queue, max-heap, both hash tables, stack, sorting, graph (BFS, Dijkstra, Prim), staff accounts (hashing, lock-out,
   permissions), audit log, input validation and file formats. Result of the last run: **110 passed, 0 failed**.
2. **End-to-end test** (`tests/e2e.sh`, run with `make e2e`): the real program driven as three different staff members
   against a temporary data folder: first-run set-up, forced password change, lock-out and unlock, booking, waiting list,
   promotion, seat change, undo, reports, routes, check-in, priority boarding, departure, blocked actions on a departed
   flight, revenue, audit trail, restart persistence, and an unexpected end of input. Result: **75 passed, 0 failed**.
   Both suites were also run under AddressSanitizer + UBSan (no errors, no leaks), and the hidden password prompt was
   verified on a pseudo-terminal (echo off while typing, restored afterwards).
3. **Manual scenario tests** (below): the real menu driven by typed input. Each scenario was run with scripted input,
   g++ 17, `-Wall -Wextra`, with AddressSanitizer + UBSan switched on (no errors, no leaks reported).
   *Re-run them once by hand on your own Windows machine and tick the last column yourself before the demo.*

| # | Test | Steps | Expected | Result |
|---|---|---|---|---|
| 1 | Booking | Book Ali on PK-101 | Confirmed, B001, seat 1, free seats drop to 2 | PASS |
| 2 | Seat full -> waiting list | Fill PK-101 (3 seats), book 2 more and answer y | Waiting positions #1 and #2 | PASS (B004 = #1, B005 = #2) |
| 3 | Duplicate CNIC | Book the same CNIC twice on one flight | Rejected | PASS |
| 4 | Cancel + promotion | Cancel B001 | Seat 1 freed; first waiting passenger confirmed on seat 1; second still waiting | PASS (Sara got seat 1, Ahmed still #1) |
| 5 | Cancel waiting passenger | Cancel a waiting booking | Removed from the queue only | PASS |
| 6 | Boarding priority | Check in Economy, Business, First (in that order); board | First, Business, Economy | PASS (Hamza, Ayesha, Sara) |
| 7 | Cancel after boarding | Cancel a boarded passenger | Refused | PASS |
| 8 | Undo | Book, then Undo | Booking removed; promotion happens if someone waits | PASS |
| 9 | Cheapest route | Quetta -> Dubai | Quetta -> Karachi -> Dubai, Rs 77000 | PASS |
| 10 | No route | Muscat -> Quetta (one-way flights only) | No route message | PASS |
| 11 | Persistence | Book, exit (9), restart, search flight | Same passengers and same waiting order | PASS |
| 12 | Remove flight | Remove a flight with bookings | Confirmation, bookings deleted, graph updated, CNIC free again | PASS |
| 13 | Bad input | Type letters / empty text / short CNIC | Re-prompt, no crash; Ctrl+D saves and exits | PASS |
| 14 | AVL balance | Add 15 flights with sorted IDs, show tree | Height 4 (= log2(16)) | PASS (height 4) |
| 15 | Quick sort | View flights, sort by price with quick sort | Prices ascending, comparison count shown | PASS |
| 16 | Counting sort | View flights, counting sort | Sorted by seats, **0 comparisons**, equal seats keep their order | PASS |
| 17 | Prim's MST | Routes -> option 2 from Quetta | Cheapest links joining all cities; warning if network is not fully connected | PASS (Rs 126,000 with the demo network plus a Dubai-Muscat flight) |
| 18 | CNIC privacy | Show passengers / booking search | Only the last 4 digits of the CNIC shown | PASS |
| 19 | CNIC hash (open addressing) | Search a CNIC that has no booking; search one that has | Instant "not found" / found | PASS |

| 20 | Roles | Sign in as agent / gate agent / admin | Each sees only their menu entries | PASS (e2e) |
| 21 | Lock-out | 3 wrong passwords, then the right one | Locked for 5 min; admin can unlock | PASS (e2e) |
| 22 | Forced password change | First admin sign-in; new/reset accounts | Weak or reused passwords refused | PASS (e2e) |
| 23 | Flight life cycle | Board, depart, then try to book / cancel / check in | All refused after departure | PASS (e2e) |
| 24 | Revenue | Book, cancel, promote, depart; admin revenue report | Counts confirmed fares only | PASS (e2e: Rs 35,000) |
| 25 | Audit trail | Run the whole workflow, view audit log | Every action present with the staff ID | PASS (e2e) |
| 26 | Crash safety | Close input mid-session; restart | Last booking saved; booking numbers continue | PASS (e2e) |

## Known limitations found while testing
- *(Fixed)* Booking IDs are no longer re-used after a restart: `data/meta.txt` remembers the next number.
- **Quick sort is not stable:** flights with equal keys (for example two flights at Rs 55,000) may swap places.
  Merge, insertion and counting sort are stable.
- **Counting sort** only works on a whole-number key, so the menu always uses the seat count for it.
- The route network holds at most 50 cities (a warning is printed if flights are left out).
- *(Fixed)* Route search now uses only flights that are scheduled and have free seats; it still shows the Economy fare.
- Undo only reverses bookings made by the signed-in staff member in the current session (the history is cleared at log-out).
| 25 | Passenger role | Register, browse, book, cancel / check in own booking; try another passenger's booking ID | Own bookings only; staff screens never shown | PASS (e2e section 10) |
| 26 | Flight lists | View flights as staff and as passenger | No sort / algorithm / tree menus; staff see departure order, passengers cheapest first | PASS (e2e section 10) |
