#ifndef PATIENTS_H
#define PATIENTS_H

// patients.h
// Adding, editing, deleting and searching patients.
// There is no Qt code in here, only plain C++ working on the patients array
// from database.cpp. The functions that change something return true if it
// worked. If it did not, they return false and put a message for the user
// in 'error'.

#include "data.h"

// The choices in the "Search by" box on the Patients tab
const int SEARCH_PATIENT_BY_NAME = 0;
const int SEARCH_PATIENT_BY_DISEASE = 1;
const int SEARCH_PATIENT_BY_ID = 2;

// The youngest and oldest age we accept
const int MIN_PATIENT_AGE = 1;
const int MAX_PATIENT_AGE = 120;

// Checks every field of a patient before we save it
bool validatePatient(const Patient& patient, string& error);

bool addPatient(Patient patient, string& error);
bool updatePatient(Patient patient, string& error);   // finds the patient using patient.id

// The ID to suggest for a new patient: one more than the biggest ID so far
int nextPatientId();

// How many appointments this patient has
int countAppointmentsForPatient(int patientId);

// Deletes a patient. If the patient still has appointments, it only goes
// ahead when alsoCancelAppointments is true, and then those are deleted too.
bool deletePatient(int id, bool alsoCancelAppointments, string& error);

// Puts the array positions of the matching patients into 'results' and
// returns how many were found. 'results' needs room for MAX_PATIENTS.
int searchPatients(int searchBy, const string& query, int results[]);

#endif // PATIENTS_H
