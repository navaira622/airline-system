#!/usr/bin/env bash
# End-to-end test: runs the real ./airline program with typed input, as several different staff
# members, against a temporary data folder (your real data/ folder is never touched).
#   make e2e        (or: bash tests/e2e.sh)
BIN=${BIN:-./airline}
D=$(mktemp -d)
trap 'rm -rf "$D"' EXIT
pass=0; fail=0
ok()   { pass=$((pass+1)); echo "  PASS  $1"; }
bad()  { fail=$((fail+1)); echo "  FAIL  $1"; }
has()  { if grep -qF -- "$2" "$1"; then ok "$3"; else bad "$3   (missing: $2)"; fi; }
hasnt(){ if grep -qF -- "$2" "$1"; then bad "$3   (found: $2)"; else ok "$3"; fi; }
run()  { local out=$1; shift; "$BIN" "$D" > "$out" 2>&1; }      # input comes from stdin

cat > "$D/flights.txt" <<'F'
# flightId,origin,destination,price,seats
PK-106,Islamabad,Lahore,8000,90
PK-103,Karachi,Dubai,55000,200
PK-105,Quetta,Karachi,22000,100
PK-101,Quetta,Islamabad,18000,3
F

echo "== 1. first start: default admin, forced password change, staff set-up"
run $D/a.out <<'IN'
admin
weak
Admin#2026x
Admin#2026x
1
admin
wrong-password
admin
Admin#2026x
11
2
agent1
1
Agent#1234
2
gate1
2
Gate#1234
2
agent1
desk2
1
weak
Agent#5678
1
7
1
2
TEST-1
Quetta
Lahore
09:00
10000
2
5
14
3
IN
has $D/a.out "First-time setup" "first start asks to create the administrator account"
has $D/a.out "Invalid user ID or password" "wrong password rejected"
has $D/a.out "Administrator account 'admin' created" "administrator account created on first start"
has $D/a.out "at least 8 characters" "weak password refused"
has $D/a.out "Welcome, admin (Administrator)" "admin signed in"
has $D/a.out "Account 'agent1' (" "agent account created"
has $D/a.out "Account 'gate1' (" "gate account created"
has $D/a.out "That staff ID already exists" "duplicate staff ID refused"
has $D/a.out "Account 'desk2' (" "third account created after a weak password was refused"
has $D/a.out "Must change password" "staff list shows pending password change"
has $D/a.out "Flight TEST-1 added (Quetta -> Lahore, departs 09:00)" "admin added a flight"
has $D/a.out "Signed out." "logout works"
hasnt $D/staff.txt "Admin@123" "plain-text password is not stored"
hasnt $D/staff.txt "Agent#1234" "temporary password is not stored"

echo "== 2. lock-out after three wrong passwords"
run $D/b.out <<'IN'
1
agent1
bad1
agent1
bad2
agent1
bad3
agent1
Agent#1234

3
IN
has $D/b.out "Too many wrong passwords" "third failure locks the account"
has $D/b.out "This account is locked" "locked even with the correct password"

echo "== 3. administrator unlocks, agent sets own password"
run $D/c.out <<'IN'
1
admin
Admin#2026x
11
1
4
agent1
7
14
3
IN
has $D/c.out "LOCKED" "staff list shows the locked account"
has $D/c.out "Account 'agent1' unlocked" "administrator unlocked it"

echo "== 4. reservation agent: booking, waiting list, promotion, seat change, undo, reports, routes"
run $D/d.out <<'IN'
1
agent1
Agent#1234
Agent#9999
Agent#9999
2
TEST-1
Ali Khan
12345-1234567-1
1
2
TEST-1
Sara Ahmed
1234512345672
3
2
TEST-1
Hamza Ali
1234512345673
2
y
2
TEST-1
Ali Again
1234512345671
3
B001
y
4
2
B003
5
B003
2
2
TEST-1
Zed Zed
1234512345679
1
n
2
PK-106
Zara Khan
1234512345674
1
5
B004
10
8
7
1
TEST-1
n
2
n
3
6
1
Quetta
Dubai
10

3
IN
has $D/d.out "Welcome, agent1 (Reservation Agent)" "agent signed in after forced change"
has $D/d.out "Booking ID : B001" "first booking is B001"
has $D/d.out "Fare       : Rs 10000" "economy fare = base price"
has $D/d.out "Fare       : Rs 20000" "first class fare = 2 x base price"
has $D/d.out "This flight is FULL" "full flight detected"
has $D/d.out "ADDED TO WAITING LIST" "passenger put on the waiting list"
has $D/d.out "already has a booking" "duplicate CNIC on the same flight refused"
has $D/d.out "Hamza Ali (B003) is now CONFIRMED on seat 1" "waiting passenger promoted into the freed seat"
has $D/d.out "is taken by" "seat change into an occupied seat refused"
has $D/d.out "moved from seat 1 to seat 10" "seat change works"
has $D/d.out "Undoing booking B004" "undo reverses the last booking"
has $D/d.out "FLIGHT MANIFEST  TEST-1" "manifest printed"
has $D/d.out "FLIGHT OCCUPANCY" "occupancy printed"
has $D/d.out "Quetta --[PK-105]--> Karachi --[PK-103]--> Dubai" "cheapest route found"
has $D/d.out "Total cost (Economy): Rs 77000" "route cost is correct"
hasnt $D/d.out "Gate operations" "agent menu hides gate operations"
hasnt $D/d.out "Staff administration" "agent menu hides staff administration"
hasnt $D/d.out "Revenue report" "agent cannot see revenue"
hasnt $D/d.out "Add a flight" "agent cannot add flights"

echo "== 5. gate agent: check-in, priority boarding, departure"
run $D/e.out <<'IN'
1
gate1
Gate#1234
Gate#9999
Gate#9999
3
B002
3
B003
3
B777
4
1
TEST-1
y
4
2
TEST-1
y
4
3
3
B002
7

3
IN
has $D/e.out "Sara Ahmed checked in on TEST-1, seat 2" "check-in works"
has $D/e.out "No booking with that ID" "unknown booking handled"
has $D/e.out "Start boarding?" "boarding asks for confirmation (closes sales)"
has $D/e.out "1. Sara Ahmed" "First Class boards first"
has $D/e.out "2. Hamza Ali" "Business boards second"
has $D/e.out "departed with 2 passenger(s)" "flight marked departed"
has $D/e.out "has already departed" "no check-in after departure"
hasnt $D/e.out "Book a ticket" "gate menu hides booking"
hasnt $D/e.out "Revenue report" "gate cannot see revenue"

echo "== 6. closed flight cannot be sold or changed"
run $D/f.out <<'IN'
1
agent1
Agent#9999
2
TEST-1
3
B002
y
10

3
IN
has $D/f.out "Sales are closed: flight TEST-1 is Departed" "booking refused after departure"
has $D/f.out "already departed" "cancel refused after departure"

echo "== 7. administrator: revenue, audit trail, restart persistence"
run $D/g.out <<'IN'
1
admin
Admin#2026x
9
3
n
4
12
200
4
2
B002
2
PK-106
Nina Shah
1234512345675
1
15
IN
has $D/g.out "TOTAL REVENUE: Rs 35000 from 2 ticket(s)" "revenue = 20000 + 15000 (cancelled booking not counted)"
has $D/g.out "| BOOK |" "audit: bookings recorded"
has $D/g.out "| CANCEL |" "audit: cancellations recorded"
has $D/g.out "| PROMOTE |" "audit: waiting-list promotion recorded"
has $D/g.out "| UNDO |" "audit: undo recorded"
has $D/g.out "| SEAT_CHANGE |" "audit: seat change recorded"
has $D/g.out "| BOARD |" "audit: boarding recorded"
has $D/g.out "| DEPART |" "audit: departure recorded"
has $D/g.out "| LOCKOUT |" "audit: lock-out recorded"
has $D/g.out "| LOGIN_FAILED |" "audit: failed sign-in recorded"
has $D/g.out "| STAFF_ADD |" "audit: account creation recorded"
has $D/g.out "| gate1 | CHECKIN |" "audit shows WHICH staff member acted"
has $D/g.out "Booking B002: Sara Ahmed" "booking survived a restart"
has $D/g.out "boarded" "boarded status survived a restart"
has $D/g.out "Booking ID : B005" "booking numbers continue after restart (B004 was undone, not reused)"
test -f "$D/flights.txt.bak" && ok "backup copy of flights kept" || bad "backup copy of flights kept"
test -f "$D/passengers.txt" && ok "passenger file written" || bad "passenger file written"

echo "== 8. input closed unexpectedly (window closed): data saved, session logged out"
printf '1\nagent1\nAgent#9999\n2\nPK-106\nOmar Raza\n1234512345676\n1\n' | "$BIN" "$D" > $D/h.out 2>&1
has $D/h.out "Input closed - saving and exiting" "end of input handled"
grep -qF "Omar Raza" "$D/passengers.txt" && ok "booking made just before the crash was saved" || bad "booking made just before the crash was saved"
tail -n 3 "$D/audit.log" | grep -qF "LOGOUT | input closed" && ok "audit records the interrupted session" || bad "audit records the interrupted session"

echo "== 9. administrator edits a flight: capacity increase promotes the waiting list; unsafe changes refused"
rm -f "$D/passengers.txt"
run $D/i.out <<'IN'
1
admin
Admin#2026x
2
PK-101
A One
1111111111111
1
2
PK-101
B Two
1111111111112
1
2
PK-101
C Three
1111111111113
1
2
PK-101
D Four
1111111111114
1
y
2
PK-101
E Five
1111111111115
1
y
1
3
PK-101

4

3
PK-101

2

4
PK-101
PK-101
6
15
IN
grep -qE "D Four \(B[0-9]+\) is now CONFIRMED on seat 4" "$D/i.out" && ok "raising capacity promotes the first waiting passenger" || bad "raising capacity promotes the first waiting passenger"
has $D/i.out "Cannot go below seat 4" "cannot cut capacity below an occupied seat"
has $D/i.out "PERMANENTLY deleted" "removing a flight with bookings warns clearly"
has $D/i.out "Flight PK-101 removed (5 booking(s) deleted)" "removal needs the flight ID typed again, then works"
grep -qF "FLIGHT_EDIT" "$D/audit.log" && grep -qF "FLIGHT_REMOVE" "$D/audit.log" && ok "audit: flight edit and removal recorded" || bad "audit: flight edit and removal recorded"

echo "== 10. passenger accounts: register, browse, book, own bookings only, waiting list, no sort / tree menus"
D2=$(mktemp -d)
trap 'rm -rf "$D" "$D2"' EXIT
cat > "$D2/flights.txt" <<'F'
# flightId,origin,destination,price,seats,departure,status
PK-201,Quetta,Islamabad,18000,1,09:00,0
PK-202,Islamabad,Karachi,15000,5,07:30,0
PK-203,Karachi,Dubai,55000,2,11:00,0
PK-204,Quetta,Karachi,22000,3,12:00,1
F
"$BIN" "$D2" > $D/p.out 2>&1 <<'IN'
admin
Admin#2026x
Admin#2026x
2
alice
Passw0rd1
Passw0rd1
1
2
Quetta
Islamabad
3
PK-201
Alice Khan
1234512345671
1
y
4
9
2
bob
Passw0rd2
Passw0rd2
3
PK-201
Bob Ali
1234512345672
2
y
5
B001
4
9
1
alice
Passw0rd1
5
B001
y
4
9
1
bob
Passw0rd2
4
6
B002
7
Islamabad
Dubai
10
IN
has $D/p.out "Account created. Welcome, alice (Passenger)" "passenger can register"
has $D/p.out "Available flights (cheapest first)" "passenger sees available flights"
has $D/p.out "PK-202" "open flight is listed for the passenger"
hasnt $D/p.out "PK-204" "flight that is already boarding is hidden from passengers"
has $D/p.out "Flights from Quetta to Islamabad" "passenger can search by route"
has $D/p.out "BOOKING CONFIRMED" "passenger booked a ticket"
has $D/p.out "ADDED TO WAITING LIST" "second passenger joins the waiting list of the full flight"
has $D/p.out "was found on your account" "a passenger cannot cancel someone else's booking"
has $D/p.out "Waiting list" "my bookings shows the waiting-list entry"
has $D/p.out "You have no bookings yet" "cancelled booking disappears from my bookings"
has $D/p.out "Confirmed" "waiting-list passenger was promoted to a confirmed seat"
has $D/p.out "checked in on PK-201" "passenger can check in their own booking"
has $D/p.out "Total cost (Economy): Rs 70000" "passenger can find the cheapest route"
hasnt $D/p.out "Flights (view / manage)" "passenger menu has no staff screens"
hasnt $D/p.out "Audit log" "passenger menu has no audit log"
grep -qE 'B002,.*,bob$' "$D2/passengers.txt" && ok "booking owner is saved in the data file" || bad "booking owner is saved in the data file"
hasnt $D2/staff.txt "Passw0rd1" "passenger password is not stored in plain text"

"$BIN" "$D2" > $D/q.out 2>&1 <<'IN'
1
admin
Admin#2026x
1
1
5
11
1
7
14
3
IN
has $D/q.out "Passenger" "administrator can see passenger accounts"
hasnt $D/q.out "Sort by" "no sort-key menu when viewing flights"
hasnt $D/q.out "Algorithm:" "no sort-algorithm menu when viewing flights"
hasnt $D/q.out "AVL tree structure" "no AVL tree display option"

echo
echo "End-to-end result: $pass passed, $fail failed"
[ $fail -eq 0 ]
