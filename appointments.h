#ifndef APPOINTMENTS_H
#define APPOINTMENTS_H

// Appointment module: book, reschedule, cancel and search appointments.
// Like the doctor module, these functions only touch the arrays in
// database.h. They return true on success, or false with a message in
// 'error'. 'today' is the current date as "YYYY-MM-DD" and is used to stop
// bookings in the past (pass "" to skip that check).

#include "data.h"

// Ways to search the appointment list
const int SEARCH_APPOINTMENT_BY_ID = 0;
const int SEARCH_APPOINTMENT_BY_PATIENT_ID = 1;
const int SEARCH_APPOINTMENT_BY_DOCTOR_ID = 2;
const int SEARCH_APPOINTMENT_BY_DATE = 3;

// Returns the index of an appointment that already uses this doctor (or
// patient) at this date and time, or -1 if the slot is free.
// The appointment with ID 'ignoreId' is skipped (used when rescheduling).
int findDoctorClash(int doctorId, const string& date, const string& time, int ignoreId);
int findPatientClash(int patientId, const string& date, const string& time, int ignoreId);

bool bookAppointment(Appointment appointment, const string& today, string& error);

// Moves an existing appointment to a new doctor, date and/or time.
// The patient stays the same.
bool rescheduleAppointment(int id, int newDoctorId, const string& newDate,
                           const string& newTime, const string& today, string& error);

bool cancelAppointment(int id, string& error);

// Marks an appointment as completed. Only allowed on or after its date.
bool completeAppointment(int id, const string& today, string& error);

// "Completed", "Today", "Upcoming" or "Past" (a booked one whose date has gone)
string appointmentStatusText(const Appointment& appointment, const string& today);

// Sorts a list of array indexes by date, then time (selection sort)
void sortByDateTime(int indexes[], int count);

// Fills 'results' with the array indexes of matching appointments and
// returns how many matched. 'results' needs room for MAX_APPOINTMENTS.
int searchAppointments(int searchBy, const string& query, int results[]);

// Suggests an unused ID: one more than the biggest ID so far (1001 if empty)
int nextAppointmentId();

// Names for showing in tables ("Unknown" if the record no longer exists)
string patientNameFor(int patientId);
string doctorNameFor(int doctorId);

#endif // APPOINTMENTS_H
