#include "AirlineSystem.h"

// Usage:  airline [data-folder]      (default folder: data)
int main(int argc, char* argv[]) {
    AirlineSystem system(argc > 1 ? argv[1] : "data");
    system.run();
    return 0;
}
