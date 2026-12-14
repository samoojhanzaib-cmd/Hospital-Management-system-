#ifndef ACCOUNTS_H
#define ACCOUNTS_H

// accounts.h
// Logging in. There are three kinds of user:
//   Admin    - one fixed account that manages everything
//   Doctor   - logs in with their Doctor ID and password
//   Patient  - logs in with their Patient ID and password
// Doctor and patient passwords are stored with their records in
// doctors.txt and patients.txt. The admin sets them.

#include "data.h"

// Which kind of user is logging in. These are also the order of the
// choices in the "Log in as" box.
const int ROLE_ADMIN = 0;
const int ROLE_DOCTOR = 1;
const int ROLE_PATIENT = 2;

const string ADMIN_USERNAME = "admin";
const string ADMIN_PASSWORD = "admin123";

const int MIN_PASSWORD_LENGTH = 4;
const int MAX_PASSWORD_LENGTH = 20;

// Checks a new password: 4 to 20 characters, no spaces and no '|'
bool isValidPassword(const string& password, string& error);

// Checks a login. 'user' is the admin username, or a doctor's/patient's ID.
// If it is correct, it returns true and puts that person's ID in 'id'
// (0 for the admin). If not, it returns false with a message in 'error'.
bool checkLogin(int role, const string& user, const string& password, int& id, string& error);

#endif // ACCOUNTS_H
