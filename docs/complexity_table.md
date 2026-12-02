# Time Complexity Table

n = number of flights (AVL), m = passengers on one flight, V = cities, E = flights (graph edges),
k = range of the counting-sort key.

| Operation | Data structure | Time |
|---|---|---|
| Search / insert / delete flight | AVL tree | O(log n) |
| List flights in ID order | AVL inorder traversal | O(n) |
| Add passenger at the tail | Doubly linked list (tail pointer) | O(1) |
| Find passenger by booking ID or CNIC inside a flight | Doubly linked list | O(m) |
| Delete a passenger node we already hold | Doubly linked list | O(1) |
| Enqueue / dequeue a waiting passenger | Queue (linked) | O(1) |
| Cancel a waiting passenger (search + unlink) | Queue (linked) | O(m) |
| Insert / extract a boarding passenger | Max-heap (array) | O(log m) |
| Build the heap for a flight | m inserts | O(m log m) |
| Booking ID -> flight | Hash table, chaining | O(1) average, O(m) worst |
| "Does this CNIC have any booking?" | Hash table, open addressing | O(1) average, O(table size) worst |
| Rehash when the CNIC table is half full | Open addressing | O(table size), happens rarely |
| Staff sign-in (find account) | Hash table, chaining | O(1) average (plus the fixed password-hash work) |
| List staff sorted by name | Insertion sort | O(s^2) for s accounts (s is tiny) |
| Last N audit lines | Circular array over one file pass | O(L) for L lines in the file, O(N) memory |
| Manifest of a flight | Insertion sort by seat | O(m^2) worst; m is at most 500 |
| Occupancy / revenue report | One traversal of every flight and passenger | O(n + total passengers) |
| Promote waiting passengers into free seats | Queue dequeue + list add (per passenger) | O(m) each (finds the lowest free seat) |
| Undo push / pop | Stack (linked) | O(1) |
| Insertion sort of flights | Array of pointers | O(n^2) worst, O(n) nearly sorted |
| Merge sort of flights | Array of pointers + temp array | O(n log n) always |
| Quick sort of flights | In place | O(n log n) average, O(n^2) worst |
| Counting sort (by seats) | Counting array | O(n + k) |
| Reachability | BFS, adjacency list | O(V + E) |
| Cheapest route | Dijkstra, array version | O(V^2 + E) |
| Cheapest links connecting all cities | Prim's, array version | O(V^2) |

Why the array version of Dijkstra and Prim: the network is small (at most 50 cities), and picking the cheapest
unvisited city with a simple loop is easy to explain. With a binary min-heap both could run in O((V + E) log V).
