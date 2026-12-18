#ifndef DATABASE_H
#define DATABASE_H

// database.h
// This is our "database". All the records are kept in three global arrays,
// and each array has a counter that says how many places are in use.
//
// The arrays are made with new[] while the program runs (dynamic memory).
// Each one starts with room for START_CAPACITY records, and when it is full
// we make a bigger one. So we never reserve memory we are not using.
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
// the other files that they exist. Each one is a pointer to the first
// record of an array made with new[], so patients[i] still works as normal.
// 'Count' is how many records are in use, 'Capacity' how many fit.
extern Patient* patients;
extern int patientCount;
extern int patientCapacity;

extern Doctor* doctors;
extern int doctorCount;
extern int doctorCapacity;

extern Appointment* appointments;
extern int appointmentCount;
extern int appointmentCapacity;

// How many records a new array has room for before it has to grow
const int START_CAPACITY = 10;

const char FIELD_SEPARATOR = '|';

// The folder the three .txt files are kept in (main.cpp sets this to the
// folder the program is in).
void setDataFolder(const string& folder);

// Loads all three files into the arrays. On the very first run there are
// no files yet, so it fills in some sample records instead and saves them.
// Returns how many lines had to be skipped because they were damaged. A file
// with damaged lines is copied first (e.g. to patients_backup.txt).
int loadAllData();

// Call one of these before adding a record. If the array is full, it makes
// a new array twice the size, copies the records into it and deletes the
// old one. Returns false only if the list has reached its MAX_ limit.
bool makeRoomForPatient();
bool makeRoomForDoctor();
bool makeRoomForAppointment();

// Gives all three arrays' memory back with delete[]. main.cpp calls it
// just before the program ends.
void freeAllData();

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

// The same search, but they return a pointer to the record itself, or
// nullptr if there is no record with that ID. Through the pointer you can
// read or change the record in the array directly, using ->.
// Use the pointer straight away: when an array grows or a record is
// deleted, the records move and an old pointer points at the wrong place.
Patient* findPatient(int id);
Doctor* findDoctor(int id);
Appointment* findAppointment(int id);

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
