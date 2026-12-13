#include "patients.h"
#include "accounts.h"
#include "database.h"

static const int MAX_NAME_LENGTH = 50;

bool validatePatient(const Patient& patient, string& error)
{
    if (patient.id <= 0) {
        error = "Patient ID must be a number greater than zero.";
        return false;
    }
    if (isBlank(patient.name)) {
        error = "Patient name cannot be empty.";
        return false;
    }
    if ((int)trim(patient.name).length() > MAX_NAME_LENGTH) {
        error = "Patient name is too long (maximum " + to_string(MAX_NAME_LENGTH) + " characters).";
        return false;
    }
    if (patient.age < MIN_PATIENT_AGE || patient.age > MAX_PATIENT_AGE) {
        error = "Age must be between " + to_string(MIN_PATIENT_AGE) + " and " +
                to_string(MAX_PATIENT_AGE) + ".";
        return false;
    }
    if (isBlank(patient.disease)) {
        error = "Disease cannot be empty.";
        return false;
    }
    if (hasSeparator(patient.name) || hasSeparator(patient.disease)) {
        error = "Fields cannot contain the '|' character.";
        return false;
    }
    if (!isValidPassword(patient.password, error)) {
        return false;
    }
    return true;
}

// Removes extra spaces around every text field
static void cleanUp(Patient& patient)
{
    patient.name = trim(patient.name);
    patient.disease = trim(patient.disease);
}

bool addPatient(Patient patient, string& error)
{
    cleanUp(patient);
    if (!validatePatient(patient, error)) {
        return false;
    }
    if (patientCount >= MAX_PATIENTS) {
        error = "The patient list is full (" + to_string(MAX_PATIENTS) + " patients).";
        return false;
    }
    if (findPatientIndex(patient.id) != -1) {
        error = "A patient with ID " + to_string(patient.id) + " already exists.";
        return false;
    }

    patients[patientCount] = patient;
    patientCount++;

    if (!savePatients()) {
        error = "The patient was added, but patients.txt could not be saved.";
        return false;
    }
    return true;
}

bool updatePatient(Patient patient, string& error)
{
    cleanUp(patient);
    if (!validatePatient(patient, error)) {
        return false;
    }
    int index = findPatientIndex(patient.id);
    if (index == -1) {
        error = "No patient with ID " + to_string(patient.id) + " exists.";
        return false;
    }

    patients[index] = patient;

    if (!savePatients()) {
        error = "The patient was updated, but patients.txt could not be saved.";
        return false;
    }
    return true;
}

int nextPatientId()
{
    int biggest = 0;
    for (int i = 0; i < patientCount; i++) {
        if (patients[i].id > biggest) {
            biggest = patients[i].id;
        }
    }
    return biggest + 1;
}

int countAppointmentsForPatient(int patientId)
{
    int count = 0;
    for (int i = 0; i < appointmentCount; i++) {
        if (appointments[i].patientId == patientId) {
            count++;
        }
    }
    return count;
}

bool deletePatient(int id, bool alsoCancelAppointments, string& error)
{
    int index = findPatientIndex(id);
    if (index == -1) {
        error = "No patient with ID " + to_string(id) + " exists.";
        return false;
    }

    int booked = countAppointmentsForPatient(id);
    if (booked > 0 && !alsoCancelAppointments) {
        error = "This patient still has " + to_string(booked) +
                " appointment(s). Cancel them first.";
        return false;
    }

    // Shift every later patient one box to the left
    for (int i = index; i < patientCount - 1; i++) {
        patients[i] = patients[i + 1];
    }
    patientCount--;

    // Remove this patient's appointments, keeping the others in order
    if (booked > 0) {
        int kept = 0;
        for (int i = 0; i < appointmentCount; i++) {
            if (appointments[i].patientId != id) {
                appointments[kept] = appointments[i];
                kept++;
            }
        }
        appointmentCount = kept;
    }

    bool saved = savePatients();
    if (booked > 0) {
        saved = saveAppointments() && saved;
    }
    if (!saved) {
        error = "The patient was deleted, but the files could not be saved.";
        return false;
    }
    return true;
}

int searchPatients(int searchBy, const string& query, int results[])
{
    string q = trim(query);
    int found = 0;

    int wantedId = 0;
    if (searchBy == SEARCH_PATIENT_BY_ID && !parseInteger(q, wantedId)) {
        return 0;
    }

    for (int i = 0; i < patientCount; i++) {
        bool match = false;
        if (searchBy == SEARCH_PATIENT_BY_NAME) {
            match = containsIgnoreCase(patients[i].name, q);
        } else if (searchBy == SEARCH_PATIENT_BY_DISEASE) {
            match = containsIgnoreCase(patients[i].disease, q);
        } else if (searchBy == SEARCH_PATIENT_BY_ID) {
            match = patients[i].id == wantedId;
        }

        if (match) {
            results[found] = i;
            found++;
        }
    }
    return found;
}
