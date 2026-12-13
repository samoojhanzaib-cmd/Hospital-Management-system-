#ifndef PATIENTS_H
#define PATIENTS_H

// Patient module: add, update, delete and search patients.
// These functions only work with the arrays in database.h, so they have no
// Qt code in them. Each one returns true on success; on failure it returns
// false and puts a message for the user in 'error'.

#include "data.h"

// Ways to search the patient list
const int SEARCH_PATIENT_BY_NAME = 0;
const int SEARCH_PATIENT_BY_DISEASE = 1;
const int SEARCH_PATIENT_BY_ID = 2;

const int MIN_PATIENT_AGE = 1;
const int MAX_PATIENT_AGE = 120;

bool validatePatient(const Patient& patient, string& error);

bool addPatient(Patient patient, string& error);
bool updatePatient(Patient patient, string& error);   // finds the patient by patient.id

// Suggests an unused ID: one more than the biggest ID so far (1 if empty)
int nextPatientId();

// How many appointments are booked for this patient
int countAppointmentsForPatient(int patientId);

// Deletes a patient. If the patient still has appointments, it only goes
// ahead when alsoCancelAppointments is true (and cancels them too).
bool deletePatient(int id, bool alsoCancelAppointments, string& error);

// Fills 'results' with the array indexes of matching patients and returns
// how many matched. 'results' must have room for MAX_PATIENTS entries.
int searchPatients(int searchBy, const string& query, int results[]);

#endif // PATIENTS_H
