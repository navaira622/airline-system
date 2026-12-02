#include "AuditLog.h"
#include "Utils.h"
#include <fstream>
using namespace std;

AuditLog::AuditLog(const string& filePath) : path(filePath), lastWriteOk(true) {}

string AuditLog::clean(const string& s) {
    string r = s;
    for (size_t i = 0; i < r.length(); i++)
        if (r[i] == '\n' || r[i] == '\r' || r[i] == '|') r[i] = ' ';
    return r;
}

void AuditLog::record(const string& user, const string& action, const string& detail) {
    ofstream out(path.c_str(), ios::app);
    if (!out) { lastWriteOk = false; return; }
    out << Utils::timestamp() << " | " << clean(user.empty() ? string("-") : user) << " | "
        << clean(action) << " | " << clean(detail) << "\n";
    out.flush();
    lastWriteOk = (bool)out;
}

int AuditLog::readLast(int n, string out[], int maxOut) const {
    if (n < 1) return 0;
    if (n > maxOut) n = maxOut;
    ifstream in(path.c_str());
    if (!in) return 0;
    string* ring = new string[n];            // circular buffer: only the newest n lines survive
    int total = 0;
    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        ring[total % n] = line;
        total++;
    }
    int have = total < n ? total : n;
    int start = total < n ? 0 : total % n;
    for (int i = 0; i < have; i++) out[i] = ring[(start + i) % n];
    delete[] ring;
    return have;
}

bool AuditLog::lastWriteWorked() const { return lastWriteOk; }
const string& AuditLog::getPath() const { return path; }
