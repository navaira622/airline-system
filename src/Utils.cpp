#include "Utils.h"
#include <iostream>
#include <cstdlib>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <sys/stat.h>
#ifdef _WIN32
  #include <direct.h>
  #include <conio.h>
  #include <io.h>
#else
  #include <termios.h>
  #include <unistd.h>
#endif
using namespace std;

namespace Utils {

string trim(const string& s) {
    int a = 0, b = (int)s.length() - 1;
    while (a <= b && (s[a] == ' ' || s[a] == '\t' || s[a] == '\r' || s[a] == '\n')) a++;
    while (b >= a && (s[b] == ' ' || s[b] == '\t' || s[b] == '\r' || s[b] == '\n')) b--;
    return s.substr(a, b - a + 1);
}

string toUpper(const string& s) {
    string r = s;
    for (size_t i = 0; i < r.length(); i++)
        if (r[i] >= 'a' && r[i] <= 'z') r[i] = r[i] - 'a' + 'A';
    return r;
}

string normalizeCity(const string& s) {
    string r = trim(s);
    bool startOfWord = true;
    for (size_t i = 0; i < r.length(); i++) {
        if (r[i] == ' ') { startOfWord = true; continue; }
        if (startOfWord && r[i] >= 'a' && r[i] <= 'z') r[i] = r[i] - 'a' + 'A';
        else if (!startOfWord && r[i] >= 'A' && r[i] <= 'Z') r[i] = r[i] - 'A' + 'a';
        startOfWord = false;
    }
    return r;
}

string digitsOnly(const string& s) {
    string r;
    for (size_t i = 0; i < s.length(); i++)
        if (s[i] >= '0' && s[i] <= '9') r += s[i];
    return r;
}

string removeCommas(const string& s) {
    string r = s;
    for (size_t i = 0; i < r.length(); i++)
        if (r[i] == ',') r[i] = ' ';
    return r;
}

string readLine(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) throw InputClosed();
    return trim(line);
}

string readNonEmpty(const string& prompt) {
    while (true) {
        string s = readLine(prompt);
        if (!s.empty()) return s;
        cout << "  This cannot be empty.\n";
    }
}

int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        string s = readLine(prompt);
        bool ok = !s.empty() && s.length() <= 9;
        size_t i = (ok && s[0] == '-') ? 1 : 0;
        if (i == s.length()) ok = false;
        for (; ok && i < s.length(); i++)
            if (s[i] < '0' || s[i] > '9') ok = false;
        if (ok) {
            int v = atoi(s.c_str());
            if (v >= lo && v <= hi) return v;
        }
        cout << "  Please enter a whole number from " << lo << " to " << hi << ".\n";
    }
}

double readPositiveDouble(const string& prompt) {
    while (true) {
        string s = readLine(prompt);
        bool ok = !s.empty() && s.length() <= 12;
        int dots = 0;
        for (size_t i = 0; ok && i < s.length(); i++) {
            if (s[i] == '.') dots++;
            else if (s[i] < '0' || s[i] > '9') ok = false;
        }
        if (ok && dots <= 1) {
            double v = atof(s.c_str());
            if (v > 0) return v;
        }
        cout << "  Please enter a positive number.\n";
    }
}

bool readYesNo(const string& prompt) {
    while (true) {
        string s = toUpper(readLine(prompt + " (y/n): "));
        if (s == "Y" || s == "YES") return true;
        if (s == "N" || s == "NO") return false;
        cout << "  Please type y or n.\n";
    }
}

string readCnic(const string& prompt) {
    while (true) {
        string d = digitsOnly(readLine(prompt));
        if (d.length() == 13) return d;
        cout << "  CNIC must have exactly 13 digits (e.g. 12345-1234567-1).\n";
    }
}

void pause() {
    readLine("\nPress Enter to continue...");
}

string toLower(const string& s) {
    string r = s;
    for (size_t i = 0; i < r.length(); i++)
        if (r[i] >= 'A' && r[i] <= 'Z') r[i] = r[i] - 'A' + 'a';
    return r;
}

string readName(const string& prompt) {
    while (true) {
        string s = readLine(prompt);
        bool ok = s.length() >= 2 && s.length() <= 40;
        bool hasLetter = false;
        for (size_t i = 0; ok && i < s.length(); i++) {
            char ch = s[i];
            bool letter = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
            if (letter) hasLetter = true;
            else if (ch != ' ' && ch != '.' && ch != '\'' && ch != '-') ok = false;
        }
        if (ok && hasLetter) return s;
        cout << "  Enter a name of 2-40 characters (letters, spaces, . ' - only).\n";
    }
}

bool isValidTime(const string& s) {
    if (s.length() != 5 || s[2] != ':') return false;
    for (int i = 0; i < 5; i++) {
        if (i == 2) continue;
        if (s[i] < '0' || s[i] > '9') return false;
    }
    int hh = (s[0] - '0') * 10 + (s[1] - '0');
    int mm = (s[3] - '0') * 10 + (s[4] - '0');
    return hh <= 23 && mm <= 59;
}

string readTime(const string& prompt) {
    while (true) {
        string s = readLine(prompt);
        if (isValidTime(s)) return s;
        cout << "  Use 24-hour time as HH:MM, for example 07:45 or 21:30.\n";
    }
}

bool isValidUsername(const string& s) {
    if (s.length() < 3 || s.length() > 20) return false;
    for (size_t i = 0; i < s.length(); i++) {
        char ch = s[i];
        bool ok = (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_';
        if (!ok) return false;
    }
    return true;
}

bool passwordStrongEnough(const string& pw, string& problem) {
    bool letter = false, digit = false;
    for (size_t i = 0; i < pw.length(); i++) {
        if ((pw[i] >= 'a' && pw[i] <= 'z') || (pw[i] >= 'A' && pw[i] <= 'Z')) letter = true;
        if (pw[i] >= '0' && pw[i] <= '9') digit = true;
        if (pw[i] == ',' || pw[i] == '\n' || pw[i] == '\r') { problem = "Password must not contain commas."; return false; }
    }
    if (pw.length() < 8)  { problem = "Password must be at least 8 characters."; return false; }
    if (pw.length() > 64) { problem = "Password must be at most 64 characters."; return false; }
    if (!letter || !digit) { problem = "Password must contain at least one letter and one digit."; return false; }
    return true;
}

// Reads a password and shows one '*' per typed character (so the length is visible).
// Backspace removes the last character and its '*'. Falls back to a plain line read when the
// input is not a terminal (scripted input / tests).
string readPassword(const string& prompt) {
    cout << prompt << flush;
    string pw;
#ifdef _WIN32
    if (_isatty(_fileno(stdin))) {
        int ch;
        while ((ch = _getch()) != '\r' && ch != '\n') {
            if (ch == 3) { cout << "\n"; throw InputClosed(); }          // Ctrl+C
            if (ch == 0 || ch == 224) { _getch(); continue; }            // arrow / function keys: ignore
            if (ch == '\b' || ch == 127) {
                if (!pw.empty()) { pw.erase(pw.length() - 1); cout << "\b \b" << flush; }
            } else if (ch >= 32 && ch < 127) {
                pw += (char)ch;
                cout << '*' << flush;
            }
        }
        cout << "\n";
        return pw;
    }
#else
    if (isatty(STDIN_FILENO)) {
        termios oldT;
        if (tcgetattr(STDIN_FILENO, &oldT) == 0) {
            termios newT = oldT;
            newT.c_lflag &= ~(tcflag_t)(ECHO | ICANON | ISIG);   // no echo, key by key, Ctrl+C arrives as a character
            newT.c_cc[VMIN] = 1;
            newT.c_cc[VTIME] = 0;
            tcsetattr(STDIN_FILENO, TCSANOW, &newT);
            bool closed = false;
            while (true) {
                char c;
                if (read(STDIN_FILENO, &c, 1) <= 0) { closed = true; break; }
                if (c == '\n' || c == '\r') break;
                if (c == 3 || (c == 4 && pw.empty())) { closed = true; break; }   // Ctrl+C / Ctrl+D
                if (c == 127 || c == '\b') {
                    if (!pw.empty()) { pw.erase(pw.length() - 1); cout << "\b \b" << flush; }
                } else if (c >= 32 && c < 127) {
                    pw += c;
                    cout << '*' << flush;
                }
            }
            tcsetattr(STDIN_FILENO, TCSANOW, &oldT);          // always restore the terminal
            cout << "\n";
            if (closed) throw InputClosed();
            return pw;
        }
    }
#endif
    // not a terminal (scripted input / tests): read the line normally
    if (!getline(cin, pw)) throw InputClosed();
    if (!pw.empty() && pw[pw.length() - 1] == '\r') pw.erase(pw.length() - 1);
    return pw;
}

long long nowSeconds() { return (long long)time(nullptr); }

string timestamp() {
    time_t t = time(nullptr);
    tm* lt = localtime(&t);
    char buf[32];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", lt);
    return string(buf);
}

bool ensureDir(const string& path) {
    struct stat st;
    if (stat(path.c_str(), &st) == 0) return (st.st_mode & S_IFDIR) != 0;
#ifdef _WIN32
    return _mkdir(path.c_str()) == 0;
#else
    return mkdir(path.c_str(), 0755) == 0;
#endif
}

bool commitFile(const string& tmpPath, const string& target) {
    {   // keep the previous version as target.bak (best effort)
        ifstream old(target.c_str(), ios::binary);
        if (old) {
            ofstream bak((target + ".bak").c_str(), ios::binary | ios::trunc);
            if (bak) bak << old.rdbuf();
        }
    }
    if (rename(tmpPath.c_str(), target.c_str()) != 0) {     // Windows refuses to overwrite
        remove(target.c_str());
        if (rename(tmpPath.c_str(), target.c_str()) != 0) return false;
    }
    return true;
}

} // namespace Utils
