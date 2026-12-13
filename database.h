#ifndef DATABASE_H
#define DATABASE_H

// The file-based "database" for the Hospital Management System.
//
// All records live in three global arrays (one per record type), each with
// a counter that says how many boxes are actually in use. The arrays are
// loaded from text files when the program starts and written back to the
// files after every change, so no data is lost when the program closes.
//
// File format: one record per line, fields separated by '|'.
//   patients.txt      id|name|age|disease|password
//   doctors.txt       id|name|specialization|phone|password
//   appointments.txt  id|patientId|doctorId|date|time|status
// Lines written before passwords and status existed (one field shorter)
// still load: they get DEFAULT_PASSWORD or STATUS_BOOKED.
// A '|' separator (instead of spaces) keeps multi-word names such as
// "Dr. Sara Malik" or "Type 2 Diabetes" in one field.

#include "data.h"

// ---------- Shared record arrays ----------
extern Patient patients[MAX_PATIENTS];
extern int patientCount;

extern Doctor doctors[MAX_DOCTORS];
extern int doctorCount;

extern Appointment appointments[MAX_APPOINTMENTS];
extern int appointmentCount;

const char FIELD_SEPARATOR = '|';

// ---------- Where the .txt files are kept ----------
void setDataFolder(const string& folder);
string getDataFolder();

// ---------- Loading and saving ----------
// Loads all three files. If none of them exist yet (first run), fills the
// arrays with sample records and saves them. Returns the number of lines
// that were skipped because they were damaged; 'report' explains each one.
int loadAllData(string& report);

bool savePatients();
bool saveDoctors();
bool saveAppointments();

// ---------- Lookups (return the array index, or -1 if not found) ----------
int findPatientIndex(int id);
int findDoctorIndex(int id);
int findAppointmentIndex(int id);

// ---------- Text helpers used by every module ----------
string trim(const string& text);
bool isBlank(const string& text);
string toLowerCase(const string& text);
bool containsIgnoreCase(const string& text, const string& query);
bool hasSeparator(const string& text);           // true if text contains '|'
bool parseInteger(const string& text, int& value);
bool isValidDate(const string& date);            // "YYYY-MM-DD"
bool isValidTime(const string& time);            // "HH:MM"
bool isValidPhone(const string& phone);          // 7 to 15 digits, may use + - and spaces

#endif // DATABASE_H
