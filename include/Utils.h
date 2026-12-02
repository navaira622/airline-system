#pragma once
#include <string>
using namespace std;

// Thrown when the input stream ends (Ctrl+Z / Ctrl+D) so the program can save and quit.
struct InputClosed {};

namespace Utils {
    string trim(const string& s);
    string toUpper(const string& s);
    string normalizeCity(const string& s);     // "  islamabad " -> "Islamabad"
    string digitsOnly(const string& s);        // "12345-1234567-1" -> "1234512345671"
    string removeCommas(const string& s);      // commas would break our CSV files

    // All input functions keep asking until the answer is valid.
    string readLine(const string& prompt);                       // may be empty
    string readNonEmpty(const string& prompt);
    int readInt(const string& prompt, int lo, int hi);
    double readPositiveDouble(const string& prompt);
    bool readYesNo(const string& prompt);
    string readCnic(const string& prompt);                       // 13 digits, dashes allowed
    void pause();

    // ---- additions for the staff system ----
    string readName(const string& prompt);                       // letters, spaces . ' - (max 40)
    string readTime(const string& prompt);                       // HH:MM, 24 hour
    bool isValidTime(const string& s);
    string readPassword(const string& prompt);                   // hidden when typed on a terminal
    bool passwordStrongEnough(const string& pw, string& problem);// >= 8 chars, a letter and a digit
    bool isValidUsername(const string& s);                       // 3-20 of a-z 0-9 _
    string toLower(const string& s);
    string timestamp();                                          // "2026-11-28 14:05:09"
    long long nowSeconds();
    bool ensureDir(const string& path);
    // Crash-safe save: caller writes <target>.tmp, then calls this. It keeps the previous
    // version as <target>.bak and replaces <target> with the temporary file.
    bool commitFile(const string& tmpPath, const string& target);
}
