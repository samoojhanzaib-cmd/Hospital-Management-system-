// patients.cpp
// The patient module. Everything here works on the patients array from
// database.cpp, and saves patients.txt after each change.

#include "patients.h"
#include "accounts.h"   // isValidPassword()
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
    // A '|' would split the record into extra fields in patients.txt
    if (hasSeparator(patient.name) || hasSeparator(patient.disease)) {
        error = "Fields cannot contain the '|' character.";
        return false;
    }
    // isValidPassword() writes its own error message
    return isValidPassword(patient.password, error);
}

// Removes extra spaces the user may have typed around the text fields.
// The patient is passed by reference (&), so we change the caller's copy.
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
    if (findPatientIndex(patient.id) != -1) {
        error = "A patient with ID " + to_string(patient.id) + " already exists.";
        return false;
    }
    // Make sure the array has a free place. If it is full, this makes a
    // bigger array with new[] and moves the patients into it.
    if (!makeRoomForPatient()) {
        error = "The patient list is full (" + to_string(MAX_PATIENTS) + " patients).";
        return false;
    }

    // Put the new patient in the next free place in the array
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

    // A pointer to the patient's record in the array, or nullptr
    Patient* existing = findPatient(patient.id);
    if (existing == nullptr) {
        error = "No patient with ID " + to_string(patient.id) + " exists.";
        return false;
    }

    // Replace the old record with the new one. *existing is the record
    // that the pointer points at, so this changes the array itself.
    *existing = patient;

    if (!savePatients()) {
        error = "The patient was updated, but patients.txt could not be saved.";
        return false;
    }
    return true;
}

int nextPatientId()
{
    // Patient IDs start at 1, so we begin from 0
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

    // Remove the patient by moving every patient after it one place to the
    // left. This writes over the deleted patient and keeps the order.
    for (int i = index; i < patientCount - 1; i++) {
        patients[i] = patients[i + 1];
    }
    patientCount--;

    // Also remove this patient's appointments. 'kept' is where the next
    // appointment we keep goes, so the others close up the gaps.
    int kept = 0;
    for (int i = 0; i < appointmentCount; i++) {
        if (appointments[i].patientId != id) {
            appointments[kept] = appointments[i];
            kept++;
        }
    }
    appointmentCount = kept;

    // Both files may have changed, so save both
    bool savedPatients = savePatients();
    bool savedAppointments = saveAppointments();
    if (!savedPatients || !savedAppointments) {
        error = "The patient was deleted, but the files could not be saved.";
        return false;
    }
    return true;
}

int searchPatients(int searchBy, const string& query, int results[])
{
    string text = trim(query);

    // When searching by ID, the text has to be a number
    int wantedId = 0;
    if (searchBy == SEARCH_PATIENT_BY_ID && !parseInteger(text, wantedId)) {
        return 0;
    }

    int found = 0;
    for (int i = 0; i < patientCount; i++) {
        bool match = false;
        switch (searchBy) {
        case SEARCH_PATIENT_BY_NAME:
            match = containsIgnoreCase(patients[i].name, text);   // "ali" finds "Ali Raza"
            break;
        case SEARCH_PATIENT_BY_DISEASE:
            match = containsIgnoreCase(patients[i].disease, text);
            break;
        default:   // SEARCH_PATIENT_BY_ID
            match = patients[i].id == wantedId;
            break;
        }

        if (match) {
            results[found] = i;   // remember where this patient is in the array
            found++;
        }
    }
    return found;
}
