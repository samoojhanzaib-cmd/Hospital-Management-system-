// appointments.cpp
// The appointment module. The most important rule in the whole project is
// in here: a doctor can never have two appointments at the same time.

#include "appointments.h"
#include "database.h"

int findDoctorClash(int doctorId, const string& date, const string& time, int ignoreId)
{
    // Go through every appointment and look for the same doctor, date and time
    for (int i = 0; i < appointmentCount; i++) {
        if (appointments[i].id != ignoreId &&
            appointments[i].doctorId == doctorId &&
            appointments[i].date == date &&
            appointments[i].time == time) {
            return i;   // found one, so this slot is taken
        }
    }
    return -1;          // no clash, the slot is free
}

// Same idea for the patient: one person cannot be in two places at once
int findPatientClash(int patientId, const string& date, const string& time, int ignoreId)
{
    for (int i = 0; i < appointmentCount; i++) {
        if (appointments[i].id != ignoreId &&
            appointments[i].patientId == patientId &&
            appointments[i].date == date &&
            appointments[i].time == time) {
            return i;
        }
    }
    return -1;
}

int nextAppointmentId()
{
    // Appointment IDs start at 1001
    int biggest = 1000;
    for (int i = 0; i < appointmentCount; i++) {
        if (appointments[i].id > biggest) {
            biggest = appointments[i].id;
        }
    }
    return biggest + 1;
}

string patientNameFor(int patientId)
{
    Patient* patient = findPatient(patientId);
    if (patient == nullptr) {
        return "Unknown patient";
    }
    return patient->name;
}

string doctorNameFor(int doctorId)
{
    Doctor* doctor = findDoctor(doctorId);
    if (doctor == nullptr) {
        return "Unknown doctor";
    }
    return doctor->name;
}

// The checks that booking and rescheduling have in common: the doctor
// exists, the date and time are real, they are not in the past, and
// neither the doctor nor the patient is busy at that time.
static bool checkSlot(const Appointment& a, const string& now, string& error)
{
    if (findDoctorIndex(a.doctorId) == -1) {
        error = "No doctor with ID " + to_string(a.doctorId) + " exists.";
        return false;
    }
    if (!isValidDate(a.date)) {
        error = "Date must be a real date written as YYYY-MM-DD.";
        return false;
    }
    if (!isValidTime(a.time)) {
        error = "Time must be written as HH:MM (24-hour clock).";
        return false;
    }
    // Dates written as YYYY-MM-DD can be compared like normal strings:
    // "2026-12-01" < "2026-12-14" is true, just like the real dates.
    // With the time joined on the end, this also catches 09:00 today when
    // it is already the afternoon.
    if (a.date + " " + a.time < now) {
        error = "You cannot book an appointment in the past (" + a.date + " at " + a.time + ").";
        return false;
    }

    int clash = findDoctorClash(a.doctorId, a.date, a.time, a.id);
    if (clash != -1) {
        error = doctorNameFor(a.doctorId) + " is already booked on " + a.date +
                " at " + a.time + " (appointment " +
                to_string(appointments[clash].id) + "). Please choose another slot.";
        return false;
    }

    clash = findPatientClash(a.patientId, a.date, a.time, a.id);
    if (clash != -1) {
        error = patientNameFor(a.patientId) + " already has an appointment on " +
                a.date + " at " + a.time + " (appointment " +
                to_string(appointments[clash].id) + ").";
        return false;
    }
    return true;
}

bool bookAppointment(Appointment appointment, const string& now, string& error)
{
    appointment.date = trim(appointment.date);
    appointment.time = trim(appointment.time);

    if (appointment.id <= 0) {
        error = "Appointment ID must be a number greater than zero.";
        return false;
    }
    if (findAppointmentIndex(appointment.id) != -1) {
        error = "An appointment with ID " + to_string(appointment.id) + " already exists.";
        return false;
    }
    if (findPatientIndex(appointment.patientId) == -1) {
        error = "No patient with ID " + to_string(appointment.patientId) + " exists.";
        return false;
    }
    if (!checkSlot(appointment, now, error)) {
        return false;
    }

    // Make sure the array has a free place. It grows if it is full.
    if (!makeRoomForAppointment()) {
        error = "The appointment list is full (" + to_string(MAX_APPOINTMENTS) + " appointments).";
        return false;
    }

    // Everything is fine, so add it to the end of the array and save
    appointment.status = STATUS_BOOKED;
    appointments[appointmentCount] = appointment;
    appointmentCount++;

    if (!saveAppointments()) {
        error = "The appointment was booked, but appointments.txt could not be saved.";
        return false;
    }
    return true;
}

bool rescheduleAppointment(int id, int newDoctorId, const string& newDate,
                           const string& newTime, const string& now, string& error)
{
    // A pointer to the appointment in the array, or nullptr if it is not there
    Appointment* current = findAppointment(id);
    if (current == nullptr) {
        error = "No appointment with ID " + to_string(id) + " exists.";
        return false;
    }
    if (current->status == STATUS_COMPLETED) {
        error = "Appointment " + to_string(id) + " is already completed and cannot be rescheduled.";
        return false;
    }

    // Make a copy with the new details and check the copy first. The real
    // appointment is only changed once we know the new slot is fine.
    // *current means "the appointment that current points at".
    Appointment changed = *current;
    changed.doctorId = newDoctorId;
    changed.date = trim(newDate);
    changed.time = trim(newTime);

    if (changed.doctorId == current->doctorId &&
        changed.date == current->date &&
        changed.time == current->time) {
        error = "Nothing changed: pick a different doctor, date or time.";
        return false;
    }
    if (!checkSlot(changed, now, error)) {
        return false;
    }

    // Write the new details over the old ones, through the pointer
    *current = changed;

    if (!saveAppointments()) {
        error = "The appointment was rescheduled, but appointments.txt could not be saved.";
        return false;
    }
    return true;
}

bool cancelAppointment(int id, string& error)
{
    int index = findAppointmentIndex(id);
    if (index == -1) {
        error = "No appointment with ID " + to_string(id) + " exists.";
        return false;
    }
    if (appointments[index].status == STATUS_COMPLETED) {
        error = "Appointment " + to_string(id) + " is already completed and cannot be cancelled.";
        return false;
    }

    // Move every later appointment one place to the left. This removes the
    // cancelled one, and its time slot becomes free for someone else.
    for (int i = index; i < appointmentCount - 1; i++) {
        appointments[i] = appointments[i + 1];
    }
    appointmentCount--;

    if (!saveAppointments()) {
        error = "The appointment was cancelled, but appointments.txt could not be saved.";
        return false;
    }
    return true;
}

bool completeAppointment(int id, const string& today, string& error)
{
    Appointment* appointment = findAppointment(id);
    if (appointment == nullptr) {
        error = "No appointment with ID " + to_string(id) + " exists.";
        return false;
    }
    if (appointment->status == STATUS_COMPLETED) {
        error = "Appointment " + to_string(id) + " is already marked as completed.";
        return false;
    }
    // You cannot finish an appointment that has not happened yet
    if (appointment->date > today) {
        error = "Appointment " + to_string(id) + " is on " + appointment->date +
                ". It can only be marked as completed on or after that day.";
        return false;
    }

    // This changes the real record in the array, not a copy
    appointment->status = STATUS_COMPLETED;

    if (!saveAppointments()) {
        error = "The appointment was updated, but appointments.txt could not be saved.";
        return false;
    }
    return true;
}

string appointmentStatusText(const Appointment& appointment, const string& today)
{
    if (appointment.status == STATUS_COMPLETED) {
        return "Completed";
    }
    if (appointment.date == today) {
        return "Today";
    }
    if (appointment.date > today) {
        return "Upcoming";
    }
    return "Past";
}

// Swaps two whole numbers. It is given their addresses (pointers), so it
// changes the caller's own variables, not copies of them.
static void swapNumbers(int* first, int* second)
{
    int temp = *first;    // *first is the number that first points at
    *first = *second;
    *second = temp;
}

// Selection sort. On each pass we find the earliest appointment in the
// part that is not sorted yet, and swap it to the front of that part.
// Joining date and time ("2026-12-14" + "10:00") gives one string that
// sorts in the right order.
void sortByDateTime(int indexes[], int count)
{
    for (int i = 0; i < count - 1; i++) {
        int earliest = i;
        for (int j = i + 1; j < count; j++) {
            const Appointment& a = appointments[indexes[j]];
            const Appointment& b = appointments[indexes[earliest]];
            if (a.date + a.time < b.date + b.time) {
                earliest = j;
            }
        }

        // Swap the earliest one into position i. & gives each one's address.
        swapNumbers(&indexes[i], &indexes[earliest]);
    }
}

int searchAppointments(int searchBy, const string& query, int results[])
{
    string text = trim(query);

    // Every search except "by date" needs a number
    int wantedId = 0;
    if (searchBy != SEARCH_APPOINTMENT_BY_DATE && !parseInteger(text, wantedId)) {
        return 0;
    }

    int found = 0;
    for (int i = 0; i < appointmentCount; i++) {
        bool match = false;
        switch (searchBy) {
        case SEARCH_APPOINTMENT_BY_ID:
            match = appointments[i].id == wantedId;
            break;
        case SEARCH_APPOINTMENT_BY_PATIENT_ID:
            match = appointments[i].patientId == wantedId;
            break;
        case SEARCH_APPOINTMENT_BY_DOCTOR_ID:
            match = appointments[i].doctorId == wantedId;
            break;
        default:   // SEARCH_APPOINTMENT_BY_DATE
            match = appointments[i].date == text;
            break;
        }

        if (match) {
            results[found] = i;
            found++;
        }
    }
    return found;
}
