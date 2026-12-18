// logic_test.cpp
// A small console program that tests our logic files without opening any
// windows. It calls the functions with good and bad input and checks that
// the answer is what we expect.
//
// To run it, open tests/logic_test.pro in Qt Creator and press Run. It keeps
// its files in its own "test_data" folder, so the real data is not touched.

#include <cstdio>       // remove()
#include <filesystem>   // create_directory()
#include <fstream>
#include <iostream>

#include "accounts.h"
#include "appointments.h"
#include "database.h"
#include "doctors.h"
#include "patients.h"

const string FOLDER = "test_data";

int passed = 0;
int failed = 0;

// Counts one check. Only the checks that go wrong are printed.
void check(bool ok, const string& what)
{
    if (ok) {
        passed++;
    } else {
        failed++;
        cout << "FAIL: " << what << "\n";
    }
}

// For bad input: the function must return false. We also print the message
// the user would have seen.
void expectFail(bool result, const string& error, const string& what)
{
    check(!result, what + " should be rejected");
    if (!result) {
        cout << "  ok  [" << what << "] -> " << error << "\n";
    }
}

// Deletes the test files and loads again, so we get the sample records.
// The sample appointments are normally for today and the next two days. We
// give them fixed dates, so the tests work the same on any day.
void startFresh()
{
    remove((FOLDER + "/patients.txt").c_str());
    remove((FOLDER + "/doctors.txt").c_str());
    remove((FOLDER + "/appointments.txt").c_str());
    loadAllData();

    appointments[0].date = "2026-12-14";
    appointments[1].date = "2026-12-14";
    appointments[2].date = "2026-12-15";
    appointments[3].date = "2026-12-15";
    appointments[4].date = "2026-12-16";
    saveAppointments();
}

// Reads a whole file into one string
string readFile(const string& name)
{
    ifstream file(FOLDER + "/" + name);
    string all, line;
    while (getline(file, line)) {
        all += line + "\n";
    }
    return all;
}

int main()
{
    filesystem::create_directory(FOLDER);
    setDataFolder(FOLDER);

    // Backup copies from the last time this was run
    remove((FOLDER + "/patients_backup.txt").c_str());
    remove((FOLDER + "/doctors_backup.txt").c_str());
    remove((FOLDER + "/appointments_backup.txt").c_str());

    string err;
    // ---- the first run fills in the sample records
    startFresh();
    check(patientCount == 5 && doctorCount == 5 && appointmentCount == 5, "5 patients, 5 doctors and 5 appointments");

    // ---- parsing helpers
    int v;
    check(parseInteger(" 42 ", v) && v == 42, "parse 42");
    check(parseInteger("-5", v) && v == -5, "parse -5");
    check(!parseInteger("12a", v), "reject 12a");
    check(!parseInteger("", v), "reject empty");
    check(!parseInteger("3.5", v), "reject 3.5");
    check(!parseInteger("9999999999", v), "reject overflow");
    check(isValidDate("2028-02-29") && !isValidDate("2027-02-29"), "leap years");
    check(!isValidDate("2026-13-01") && !isValidDate("2026-1-01"), "bad dates");
    check(isValidTime("09:30") && !isValidTime("24:00") && !isValidTime("9:30"), "times");
    check(isValidPhone("0300-1234567") && isValidPhone("+92 300 1234567"), "good phones");
    check(!isValidPhone("abc1234567") && !isValidPhone("12345"), "bad phones");
    check(trim("  a b  ") == "a b" && trim("   ") == "", "trim");

    // ---- doctor validation
    Doctor d = { 106, "Dr. New Doctor", "Dermatology", "0300-1111111", "doc106" };
    Doctor bad = d; bad.name = "   ";
    expectFail(addDoctor(bad, err), err, "empty doctor name");
    bad = d; bad.specialization = "";
    expectFail(addDoctor(bad, err), err, "empty specialization");
    bad = d; bad.id = 0;
    expectFail(addDoctor(bad, err), err, "doctor ID 0");
    bad = d; bad.id = -3;
    expectFail(addDoctor(bad, err), err, "negative doctor ID");
    bad = d; bad.id = 101;
    expectFail(addDoctor(bad, err), err, "duplicate doctor ID");
    bad = d; bad.phone = "12ab";
    expectFail(addDoctor(bad, err), err, "bad phone");
    bad = d; bad.name = "Dr. A|B";
    expectFail(addDoctor(bad, err), err, "separator in name");
    check(doctorCount == 5, "rejected adds change nothing");

    check(addDoctor(d, err), "add valid doctor: " + err);
    check(doctorCount == 6, "doctor count 6");

    Doctor upd = d; upd.name = "Dr. Renamed"; upd.id = 999;
    expectFail(updateDoctor(upd, err), err, "update missing doctor");
    upd.id = 106;
    check(updateDoctor(upd, err) && doctors[findDoctorIndex(106)].name == "Dr. Renamed", "update doctor");

    int results[MAX_APPOINTMENTS];
    check(searchDoctors(SEARCH_DOCTOR_BY_SPECIALIZATION, "cardio", results) == 1, "search spec, case-insensitive");
    check(searchDoctors(SEARCH_DOCTOR_BY_NAME, "dr.", results) == 6, "search name");
    check(searchDoctors(SEARCH_DOCTOR_BY_ID, "103", results) == 1, "search id");
    check(searchDoctors(SEARCH_DOCTOR_BY_SPECIALIZATION, "zzz", results) == 0, "search zero matches");
    check(nextDoctorId() == 107, "next doctor id");

    // ---- appointment validation
    string now = "2026-12-08 15:30";   // pretend it is this date and time
    Appointment a = { 1006, 1, 106, "2026-12-20", "10:00", STATUS_BOOKED };
    Appointment b;
    b = a; b.patientId = 77;
    expectFail(bookAppointment(b, now, err), err, "unknown patient");
    b = a; b.doctorId = 777;
    expectFail(bookAppointment(b, now, err), err, "unknown doctor");
    b = a; b.id = 1001;
    expectFail(bookAppointment(b, now, err), err, "duplicate appointment ID");
    b = a; b.id = 0;
    expectFail(bookAppointment(b, now, err), err, "appointment ID 0");
    b = a; b.date = "2026-12-01";
    expectFail(bookAppointment(b, now, err), err, "date in past");
    b = a; b.date = "2026-12-08"; b.time = "09:00";
    expectFail(bookAppointment(b, now, err), err, "time already passed today");
    b = a; b.time = "25:00";
    expectFail(bookAppointment(b, now, err), err, "impossible time");
    b = a; b.date = "2026-02-30";
    expectFail(bookAppointment(b, now, err), err, "impossible date");
    b = a; b.doctorId = 101; b.date = "2026-12-14"; b.patientId = 3;
    expectFail(bookAppointment(b, now, err), err, "doctor double-booked");
    b = a; b.patientId = 2; b.doctorId = 103; b.date = "2026-12-14"; b.time = "11:30";
    expectFail(bookAppointment(b, now, err), err, "patient double-booked");
    check(appointmentCount == 5, "rejected bookings change nothing");

    check(bookAppointment(a, now, err), "book valid: " + err);
    check(appointmentCount == 6 && nextAppointmentId() == 1007, "appointment count 6");

    expectFail(rescheduleAppointment(5555, 101, "2026-12-20", "11:00", now, err), err, "reschedule missing");
    expectFail(rescheduleAppointment(1006, 106, "2026-12-20", "10:00", now, err), err, "reschedule unchanged");
    expectFail(rescheduleAppointment(1006, 101, "2026-12-14", "10:00", now, err), err, "reschedule into booked slot");
    expectFail(rescheduleAppointment(1006, 106, "2026-12-08", "15:00", now, err), err, "reschedule to a time that has passed");
    check(appointments[findAppointmentIndex(1006)].date == "2026-12-20", "failed reschedule changes nothing");
    check(rescheduleAppointment(1006, 106, "2026-12-08", "16:00", now, err), "later today is fine: " + err);
    check(rescheduleAppointment(1006, 101, "2026-12-21", "15:30", now, err), "reschedule ok: " + err);
    // own slot does not clash with itself
    check(findDoctorClash(101, "2026-12-21", "15:30", 1006) == -1, "ignoreId works");

    check(searchAppointments(SEARCH_APPOINTMENT_BY_DOCTOR_ID, "101", results) == 2, "search by doctor");
    check(searchAppointments(SEARCH_APPOINTMENT_BY_DATE, "2026-12-14", results) == 2, "search by date");
    check(searchAppointments(SEARCH_APPOINTMENT_BY_PATIENT_ID, "abc", results) == 0, "search bad id");

    expectFail(cancelAppointment(4242, err), err, "cancel missing");
    check(cancelAppointment(1002, err) && appointmentCount == 5, "cancel frees slot");
    Appointment again = { 1010, 2, 102, "2026-12-14", "11:30", STATUS_BOOKED };
    check(bookAppointment(again, now, err), "rebook freed slot: " + err);

    // ---- delete doctor with appointments
    expectFail(deleteDoctor(101, false, err), err, "delete doctor with appointments (no cascade)");
    check(deleteDoctor(101, true, err), "delete with cascade: " + err);
    check(findDoctorIndex(101) == -1 && countAppointmentsForDoctor(101) == 0, "cascade removed");
    check(doctorCount == 5 && appointmentCount == 4, "counts after cascade");
    expectFail(deleteDoctor(101, true, err), err, "delete missing doctor");

    // ---- persistence: reload from disk and compare
    int pc = patientCount, dc = doctorCount, ac = appointmentCount;
    string renamed = doctors[findDoctorIndex(106)].name;
    patientCount = doctorCount = appointmentCount = 0;
    check(loadAllData() == 0, "reload clean");
    check(patientCount == pc && doctorCount == dc && appointmentCount == ac, "counts survive reload");
    check(doctors[findDoctorIndex(106)].name == renamed, "update survives reload");
    check(findAppointmentIndex(1010) != -1 && findAppointmentIndex(1002) == -1, "appointments survive reload");

    // ---- damaged lines in files
    {
        ofstream f(FOLDER + "/doctors.txt", ios::app);
        f << "\n\n";                         // blank lines: ignored silently
        f << "abc|Dr. X|ENT|0300-1234567|1234\n"; // bad id
        f << "200|Dr. Y|ENT\n";                   // too few fields
        f << "201||ENT|0300-1234567|1234\n";      // empty name
        f << "106|Dr. Dup|ENT|0300-1234567|1234\n"; // duplicate
        f << "202|Dr. Good|ENT|0300-1234567|1234\n";
    }
    {
        ofstream f(FOLDER + "/appointments.txt", ios::app);
        f << "3000|1|105|2026-99-99|10:00|Booked\n"; // bad date
        f << "3001|1|105|2026-12-30|10:00|Booked\n";
    }
    int skipped = loadAllData();
    check(skipped == 5, "5 damaged lines skipped");
    // the damaged lines go away at the next save, but the copy still has them
    saveDoctors();
    check(readFile("doctors.txt").find("200|Dr. Y|ENT") == string::npos, "damaged line gone after saving");
    check(readFile("doctors_backup.txt").find("200|Dr. Y|ENT") != string::npos, "damaged line kept in the backup");
    check(readFile("appointments_backup.txt").find("2026-99-99") != string::npos, "appointments backed up too");
    check(!filesystem::exists(FOLDER + "/patients_backup.txt"), "no backup for a file with no damage");
    check(findDoctorIndex(202) != -1 && findAppointmentIndex(3001) != -1, "good lines after damage still load");

    // ---- passwords and login (reload fresh sample data first)
    startFresh();
    int id = -1;
    check(checkLogin(ROLE_ADMIN, "admin", "admin123", id, err) && id == 0, "admin login");
    expectFail(checkLogin(ROLE_ADMIN, "admin", "wrong", id, err), err, "admin wrong password");
    expectFail(checkLogin(ROLE_ADMIN, "", "admin123", id, err), err, "admin empty username");
    check(checkLogin(ROLE_DOCTOR, " 101 ", "1234", id, err) && id == 101, "doctor login");
    expectFail(checkLogin(ROLE_DOCTOR, "101", "", id, err), err, "doctor empty password");
    expectFail(checkLogin(ROLE_DOCTOR, "10a", "1234", id, err), err, "doctor ID with letters");
    expectFail(checkLogin(ROLE_DOCTOR, "999", "1234", id, err), err, "unknown doctor");
    expectFail(checkLogin(ROLE_DOCTOR, "101", "4321", id, err), err, "doctor wrong password");
    check(checkLogin(ROLE_PATIENT, "3", "1234", id, err) && id == 3, "patient login");
    expectFail(checkLogin(ROLE_PATIENT, "3", "1235", id, err), err, "patient wrong password");
    expectFail(checkLogin(ROLE_PATIENT, "0", "1234", id, err), err, "patient ID 0");
    expectFail(isValidPassword("abc", err), err, "password too short");
    expectFail(isValidPassword("has space", err), err, "password with space");
    expectFail(isValidPassword("a|bcd", err), err, "password with |");
    expectFail(isValidPassword("123456789012345678901", err), err, "password too long");
    Doctor noPass = { 150, "Dr. No Pass", "ENT", "0300-1234567", "" };
    expectFail(addDoctor(noPass, err), err, "doctor without password");
    Patient pNoPass = { 50, "No Pass", 30, "Flu", "" };
    expectFail(addPatient(pNoPass, err), err, "patient without password");
    Patient pGood = { 50, "Has Pass", 30, "Flu", "secret1" };
    check(addPatient(pGood, err), "patient with password added: " + err);
    loadAllData();
    check(checkLogin(ROLE_PATIENT, "50", "secret1", id, err), "password saved and reloaded");

    // ---- an appointment line with a status that is not Booked/Completed is skipped
    {
        ofstream g(FOLDER + "/appointments.txt", ios::app);
        g << "3101|1|101|2026-12-30|11:00|Maybe\n";
    }
    skipped = loadAllData();
    check(skipped == 1, "bad-status line skipped");

    // ---- completing appointments
    expectFail(completeAppointment(1001, "2026-12-13", err), err, "complete before its date");
    check(completeAppointment(1001, "2026-12-14", err), "complete on its date: " + err);
    check(appointmentStatusText(appointments[findAppointmentIndex(1001)], "2026-12-20") == "Completed",
          "status text Completed");
    expectFail(completeAppointment(1001, "2026-12-20", err), err, "complete twice");
    expectFail(cancelAppointment(1001, err), err, "cancel a completed appointment");
    expectFail(rescheduleAppointment(1001, 101, "2026-12-29", "10:00", "2026-12-14 09:00", err), err,
               "reschedule a completed appointment");
    expectFail(completeAppointment(4242, "2026-12-20", err), err, "complete missing appointment");
    loadAllData();
    check(appointments[findAppointmentIndex(1001)].status == STATUS_COMPLETED, "completed status saved");
    check(appointmentStatusText(appointments[findAppointmentIndex(1002)], "2026-12-14") == "Today" &&
          appointmentStatusText(appointments[findAppointmentIndex(1002)], "2026-12-01") == "Upcoming" &&
          appointmentStatusText(appointments[findAppointmentIndex(1002)], "2026-12-20") == "Past",
          "status text Today / Upcoming / Past");
    int order[3] = { findAppointmentIndex(1005), findAppointmentIndex(1002), findAppointmentIndex(1001) };
    sortByDateTime(order, 3);
    check(appointments[order[0]].id == 1001 && appointments[order[1]].id == 1002 &&
          appointments[order[2]].id == 1005, "sort by date and time");

    // ---- patients
    startFresh();
    check(nextPatientId() == 6, "next patient id");
    Patient p = { 6, "  Hamza Ali  ", 29, " Fever ", "5555" };
    Patient wrong = p; wrong.name = "   ";
    expectFail(addPatient(wrong, err), err, "empty patient name");
    wrong = p; wrong.name = string(51, 'a');
    expectFail(addPatient(wrong, err), err, "patient name too long");
    wrong = p; wrong.age = 0;
    expectFail(addPatient(wrong, err), err, "age 0");
    wrong = p; wrong.age = 121;
    expectFail(addPatient(wrong, err), err, "age 121");
    wrong = p; wrong.disease = "";
    expectFail(addPatient(wrong, err), err, "empty disease");
    wrong = p; wrong.disease = "Flu | Cold";
    expectFail(addPatient(wrong, err), err, "separator in disease");
    wrong = p; wrong.id = 1;
    expectFail(addPatient(wrong, err), err, "duplicate patient ID");
    check(patientCount == 5, "rejected patients change nothing");

    check(addPatient(p, err) && patientCount == 6, "add valid patient: " + err);
    check(patients[5].name == "Hamza Ali" && patients[5].disease == "Fever", "extra spaces removed");
    p.age = 30;
    check(updatePatient(p, err) && patients[5].age == 30, "update patient: " + err);
    wrong = p; wrong.id = 999;
    expectFail(updatePatient(wrong, err), err, "update missing patient");

    check(searchPatients(SEARCH_PATIENT_BY_NAME, "ALI", results) == 2, "search patient name, any case");
    check(searchPatients(SEARCH_PATIENT_BY_DISEASE, "diabetes", results) == 1 && results[0] == 2, "search disease");
    check(searchPatients(SEARCH_PATIENT_BY_ID, "4", results) == 1 && results[0] == 3, "search patient ID");
    check(searchPatients(SEARCH_PATIENT_BY_ID, "x4", results) == 0, "search patient ID with letters");

    // ---- deleting a patient moves the others left and removes their appointments
    check(countAppointmentsForPatient(1) == 1, "patient 1 has an appointment");
    expectFail(deletePatient(1, false, err), err, "delete patient with appointments");
    expectFail(deletePatient(999, true, err), err, "delete missing patient");
    check(deletePatient(1, true, err), "delete patient: " + err);
    check(findPatientIndex(1) == -1 && patients[0].id == 2 && patients[4].id == 6, "later patients moved left");
    check(patientCount == 5 && appointmentCount == 4 && countAppointmentsForPatient(1) == 0,
          "their appointments are gone");
    check(patientNameFor(2) == "Ayesha Khan" && patientNameFor(1) == "Unknown patient", "patient names");
    check(doctorNameFor(101) == "Dr. Sara Malik" && doctorNameFor(999) == "Unknown doctor", "doctor names");
    loadAllData();
    check(patientCount == 5 && appointmentCount == 4 && patients[4].age == 30, "patient changes saved");

    // ---- dynamic memory: the arrays start with room for 10 and grow
    startFresh();
    check(patientCount == 5 && patientCapacity == START_CAPACITY, "patients array starts with room for 10");
    Patient newPatient = { 0, "Extra Patient", 40, "Flu", "1234" };
    bool allAdded = true;
    for (int i = 0; i < 20; i++) {
        newPatient.id = nextPatientId();
        allAdded = addPatient(newPatient, err) && allAdded;
    }
    check(allAdded && patientCount == 25 && patientCapacity == 40, "array grew from 10 to 20 to 40");
    check(patients[0].name == "Ali Raza" && patients[24].id == 25, "records kept when the array grew");
    loadAllData();
    check(patientCount == 25 && patients[24].id == 25, "grown list saved and loaded again");

    Appointment more = { 0, 2, 101, "2026-12-20", "", STATUS_BOOKED };
    const string times[8] = { "09:00", "09:30", "10:00", "10:30", "11:00", "11:30", "12:00", "12:30" };
    allAdded = true;
    for (int i = 0; i < 8; i++) {
        more.id = nextAppointmentId();
        more.time = times[i];
        allAdded = bookAppointment(more, "2026-12-13 09:00", err) && allAdded;
    }
    check(allAdded && appointmentCount == 13 && appointmentCapacity == 20, "appointments array grew to 20");

    // ---- the MAX_ limit still holds
    for (int i = patientCount; i < MAX_PATIENTS; i++) {
        newPatient.id = nextPatientId();
        addPatient(newPatient, err);
    }
    check(patientCount == MAX_PATIENTS && patientCapacity == MAX_PATIENTS, "array grows up to the limit");
    newPatient.id = nextPatientId();
    expectFail(addPatient(newPatient, err), err, "add patient past the limit");
    Doctor newDoctor = { 0, "Dr. Extra", "ENT", "0300-1234567", "abcd" };
    while (doctorCount < MAX_DOCTORS) {
        newDoctor.id = nextDoctorId();
        addDoctor(newDoctor, err);
    }
    newDoctor.id = nextDoctorId();
    expectFail(addDoctor(newDoctor, err), err, "doctor list full");
    // Fill the appointments list: 48 half-hour slots a day, over five days
    for (int i = 0; appointmentCount < MAX_APPOINTMENTS; i++) {
        int minutes = (i % 48) * 30;
        string hh = (minutes / 60 < 10 ? "0" : "") + to_string(minutes / 60);
        more.id = nextAppointmentId();
        more.date = "2027-01-0" + to_string(1 + i / 48);
        more.time = hh + (minutes % 60 == 0 ? ":00" : ":30");
        bookAppointment(more, "2026-12-13 09:00", err);
    }
    more.id = nextAppointmentId();
    more.date = "2027-01-09";
    expectFail(bookAppointment(more, "2026-12-13 09:00", err), err, "appointment list full");

    // ---- pointers: findPatient() gives the address of the record
    startFresh();
    Patient* found = findPatient(3);
    check(found != nullptr && found == &patients[2] && found->name == "Usman Tariq", "findPatient points at the record");
    found->age = 53;
    check(patients[2].age == 53, "changing through the pointer changes the array");
    check(findPatient(999) == nullptr && findDoctor(999) == nullptr && findAppointment(1) == nullptr,
          "missing records give nullptr");
    Appointment* booked = findAppointment(1003);
    check(booked != nullptr && booked->patientId == 4 && findDoctor(booked->doctorId)->name == "Dr. Hina Shah",
          "pointer to appointment and its doctor");

    // ---- giving the memory back
    freeAllData();
    check(patients == nullptr && doctors == nullptr && appointments == nullptr &&
          patientCount == 0 && patientCapacity == 0, "freeAllData gives the memory back");

    cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
