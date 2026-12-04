# Time Complexity Table

Airline Flight Reservation and Route Network Management System

Prepared by: Navaira Hamid and Fatima Rauf

## Symbols used

- n is the number of flights in the AVL tree
- m is the number of passengers on one flight
- V is the number of cities
- E is the number of flights in the graph (the edges)
- k is the range of the key used by counting sort
- s is the number of staff accounts
- L is the number of lines in the audit log file

## Table

| Operation | Data structure | Time |
|---|---|---|
| Search, insert or delete a flight | AVL tree | O(log n) |
| List flights in ID order | AVL inorder traversal | O(n) |
| Add a passenger at the tail | Doubly linked list (tail pointer) | O(1) |
| Find a passenger by booking ID or CNIC inside a flight | Doubly linked list | O(m) |
| Delete a passenger node we already hold | Doubly linked list | O(1) |
| Enqueue or dequeue a waiting passenger | Queue (linked) | O(1) |
| Cancel a waiting passenger (search, then unlink) | Queue (linked) | O(m) |
| Insert or extract a boarding passenger | Max-heap (array) | O(log m) |
| Build the heap for a flight | m inserts | O(m log m) |
| Find the flight for a booking ID | Hash table with chaining | O(1) average, O(m) worst case |
| Check whether a CNIC has any booking | Hash table with open addressing | O(1) average, O(table size) worst case |
| Rehash when the CNIC table is half full | Open addressing | O(table size), but it happens rarely |
| Staff sign-in (find the account) | Hash table with chaining | O(1) average, plus the fixed password-hashing work |
| List staff sorted by name | Insertion sort | O(s^2), and s is tiny |
| Show the last N audit lines | Circular array over one pass of the file | O(L) time and O(N) memory |
| Flight manifest sorted by seat | Insertion sort | O(m^2) worst case, and m is at most 500 |
| Occupancy or revenue report | One traversal of every flight and passenger | O(n + total passengers) |
| Promote waiting passengers into free seats | Queue dequeue and list add, per passenger | O(m) each (it finds the lowest free seat) |
| Undo push or pop | Stack (linked) | O(1) |
| Insertion sort of flights | Array of pointers | O(n^2) worst case, O(n) when nearly sorted |
| Merge sort of flights | Array of pointers and a temporary array | O(n log n) always |
| Quick sort of flights | In place | O(n log n) average, O(n^2) worst case |
| Counting sort (by seats) | Counting array | O(n + k) |
| Reachability | BFS on an adjacency list | O(V + E) |
| Cheapest route | Dijkstra, array version | O(V^2 + E) |
| Cheapest links connecting all cities | Prim's algorithm, array version | O(V^2) |

## Why the array version of Dijkstra and Prim

The network is small (at most 50 cities), and finding the cheapest unvisited city with a simple loop is easy to explain. With a binary min-heap, both algorithms could run in O((V + E) log V).
