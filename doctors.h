#ifndef DOCTORS_H
#define DOCTORS_H

// doctors.h
// Adding, editing, deleting and searching doctors.
// There is no Qt code in here, only plain C++ working on the doctors array.
// The functions that change something return true if it worked. If it did
// not, they return false and put a message for the user in 'error'.

#include "data.h"

// The choices in the "Search by" box on the Doctors tab
const int SEARCH_DOCTOR_BY_SPECIALIZATION = 0;
const int SEARCH_DOCTOR_BY_NAME = 1;
const int SEARCH_DOCTOR_BY_ID = 2;

// Checks every field of a doctor before we save it
bool validateDoctor(const Doctor& doctor, string& error);

bool addDoctor(Doctor doctor, string& error);
bool updateDoctor(Doctor doctor, string& error);   // finds the doctor using doctor.id

// The ID to suggest for a new doctor: one more than the biggest ID so far
int nextDoctorId();

// How many appointments this doctor has
int countAppointmentsForDoctor(int doctorId);

// Deletes a doctor. If the doctor still has appointments, it only goes
// ahead when alsoCancelAppointments is true, and then those are deleted too.
bool deleteDoctor(int id, bool alsoCancelAppointments, string& error);

// Puts the array positions of the matching doctors into 'results' and
// returns how many were found. 'results' needs room for MAX_DOCTORS.
int searchDoctors(int searchBy, const string& query, int results[]);

#endif // DOCTORS_H
