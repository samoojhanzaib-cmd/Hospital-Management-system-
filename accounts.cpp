// accounts.cpp
// Password rules and checking a login.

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
    if (password.find(' ') != string::npos) {
        error = "Password cannot contain spaces.";
        return false;
    }
    // The password is saved in a '|' separated file, so '|' is not allowed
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

    // Both boxes have to be filled in
    if (name.empty()) {
        if (role == ROLE_ADMIN) {
            error = "Please enter the username.";
        } else {
            error = "Please enter your ID.";
        }
        return false;
    }
    if (password.empty()) {
        error = "Please enter the password.";
        return false;
    }

    // The admin has one fixed username and password
    if (role == ROLE_ADMIN) {
        if (name != ADMIN_USERNAME || password != ADMIN_PASSWORD) {
            error = "Wrong username or password.";
            return false;
        }
        return true;
    }

    // Doctors and patients log in with their ID number
    int number;
    if (!parseInteger(name, number) || number <= 0) {
        error = "ID must be a whole number greater than zero.";
        return false;
    }

    // Look the person up, then compare the password with the saved one.
    // findDoctor() and findPatient() give a pointer to the record, or
    // nullptr if nobody has that ID. -> reads a field through the pointer.
    if (role == ROLE_DOCTOR) {
        Doctor* doctor = findDoctor(number);
        if (doctor == nullptr) {
            error = "No doctor with ID " + to_string(number) + " exists.";
            return false;
        }
        if (doctor->password != password) {
            error = "Wrong password.";
            return false;
        }
    } else {
        Patient* patient = findPatient(number);
        if (patient == nullptr) {
            error = "No patient with ID " + to_string(number) + " exists.";
            return false;
        }
        if (patient->password != password) {
            error = "Wrong password.";
            return false;
        }
    }

    id = number;
    return true;
}
