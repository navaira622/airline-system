#include "AirlineSystem.h"
#include "Utils.h"
#include <iostream>
#include <iomanip>
using namespace std;
using namespace Utils;

// ---------------------------------------------------------------- sign in
// First start only: there are no accounts yet, so the person installing the system creates the
// administrator account (their own user ID and password). No default password exists.
bool AirlineSystem::firstTimeSetup() {
    cout << "\n==========================================\n"
         << "      AIRLINE MANAGEMENT SYSTEM\n"
         << "           First-time setup\n"
         << "==========================================\n"
         << " No accounts exist yet. Create the administrator account.\n";
    string name;
    while (true) {
        name = toLower(readLine("Administrator user ID (3-20 of a-z, 0-9, _; empty to quit): "));
        if (name.empty()) return false;
        if (!isValidUsername(name)) { cout << "  Use 3-20 characters: lower-case letters, digits and _ only.\n"; continue; }
        break;
    }
    cout << "Password rules: at least 8 characters, with a letter and a digit.\n";
    string pw;
    while (true) {
        pw = readPassword("Choose a password: ");
        string problem;
        if (!passwordStrongEnough(pw, problem)) { cout << "  " << problem << "\n"; continue; }
        if (pw != readPassword("Repeat password: ")) { cout << "  The two entries do not match.\n"; continue; }
        break;
    }
    staff.add(name, ROLE_ADMIN, pw, false);
    audit.record(name, "FIRST_RUN", "administrator account created");
    staff.save(staffFile());
    firstRun = false;
    cout << "\nAdministrator account '" << name << "' created. Please sign in.\n";
    return true;
}

// Start screen: sign in with an existing account, create a (passenger) account, or exit.
bool AirlineSystem::loginScreen() {
    if (firstRun && !firstTimeSetup()) return false;
    while (true) {
        cout << "\n==========================================\n"
             << "      AIRLINE MANAGEMENT SYSTEM\n"
             << "==========================================\n"
             << " 1. Sign in\n"
             << " 2. Create account\n"
             << " 3. Exit\n"
             << "------------------------------------------\n";
        int c = readInt("Enter your choice: ", 1, 3);
        if (c == 3) return false;
        if (c == 2) { if (registerPassengerUI()) return true; continue; }
        if (signInUI()) return true;
    }
}

bool AirlineSystem::signInUI() {
    cout << "\n--- Sign in ---\n";
    while (true) {
        string user = readLine("User ID (empty to go back): ");
        if (user.empty()) return false;
        string pw = readPassword("Password: ");

        StaffAccount* a = nullptr;
        int minutes = 0;
        AuthResult r = staff.authenticate(user, pw, nowSeconds(), a, minutes);
        string attempted = toLower(user);

        if (r == AUTH_OK) {
            current = a;
            logAction("LOGIN", "role=" + roleName(a->role));
            if (a->mustChange) {
                cout << "\nYour password must be changed before you continue.\n";
                if (!forcePasswordChange()) {           // user gave up: sign out again
                    logAction("LOGOUT", "password change not completed");
                    current = nullptr;
                    staff.save(staffFile());
                    continue;
                }
            }
            staff.save(staffFile());
            cout << "\nWelcome, " << current->username << " (" << roleName(current->role) << ").\n";
            return true;
        }
        if (r == AUTH_LOCKED) {
            audit.record(attempted, "LOGIN_BLOCKED", "account is locked");
            cout << "This account is locked. Try again in about " << minutes
                 << " minute(s) or ask an administrator to unlock it.\n";
        } else if (r == AUTH_JUST_LOCKED) {
            audit.record(attempted, "LOCKOUT", "too many wrong passwords");
            cout << "Too many wrong passwords. The account is locked for " << minutes << " minutes.\n";
        } else if (r == AUTH_DISABLED) {
            audit.record(attempted, "LOGIN_BLOCKED", "account is disabled");
            cout << "This account has been disabled. Contact an administrator.\n";
        } else {
            audit.record(attempted, "LOGIN_FAILED", "wrong ID or password");
            cout << "Invalid user ID or password.\n";
        }
        staff.save(staffFile());                         // failed-attempt counters must survive a restart
    }
}

// Self-registration: anyone can create a PASSENGER account. Staff accounts can only be created
// by an administrator, so registration can never produce extra privileges.
bool AirlineSystem::registerPassengerUI() {
    cout << "\n--- Create account ---\n";
    string name;
    while (true) {
        name = toLower(readLine("Choose a user ID (3-20 of a-z, 0-9, _; empty to cancel): "));
        if (name.empty()) return false;
        if (!isValidUsername(name)) { cout << "  Use 3-20 characters: lower-case letters, digits and _ only.\n"; continue; }
        if (staff.find(name)) { cout << "  That user ID is already taken.\n"; continue; }
        break;
    }
    cout << "Password rules: at least 8 characters, with a letter and a digit. Empty entry cancels.\n";
    string pw;
    while (true) {
        pw = readPassword("Choose a password: ");
        if (pw.empty()) return false;
        string problem;
        if (!passwordStrongEnough(pw, problem)) { cout << "  " << problem << "\n"; continue; }
        string again = readPassword("Repeat password: ");
        if (pw != again) { cout << "  The two entries do not match.\n"; continue; }
        break;
    }
    if (!staff.add(name, ROLE_USER, pw, false)) { cout << "Could not create the account.\n"; return false; }
    StaffAccount* a = staff.find(name);
    current = a;
    logAction("REGISTER", "passenger account created");
    staff.save(staffFile());
    cout << "\nAccount created. Welcome, " << a->username << " (" << roleName(a->role) << ").\n";
    return true;
}

bool AirlineSystem::forcePasswordChange() {
    cout << "Password rules: at least 8 characters, with a letter and a digit. Empty entry cancels.\n";
    while (true) {
        string p1 = readPassword("New password: ");
        if (p1.empty()) return false;
        string problem;
        if (!passwordStrongEnough(p1, problem)) { cout << "  " << problem << "\n"; continue; }
        if (staff.passwordMatches(current, p1)) { cout << "  The new password must be different from the old one.\n"; continue; }
        string p2 = readPassword("Repeat new password: ");
        if (p1 != p2) { cout << "  The two entries do not match.\n"; continue; }
        staff.setPassword(current, p1, false);
        logAction("PASSWORD_CHANGE", "password changed");
        staff.save(staffFile());
        cout << "Password changed.\n";
        return true;
    }
}

void AirlineSystem::changeOwnPasswordUI() {
    cout << "\n--- Change my password ---\n";
    bool ok = false;
    for (int tries = 0; tries < 3 && !ok; tries++) {
        string old = readPassword("Current password: ");
        if (old.empty()) return;
        if (staff.passwordMatches(current, old)) ok = true;
        else cout << "  Wrong password.\n";
    }
    if (!ok) { logAction("PASSWORD_CHANGE_FAILED", "wrong current password"); return; }
    forcePasswordChange();
}

// ---------------------------------------------------------------- staff administration
StaffAccount* AirlineSystem::askForStaff(const string& prompt) {
    string name = readLine(prompt);
    if (name.empty()) return nullptr;
    StaffAccount* a = staff.find(name);
    if (!a) cout << "  No account named '" << toLower(name) << "'.\n";
    return a;
}

void AirlineSystem::staffAdminMenu() {
    while (true) {
        cout << "\n--- Account Administration ---\n"
             << " 1. List accounts (staff and passengers)\n"
             << " 2. Create a staff account (temporary password)\n"
             << " 3. Reset a staff password\n"
             << " 4. Unlock an account\n"
             << " 5. Enable / disable an account\n"
             << " 6. Change a role\n"
             << " 7. Back\n";
        int c = readInt("Choice: ", 1, 7);
        if (c == 1) listStaffUI();
        else if (c == 2) addStaffUI();
        else if (c == 3) resetPasswordUI();
        else if (c == 4) unlockStaffUI();
        else if (c == 5) toggleActiveUI();
        else if (c == 6) changeRoleUI();
        else return;
    }
}

void AirlineSystem::listStaffUI() {
    int n = staff.size();
    StaffAccount** list = new StaffAccount*[n > 0 ? n : 1];
    staff.toArray(list, n);
    long long now = nowSeconds();
    cout << "\n  " << left << setw(22) << "Staff ID" << setw(20) << "Role" << "Status\n  " << string(56, '-') << "\n";
    for (int i = 0; i < n; i++) {
        StaffAccount* a = list[i];
        string status = !a->active ? "Disabled" : (a->lockedUntil > now ? "LOCKED" : (a->mustChange ? "Must change password" : "Active"));
        cout << "  " << left << setw(22) << a->username << setw(20) << roleName(a->role) << status << "\n";
    }
    delete[] list;
}

void AirlineSystem::addStaffUI() {
    string name;
    while (true) {
        name = toLower(readLine("New user ID (3-20 of a-z, 0-9, _; empty to cancel): "));
        if (name.empty()) return;
        if (!isValidUsername(name)) { cout << "  Use 3-20 characters: lower-case letters, digits and _ only.\n"; continue; }
        if (staff.find(name)) { cout << "  That staff ID already exists.\n"; continue; }
        break;
    }
    cout << "Role: 1) Reservation Agent  2) Gate Agent  3) Administrator\n";
    int role = readInt("Choice: ", 1, 3);
    string pw;
    while (true) {
        pw = readPassword("Temporary password: ");
        string problem;
        if (passwordStrongEnough(pw, problem)) break;
        cout << "  " << problem << "\n";
    }
    staff.add(name, role, pw, true);
    logAction("STAFF_ADD", name + " as " + roleName(role));
    staff.save(staffFile());
    cout << "Account '" << name << "' (" << roleName(role) << ") created with a temporary password.\n"
         << "Give it to them; they must choose their own new password at first sign-in.\n";
}

void AirlineSystem::resetPasswordUI() {
    StaffAccount* a = askForStaff("Staff ID to reset: ");
    if (!a) return;
    if (a->role == ROLE_USER) {
        cout << "A passenger's password belongs to the passenger; an administrator cannot set it.\n"
                "You can unlock or disable the account instead.\n";
        return;
    }
    string pw;
    while (true) {
        pw = readPassword("New temporary password: ");
        string problem;
        if (passwordStrongEnough(pw, problem)) break;
        cout << "  " << problem << "\n";
    }
    staff.setPassword(a, pw, true);
    staff.unlock(a);
    logAction("PASSWORD_RESET", a->username);
    staff.save(staffFile());
    cout << "Password reset. " << a->username << " must choose a new one at the next sign-in.\n";
}

void AirlineSystem::unlockStaffUI() {
    StaffAccount* a = askForStaff("Staff ID to unlock: ");
    if (!a) return;
    staff.unlock(a);
    logAction("UNLOCK", a->username);
    staff.save(staffFile());
    cout << "Account '" << a->username << "' unlocked.\n";
}

void AirlineSystem::toggleActiveUI() {
    StaffAccount* a = askForStaff("Staff ID: ");
    if (!a) return;
    if (a == current) { cout << "You cannot disable your own account.\n"; return; }
    if (a->active && a->role == ROLE_ADMIN && staff.activeAdmins() <= 1) {
        cout << "That is the last active administrator and cannot be disabled.\n"; return;
    }
    a->active = !a->active;
    logAction(a->active ? "STAFF_ENABLE" : "STAFF_DISABLE", a->username);
    staff.save(staffFile());
    cout << "Account '" << a->username << "' is now " << (a->active ? "ENABLED" : "DISABLED") << ".\n";
}

void AirlineSystem::changeRoleUI() {
    StaffAccount* a = askForStaff("Staff ID: ");
    if (!a) return;
    if (a == current) { cout << "You cannot change your own role.\n"; return; }
    if (a->role == ROLE_USER) { cout << "Passenger accounts cannot change role.\n"; return; }
    cout << a->username << " is currently a " << roleName(a->role) << ".\n"
         << "New role: 1) Reservation Agent  2) Gate Agent  3) Administrator\n";
    int role = readInt("Choice: ", 1, 3);
    if (a->role == ROLE_ADMIN && role != ROLE_ADMIN && a->active && staff.activeAdmins() <= 1) {
        cout << "That is the last active administrator.\n"; return;
    }
    string before = roleName(a->role);
    a->role = role;
    logAction("ROLE_CHANGE", a->username + ": " + before + " -> " + roleName(role));
    staff.save(staffFile());
    cout << a->username << " is now a " << roleName(role) << ".\n";
}

void AirlineSystem::auditUI() {
    int n = readInt("How many recent entries to show (1-200): ", 1, 200);
    string* lines = new string[n];
    int got = audit.readLast(n, lines, n);
    if (got == 0) cout << "The audit log is empty.\n";
    else {
        cout << "\n  Time                 | Staff        | Action          | Details\n  " << string(88, '-') << "\n";
        for (int i = 0; i < got; i++) cout << "  " << lines[i] << "\n";
    }
    delete[] lines;
}
