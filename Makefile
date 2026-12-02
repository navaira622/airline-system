CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -g -Iinclude
SRC = main.cpp $(wildcard src/*.cpp)
# everything except main.cpp and the menu/UI layer is needed by the unit tests
TESTSRC = tests/test_structures.cpp src/FlightTree.cpp src/PassengerList.cpp src/Waitlist.cpp \
          src/BoardingHeap.cpp src/PassengerHash.cpp src/UndoStack.cpp src/Sorting.cpp src/Graph.cpp \
          src/StaffRegistry.cpp src/AuditLog.cpp src/Utils.cpp src/FileManager.cpp

airline: $(SRC) $(wildcard include/*.h)
	$(CXX) $(CXXFLAGS) $(SRC) -o airline

run: airline
	./airline

test: $(TESTSRC) $(wildcard include/*.h)
	$(CXX) $(CXXFLAGS) $(TESTSRC) -o run_tests
	./run_tests

e2e: airline
	bash tests/e2e.sh

check: test e2e

clean:
	rm -f airline airline.exe run_tests run_tests.exe

web: server/web_server.cpp $(wildcard src/*.cpp)
	$(CXX) $(CXXFLAGS) $^ -o server
	./server
