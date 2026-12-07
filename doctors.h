#ifndef DOCTORS_H
#define DOCTORS_H

// Doctor module: add, update, delete and search doctors.
// These functions only work with the arrays in database.h, so they have no
// Qt code in them. Each one returns true on success; on failure it returns
// false and puts a message for the user in 'error'.

#include "data.h"

// Ways to search the doctor list
const int SEARCH_DOCTOR_BY_SPECIALIZATION = 0;
const int SEARCH_DOCTOR_BY_NAME = 1;
const int SEARCH_DOCTOR_BY_ID = 2;

bool validateDoctor(const Doctor& doctor, string& error);

bool addDoctor(Doctor doctor, string& error);
bool updateDoctor(Doctor doctor, string& error);   // finds the doctor by doctor.id

// Suggests an unused ID: one more than the biggest ID so far (101 if empty)
int nextDoctorId();

// How many appointments are booked with this doctor
int countAppointmentsForDoctor(int doctorId);

// Deletes a doctor. If the doctor still has appointments, it only goes
// ahead when alsoCancelAppointments is true (and cancels them too).
bool deleteDoctor(int id, bool alsoCancelAppointments, string& error);

// Fills 'results' with the array indexes of matching doctors and returns
// how many matched. 'results' must have room for MAX_DOCTORS entries.
int searchDoctors(int searchBy, const string& query, int results[]);

#endif // DOCTORS_H
