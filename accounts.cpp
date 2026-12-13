#include "accounts.h"
#include "database.h"

bool isValidPassword(const string& password, string& error)
{
    int length = (int)password.length();
    if (length == 0) {
        error = "Password cannot be empty.";
        return false;
    }
    if (length < MIN_PASSWORD_LENGTH || length > MAX_PASSWORD_LENGTH) {
        error = "Password must be " + to_string(MIN_PASSWORD_LENGTH) + " to " +
                to_string(MAX_PASSWORD_LENGTH) + " characters long.";
        return false;
    }
    for (int i = 0; i < length; i++) {
        if (password[i] == ' ') {
            error = "Password cannot contain spaces.";
            return false;
        }
    }
    if (hasSeparator(password)) {
        error = "Password cannot contain the '|' character.";
        return false;
    }
    return true;
}

bool checkLogin(int role, const string& user, const string& password, int& id, string& error)
{
    string name = trim(user);
    id = 0;

    if (name.empty()) {
        error = (role == ROLE_ADMIN) ? "Please enter the username."
                                     : "Please enter your ID.";
        return false;
    }
    if (password.empty()) {
        error = "Please enter the password.";
        return false;
    }

    if (role == ROLE_ADMIN) {
        if (name != ADMIN_USERNAME || password != ADMIN_PASSWORD) {
            error = "Wrong username or password.";
            return false;
        }
        return true;
    }

    int number;
    if (!parseInteger(name, number) || number <= 0) {
        error = "ID must be a whole number greater than zero.";
        return false;
    }

    if (role == ROLE_DOCTOR) {
        int index = findDoctorIndex(number);
        if (index == -1) {
            error = "No doctor with ID " + to_string(number) + " exists.";
            return false;
        }
        if (doctors[index].password != password) {
            error = "Wrong password.";
            return false;
        }
    } else {
        int index = findPatientIndex(number);
        if (index == -1) {
            error = "No patient with ID " + to_string(number) + " exists.";
            return false;
        }
        if (patients[index].password != password) {
            error = "Wrong password.";
            return false;
        }
    }

    id = number;
    return true;
}
