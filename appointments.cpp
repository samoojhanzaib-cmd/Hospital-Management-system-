#include "appointments.h"
#include "database.h"

int findDoctorClash(int doctorId, const string& date, const string& time, int ignoreId)
{
    for (int i = 0; i < appointmentCount; i++) {
        if (appointments[i].id != ignoreId &&
            appointments[i].doctorId == doctorId &&
            appointments[i].date == date &&
            appointments[i].time == time) {
            return i;
        }
    }
    return -1;
}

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
    int index = findPatientIndex(patientId);
    return index == -1 ? "Unknown patient" : patients[index].name;
}

string doctorNameFor(int doctorId)
{
    int index = findDoctorIndex(doctorId);
    return index == -1 ? "Unknown doctor" : doctors[index].name;
}

// Checks the doctor, date and time of an appointment, and that neither the
// doctor nor the patient is already busy in that slot.
static bool checkSlot(const Appointment& a, const string& today, string& error)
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
    // "YYYY-MM-DD" strings sort the same way as the dates they describe
    if (!today.empty() && a.date < today) {
        error = "You cannot book an appointment in the past (" + a.date + ").";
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

bool bookAppointment(Appointment appointment, const string& today, string& error)
{
    appointment.date = trim(appointment.date);
    appointment.time = trim(appointment.time);

    if (appointment.id <= 0) {
        error = "Appointment ID must be a number greater than zero.";
        return false;
    }
    if (appointmentCount >= MAX_APPOINTMENTS) {
        error = "The appointment list is full (" + to_string(MAX_APPOINTMENTS) + " appointments).";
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
    if (!checkSlot(appointment, today, error)) {
        return false;
    }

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
                           const string& newTime, const string& today, string& error)
{
    int index = findAppointmentIndex(id);
    if (index == -1) {
        error = "No appointment with ID " + to_string(id) + " exists.";
        return false;
    }

    if (appointments[index].status == STATUS_COMPLETED) {
        error = "Appointment " + to_string(id) + " is already completed and cannot be rescheduled.";
        return false;
    }

    Appointment changed = appointments[index];
    changed.doctorId = newDoctorId;
    changed.date = trim(newDate);
    changed.time = trim(newTime);

    if (changed.doctorId == appointments[index].doctorId &&
        changed.date == appointments[index].date &&
        changed.time == appointments[index].time) {
        error = "Nothing changed: pick a different doctor, date or time.";
        return false;
    }
    if (!checkSlot(changed, today, error)) {
        return false;
    }

    appointments[index] = changed;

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

    // Shift every later appointment one box to the left; this frees the slot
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
    int index = findAppointmentIndex(id);
    if (index == -1) {
        error = "No appointment with ID " + to_string(id) + " exists.";
        return false;
    }
    if (appointments[index].status == STATUS_COMPLETED) {
        error = "Appointment " + to_string(id) + " is already marked as completed.";
        return false;
    }
    if (appointments[index].date > today) {
        error = "Appointment " + to_string(id) + " is on " + appointments[index].date +
                ". It can only be marked as completed on or after that day.";
        return false;
    }

    appointments[index].status = STATUS_COMPLETED;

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
        int temp = indexes[i];
        indexes[i] = indexes[earliest];
        indexes[earliest] = temp;
    }
}

int searchAppointments(int searchBy, const string& query, int results[])
{
    string q = trim(query);
    int wantedId = 0;
    if (searchBy != SEARCH_APPOINTMENT_BY_DATE && !parseInteger(q, wantedId)) {
        return 0;
    }

    int found = 0;
    for (int i = 0; i < appointmentCount; i++) {
        bool match = false;
        if (searchBy == SEARCH_APPOINTMENT_BY_ID) {
            match = appointments[i].id == wantedId;
        } else if (searchBy == SEARCH_APPOINTMENT_BY_PATIENT_ID) {
            match = appointments[i].patientId == wantedId;
        } else if (searchBy == SEARCH_APPOINTMENT_BY_DOCTOR_ID) {
            match = appointments[i].doctorId == wantedId;
        } else if (searchBy == SEARCH_APPOINTMENT_BY_DATE) {
            match = appointments[i].date == q;
        }

        if (match) {
            results[found] = i;
            found++;
        }
    }
    return found;
}
