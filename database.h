#ifndef DATABASE_H
#define DATABASE_H

// database.h
// This is our "database". All the records are kept in three global arrays,
// and each array has a counter that says how many places are in use.
//
// The arrays are loaded from three text files when the program starts, and
// a file is written again every time something in it changes. That way
// nothing is lost when the program is closed.
//
// Each line in a file is one record, and the fields are separated by '|':
//   patients.txt      id|name|age|disease|password
//   doctors.txt       id|name|specialization|phone|password
//   appointments.txt  id|patientId|doctorId|date|time|status
// We use '|' instead of spaces so that names like "Dr. Sara Malik" stay
// in one field.

#include "data.h"

// The arrays themselves are created in database.cpp. "extern" just tells
// the other files that they exist.
extern Patient patients[MAX_PATIENTS];
extern int patientCount;

extern Doctor doctors[MAX_DOCTORS];
extern int doctorCount;

extern Appointment appointments[MAX_APPOINTMENTS];
extern int appointmentCount;

const char FIELD_SEPARATOR = '|';

// The folder the three .txt files are kept in (main.cpp sets this to the
// folder the program is in).
void setDataFolder(const string& folder);

// Loads all three files into the arrays. On the very first run there are
// no files yet, so it fills in some sample records instead and saves them.
// Returns how many lines had to be skipped because they were damaged. A file
// with damaged lines is copied first (e.g. to patients_backup.txt).
int loadAllData();

// Write one array back to its file. They return false if the file could
// not be written.
bool savePatients();
bool saveDoctors();
bool saveAppointments();

// Find a record by its ID. They return its position in the array, or -1
// if there is no record with that ID.
int findPatientIndex(int id);
int findDoctorIndex(int id);
int findAppointmentIndex(int id);

// Small text helpers that the other files use for checking input
string trim(const string& text);                 // removes spaces at both ends
bool isBlank(const string& text);                // empty or only spaces
bool containsIgnoreCase(const string& text, const string& query);
bool hasSeparator(const string& text);           // true if text has a '|' in it
bool parseInteger(const string& text, int& value);
bool isValidDate(const string& date);            // a real date as YYYY-MM-DD
bool isValidTime(const string& time);            // a real time as HH:MM
bool isValidPhone(const string& phone);          // 7 to 15 digits

#endif // DATABASE_H
