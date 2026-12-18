// doctors.cpp
// The doctor module. Everything here works on the doctors array from
// database.cpp, and saves doctors.txt after each change.

#include "doctors.h"
#include "accounts.h"   // isValidPassword()
#include "database.h"

static const int MAX_NAME_LENGTH = 50;

bool validateDoctor(const Doctor& doctor, string& error)
{
    if (doctor.id <= 0) {
        error = "Doctor ID must be a number greater than zero.";
        return false;
    }
    if (isBlank(doctor.name)) {
        error = "Doctor name cannot be empty.";
        return false;
    }
    if ((int)trim(doctor.name).length() > MAX_NAME_LENGTH) {
        error = "Doctor name is too long (maximum " + to_string(MAX_NAME_LENGTH) + " characters).";
        return false;
    }
    if (isBlank(doctor.specialization)) {
        error = "Specialization cannot be empty.";
        return false;
    }
    // A '|' would split the record into extra fields in doctors.txt
    if (hasSeparator(doctor.name) || hasSeparator(doctor.specialization) ||
        hasSeparator(doctor.phone)) {
        error = "Fields cannot contain the '|' character.";
        return false;
    }
    if (!isValidPhone(doctor.phone)) {
        error = "Phone number must have 7 to 15 digits (you may use +, - and spaces).";
        return false;
    }
    // isValidPassword() writes its own error message
    return isValidPassword(doctor.password, error);
}

// Removes extra spaces the user may have typed around the text fields
static void trimFields(Doctor& doctor)
{
    doctor.name = trim(doctor.name);
    doctor.specialization = trim(doctor.specialization);
    doctor.phone = trim(doctor.phone);
}

bool addDoctor(Doctor doctor, string& error)
{
    trimFields(doctor);
    if (!validateDoctor(doctor, error)) {
        return false;
    }
    if (findDoctorIndex(doctor.id) != -1) {
        error = "A doctor with ID " + to_string(doctor.id) + " already exists.";
        return false;
    }
    // Make sure the array has a free place. It grows if it is full.
    if (!makeRoomForDoctor()) {
        error = "The doctor list is full (" + to_string(MAX_DOCTORS) + " doctors).";
        return false;
    }

    // Put the new doctor in the next free place in the array
    doctors[doctorCount] = doctor;
    doctorCount++;

    if (!saveDoctors()) {
        error = "The doctor was added, but doctors.txt could not be saved.";
        return false;
    }
    return true;
}

bool updateDoctor(Doctor doctor, string& error)
{
    trimFields(doctor);
    if (!validateDoctor(doctor, error)) {
        return false;
    }

    // A pointer to the doctor's record in the array
    Doctor* existing = findDoctor(doctor.id);
    if (existing == nullptr) {
        error = "No doctor with ID " + to_string(doctor.id) + " exists.";
        return false;
    }

    // Replace the old record with the new one, through the pointer
    *existing = doctor;

    if (!saveDoctors()) {
        error = "The doctor was updated, but doctors.txt could not be saved.";
        return false;
    }
    return true;
}

int nextDoctorId()
{
    // Doctor IDs start at 101, so we begin from 100
    int biggest = 100;
    for (int i = 0; i < doctorCount; i++) {
        if (doctors[i].id > biggest) {
            biggest = doctors[i].id;
        }
    }
    return biggest + 1;
}

int countAppointmentsForDoctor(int doctorId)
{
    int count = 0;
    for (int i = 0; i < appointmentCount; i++) {
        if (appointments[i].doctorId == doctorId) {
            count++;
        }
    }
    return count;
}

bool deleteDoctor(int id, bool alsoCancelAppointments, string& error)
{
    int index = findDoctorIndex(id);
    if (index == -1) {
        error = "No doctor with ID " + to_string(id) + " exists.";
        return false;
    }

    int booked = countAppointmentsForDoctor(id);
    if (booked > 0 && !alsoCancelAppointments) {
        error = "This doctor still has " + to_string(booked) +
                " appointment(s). Cancel them first.";
        return false;
    }

    // Remove the doctor by moving every doctor after it one place to the
    // left. This writes over the deleted doctor and keeps the order.
    for (int i = index; i < doctorCount - 1; i++) {
        doctors[i] = doctors[i + 1];
    }
    doctorCount--;

    // Also remove this doctor's appointments. 'kept' is where the next
    // appointment we keep goes, so the others close up the gaps.
    int kept = 0;
    for (int i = 0; i < appointmentCount; i++) {
        if (appointments[i].doctorId != id) {
            appointments[kept] = appointments[i];
            kept++;
        }
    }
    appointmentCount = kept;

    // Both files have changed, so save both
    bool savedDoctors = saveDoctors();
    bool savedAppointments = saveAppointments();
    if (!savedDoctors || !savedAppointments) {
        error = "The doctor was deleted, but the files could not be saved.";
        return false;
    }
    return true;
}

int searchDoctors(int searchBy, const string& query, int results[])
{
    string text = trim(query);

    // When searching by ID, the text has to be a number
    int wantedId = 0;
    if (searchBy == SEARCH_DOCTOR_BY_ID && !parseInteger(text, wantedId)) {
        return 0;
    }

    int found = 0;
    for (int i = 0; i < doctorCount; i++) {
        bool match = false;
        switch (searchBy) {
        case SEARCH_DOCTOR_BY_SPECIALIZATION:
            match = containsIgnoreCase(doctors[i].specialization, text);
            break;
        case SEARCH_DOCTOR_BY_NAME:
            match = containsIgnoreCase(doctors[i].name, text);
            break;
        default:   // SEARCH_DOCTOR_BY_ID
            match = doctors[i].id == wantedId;
            break;
        }

        if (match) {
            results[found] = i;   // remember where this doctor is in the array
            found++;
        }
    }
    return found;
}
