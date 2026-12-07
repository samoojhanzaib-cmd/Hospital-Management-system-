#ifndef DATA_H
#define DATA_H

// Shared record types for the whole Hospital Management System.
// Every module (patients, doctors, appointments) uses these structs,
// so they live in exactly one place.

#include <string>
using namespace std;

// Maximum number of records each array can hold
const int MAX_PATIENTS = 100;
const int MAX_DOCTORS = 100;
const int MAX_APPOINTMENTS = 200;

// One patient's record
struct Patient {
    int id;
    string name;
    int age;
    string disease;
};

// One doctor's record
struct Doctor {
    int id;
    string name;
    string specialization;
    string phone;
};

// One booked appointment. It links a patient to a doctor at a date and time.
struct Appointment {
    int id;
    int patientId;
    int doctorId;
    string date;   // "YYYY-MM-DD", e.g. "2026-12-12"
    string time;   // "HH:MM", e.g. "10:30"
};

#endif // DATA_H
