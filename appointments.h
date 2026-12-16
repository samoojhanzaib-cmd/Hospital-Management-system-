#ifndef APPOINTMENTS_H
#define APPOINTMENTS_H

// appointments.h
// Booking, rescheduling, cancelling and searching appointments.
// Like doctors.h, this is plain C++ with no Qt code. The functions that
// change something return true if it worked, or false with a message in
// 'error'.
//
// Some functions take 'today', the current date as YYYY-MM-DD, or 'now',
// the current date and time as "YYYY-MM-DD HH:MM". We pass them in instead
// of reading the clock here, so the logic can be tested with any date we like.

#include "data.h"

// The choices in the "Search by" box on the Appointments tab
const int SEARCH_APPOINTMENT_BY_ID = 0;
const int SEARCH_APPOINTMENT_BY_PATIENT_ID = 1;
const int SEARCH_APPOINTMENT_BY_DOCTOR_ID = 2;
const int SEARCH_APPOINTMENT_BY_DATE = 3;

// The double-booking checks. They return the array position of an
// appointment that already has this doctor (or patient) at the same date
// and time, or -1 if the slot is free. The appointment with ID 'ignoreId'
// is skipped, so an appointment being rescheduled does not clash with itself.
int findDoctorClash(int doctorId, const string& date, const string& time, int ignoreId);
int findPatientClash(int patientId, const string& date, const string& time, int ignoreId);

bool bookAppointment(Appointment appointment, const string& now, string& error);

// Moves an appointment to another doctor, date or time. The patient stays the same.
bool rescheduleAppointment(int id, int newDoctorId, const string& newDate,
                           const string& newTime, const string& now, string& error);

bool cancelAppointment(int id, string& error);

// The doctor marks an appointment as done. Only allowed on or after its date.
bool completeAppointment(int id, const string& today, string& error);

// The text for the Status column: "Completed", "Today", "Upcoming" or
// "Past" (still booked, but the date has gone by)
string appointmentStatusText(const Appointment& appointment, const string& today);

// Sorts a list of array positions so the earliest appointment comes first
void sortByDateTime(int indexes[], int count);

// Puts the array positions of matching appointments into 'results' and
// returns how many were found. 'results' needs room for MAX_APPOINTMENTS.
int searchAppointments(int searchBy, const string& query, int results[]);

// The ID to use for a new appointment: one more than the biggest so far
int nextAppointmentId();

// Names for showing in tables. If the record has been deleted, they
// return "Unknown patient" / "Unknown doctor".
string patientNameFor(int patientId);
string doctorNameFor(int doctorId);

#endif // APPOINTMENTS_H
