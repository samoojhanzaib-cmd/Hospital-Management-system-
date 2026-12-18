#ifndef DATA_H
#define DATA_H

// data.h
// The three record types the whole program works with: Patient, Doctor and
// Appointment. Every other file includes this one, so the fields of each
// record are written down in one place. (A new field would also need adding
// to the load and save functions in database.cpp.)

#include <string>
using namespace std;

// The most records each list can hold. The arrays start small and grow
// when they fill up (see database.cpp), but they never go past these.
const int MAX_PATIENTS = 100;
const int MAX_DOCTORS = 100;
const int MAX_APPOINTMENTS = 200;

// An appointment is either still booked, or the doctor has marked it done.
const string STATUS_BOOKED = "Booked";
const string STATUS_COMPLETED = "Completed";

// One patient
struct Patient {
    int id;
    string name;
    int age;
    string disease;
    string password;   // used to log in to the patient portal
};

// One doctor
struct Doctor {
    int id;
    string name;
    string specialization;
    string phone;
    string password;   // used to log in to the doctor portal
};

// One appointment. It does not copy the patient's or doctor's details,
// it only stores their IDs and we look the rest up when we need it.
struct Appointment {
    int id;
    int patientId;
    int doctorId;
    string date;     // written as YYYY-MM-DD, for example 2026-12-14
    string time;     // written as HH:MM, for example 10:30
    string status;   // STATUS_BOOKED or STATUS_COMPLETED
};

#endif // DATA_H
