#ifndef ACCOUNTS_H
#define ACCOUNTS_H

// Logging in. There are three kinds of user:
//   admin    one fixed account that manages everything
//   doctor   logs in with their Doctor ID and password
//   patient  logs in with their Patient ID and password
// Doctor and patient passwords are saved with their records
// (doctors.txt / patients.txt) and are set by the admin.

#include "data.h"

const int ROLE_ADMIN = 0;
const int ROLE_DOCTOR = 1;
const int ROLE_PATIENT = 2;

const string ADMIN_USERNAME = "admin";
const string ADMIN_PASSWORD = "admin123";

const int MIN_PASSWORD_LENGTH = 4;
const int MAX_PASSWORD_LENGTH = 20;

// Checks a new password: 4 to 20 characters, no spaces and no '|'
bool isValidPassword(const string& password, string& error);

// Checks a login. 'user' is the admin username, or a Doctor/Patient ID.
// On success returns true and puts the doctor's or patient's ID in 'id'
// (0 for the admin). On failure returns false with a message in 'error'.
bool checkLogin(int role, const string& user, const string& password, int& id, string& error);

#endif // ACCOUNTS_H
