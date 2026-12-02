#pragma once
#include <string>
using namespace std;

// Append-only record of who did what and when (data/audit.log).
//   2026-11-28 14:05:09 | agent1 | BOOK | B004 Ali Khan on PK-101 seat 2 Economy Rs 18000
// Every line is written and flushed immediately, so a crash cannot lose the history.
class AuditLog {
private:
    string path;
    bool lastWriteOk;
    static string clean(const string& s);        // no new lines, no '|' in the fields

public:
    explicit AuditLog(const string& filePath);
    void record(const string& user, const string& action, const string& detail);
    // The last n lines, oldest first, kept in a circular array. Returns how many were read.
    int readLast(int n, string out[], int maxOut) const;
    bool lastWriteWorked() const;
    const string& getPath() const;
};
