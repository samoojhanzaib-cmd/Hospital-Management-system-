#include "database.h"

#include <fstream>
#include <sstream>

// ---------- The actual arrays and counters ----------
Patient patients[MAX_PATIENTS];
int patientCount = 0;

Doctor doctors[MAX_DOCTORS];
int doctorCount = 0;

Appointment appointments[MAX_APPOINTMENTS];
int appointmentCount = 0;

static string dataFolder = ".";

static const string PATIENTS_FILE = "patients.txt";
static const string DOCTORS_FILE = "doctors.txt";
static const string APPOINTMENTS_FILE = "appointments.txt";

// The most damaged-line messages we list in the startup report
static const int MAX_REPORTED_PROBLEMS = 10;

// =====================================================================
//  Text helpers
// =====================================================================

string trim(const string& text)
{
    int start = 0;
    int end = (int)text.length() - 1;
    while (start <= end && (text[start] == ' ' || text[start] == '\t' ||
                            text[start] == '\r' || text[start] == '\n')) {
        start++;
    }
    while (end >= start && (text[end] == ' ' || text[end] == '\t' ||
                            text[end] == '\r' || text[end] == '\n')) {
        end--;
    }
    return text.substr(start, end - start + 1);
}

bool isBlank(const string& text)
{
    return trim(text).empty();
}

string toLowerCase(const string& text)
{
    string result = text;
    for (int i = 0; i < (int)result.length(); i++) {
        if (result[i] >= 'A' && result[i] <= 'Z') {
            result[i] = result[i] - 'A' + 'a';
        }
    }
    return result;
}

bool containsIgnoreCase(const string& text, const string& query)
{
    return toLowerCase(text).find(toLowerCase(query)) != string::npos;
}

bool hasSeparator(const string& text)
{
    return text.find(FIELD_SEPARATOR) != string::npos;
}

// Accepts an optional leading '-' followed by 1 to 9 digits.
// Anything else ("12a", "", "3.5", "  ") is rejected.
bool parseInteger(const string& text, int& value)
{
    string s = trim(text);
    if (s.empty()) {
        return false;
    }

    int i = 0;
    bool negative = false;
    if (s[0] == '-') {
        negative = true;
        i = 1;
    }

    int digits = (int)s.length() - i;
    if (digits < 1 || digits > 9) {
        return false;
    }

    int result = 0;
    for (; i < (int)s.length(); i++) {
        if (s[i] < '0' || s[i] > '9') {
            return false;
        }
        result = result * 10 + (s[i] - '0');
    }

    value = negative ? -result : result;
    return true;
}

static bool allDigits(const string& text)
{
    if (text.empty()) {
        return false;
    }
    for (int i = 0; i < (int)text.length(); i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
    }
    return true;
}

bool isValidDate(const string& date)
{
    // Must look exactly like YYYY-MM-DD
    if (date.length() != 10 || date[4] != '-' || date[7] != '-') {
        return false;
    }
    string yearText = date.substr(0, 4);
    string monthText = date.substr(5, 2);
    string dayText = date.substr(8, 2);
    if (!allDigits(yearText) || !allDigits(monthText) || !allDigits(dayText)) {
        return false;
    }

    int year = stoi(yearText);
    int month = stoi(monthText);
    int day = stoi(dayText);
    if (year < 2000 || year > 2100 || month < 1 || month > 12) {
        return false;
    }

    int daysInMonth[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    bool leapYear = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (leapYear) {
        daysInMonth[1] = 29;
    }
    return day >= 1 && day <= daysInMonth[month - 1];
}

bool isValidTime(const string& time)
{
    // Must look exactly like HH:MM
    if (time.length() != 5 || time[2] != ':') {
        return false;
    }
    string hourText = time.substr(0, 2);
    string minuteText = time.substr(3, 2);
    if (!allDigits(hourText) || !allDigits(minuteText)) {
        return false;
    }
    int hour = stoi(hourText);
    int minute = stoi(minuteText);
    return hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
}

bool isValidPhone(const string& phone)
{
    string s = trim(phone);
    int digitCount = 0;
    for (int i = 0; i < (int)s.length(); i++) {
        char c = s[i];
        if (c >= '0' && c <= '9') {
            digitCount++;
        } else if (c == '+' && i == 0) {
            // a leading + is fine (international numbers)
        } else if (c != '-' && c != ' ') {
            return false;
        }
    }
    return digitCount >= 7 && digitCount <= 15;
}

// Splits "a|b|c" into fields. Returns how many fields the line really has,
// even if that is more than maxFields (so the caller can spot bad lines).
static int splitLine(const string& line, string fields[], int maxFields)
{
    int count = 0;
    string current;
    stringstream stream(line);
    while (getline(stream, current, FIELD_SEPARATOR)) {
        if (count < maxFields) {
            fields[count] = trim(current);
        }
        count++;
    }
    // "a|b|" ends with an empty last field that getline does not return
    if (!line.empty() && line[line.length() - 1] == FIELD_SEPARATOR) {
        if (count < maxFields) {
            fields[count] = "";
        }
        count++;
    }
    return count;
}

// =====================================================================
//  Lookups
// =====================================================================

int findPatientIndex(int id)
{
    for (int i = 0; i < patientCount; i++) {
        if (patients[i].id == id) {
            return i;
        }
    }
    return -1;
}

int findDoctorIndex(int id)
{
    for (int i = 0; i < doctorCount; i++) {
        if (doctors[i].id == id) {
            return i;
        }
    }
    return -1;
}

int findAppointmentIndex(int id)
{
    for (int i = 0; i < appointmentCount; i++) {
        if (appointments[i].id == id) {
            return i;
        }
    }
    return -1;
}

// =====================================================================
//  File paths
// =====================================================================

void setDataFolder(const string& folder)
{
    dataFolder = folder.empty() ? "." : folder;
}

string getDataFolder()
{
    return dataFolder;
}

static string filePath(const string& fileName)
{
    return dataFolder + "/" + fileName;
}

static bool fileExists(const string& fileName)
{
    ifstream file(filePath(fileName));
    return file.is_open();
}

// Adds one line to the startup report (up to a limit)
static void reportProblem(string& report, int& problems, const string& fileName,
                          int lineNumber, const string& reason)
{
    problems++;
    if (problems <= MAX_REPORTED_PROBLEMS) {
        report += fileName + " line " + to_string(lineNumber) + ": " + reason + "\n";
    }
}

// =====================================================================
//  Loading
// =====================================================================

static void loadPatients(string& report, int& problems)
{
    patientCount = 0;
    ifstream file(filePath(PATIENTS_FILE));
    if (!file.is_open()) {
        return;  // no file yet: start with an empty list
    }

    string line;
    int lineNumber = 0;
    while (getline(file, line)) {
        lineNumber++;
        if (isBlank(line)) {
            continue;
        }

        string f[5];
        Patient p;
        int fieldCount = splitLine(line, f, 5);
        if (fieldCount == 4) {
            f[4] = DEFAULT_PASSWORD;   // saved before passwords existed
        }
        if (fieldCount != 4 && fieldCount != 5) {
            reportProblem(report, problems, PATIENTS_FILE, lineNumber, "expected 5 fields");
        } else if (!parseInteger(f[0], p.id) || p.id <= 0) {
            reportProblem(report, problems, PATIENTS_FILE, lineNumber, "invalid ID");
        } else if (findPatientIndex(p.id) != -1) {
            reportProblem(report, problems, PATIENTS_FILE, lineNumber, "duplicate ID");
        } else if (f[1].empty()) {
            reportProblem(report, problems, PATIENTS_FILE, lineNumber, "empty name");
        } else if (!parseInteger(f[2], p.age) || p.age < 1 || p.age > 120) {
            reportProblem(report, problems, PATIENTS_FILE, lineNumber, "invalid age");
        } else if (f[4].empty()) {
            reportProblem(report, problems, PATIENTS_FILE, lineNumber, "empty password");
        } else if (patientCount >= MAX_PATIENTS) {
            reportProblem(report, problems, PATIENTS_FILE, lineNumber, "patient list is full");
        } else {
            p.name = f[1];
            p.disease = f[3];
            p.password = f[4];
            patients[patientCount] = p;
            patientCount++;
        }
    }
}

static void loadDoctors(string& report, int& problems)
{
    doctorCount = 0;
    ifstream file(filePath(DOCTORS_FILE));
    if (!file.is_open()) {
        return;
    }

    string line;
    int lineNumber = 0;
    while (getline(file, line)) {
        lineNumber++;
        if (isBlank(line)) {
            continue;
        }

        string f[5];
        Doctor d;
        int fieldCount = splitLine(line, f, 5);
        if (fieldCount == 4) {
            f[4] = DEFAULT_PASSWORD;   // saved before passwords existed
        }
        if (fieldCount != 4 && fieldCount != 5) {
            reportProblem(report, problems, DOCTORS_FILE, lineNumber, "expected 5 fields");
        } else if (!parseInteger(f[0], d.id) || d.id <= 0) {
            reportProblem(report, problems, DOCTORS_FILE, lineNumber, "invalid ID");
        } else if (findDoctorIndex(d.id) != -1) {
            reportProblem(report, problems, DOCTORS_FILE, lineNumber, "duplicate ID");
        } else if (f[1].empty() || f[2].empty()) {
            reportProblem(report, problems, DOCTORS_FILE, lineNumber, "empty name or specialization");
        } else if (f[4].empty()) {
            reportProblem(report, problems, DOCTORS_FILE, lineNumber, "empty password");
        } else if (doctorCount >= MAX_DOCTORS) {
            reportProblem(report, problems, DOCTORS_FILE, lineNumber, "doctor list is full");
        } else {
            d.name = f[1];
            d.specialization = f[2];
            d.phone = f[3];
            d.password = f[4];
            doctors[doctorCount] = d;
            doctorCount++;
        }
    }
}

static void loadAppointments(string& report, int& problems)
{
    appointmentCount = 0;
    ifstream file(filePath(APPOINTMENTS_FILE));
    if (!file.is_open()) {
        return;
    }

    string line;
    int lineNumber = 0;
    while (getline(file, line)) {
        lineNumber++;
        if (isBlank(line)) {
            continue;
        }

        string f[6];
        Appointment a;
        int fieldCount = splitLine(line, f, 6);
        if (fieldCount == 5) {
            f[5] = STATUS_BOOKED;   // saved before status existed
        }
        if (fieldCount != 5 && fieldCount != 6) {
            reportProblem(report, problems, APPOINTMENTS_FILE, lineNumber, "expected 6 fields");
        } else if (!parseInteger(f[0], a.id) || a.id <= 0) {
            reportProblem(report, problems, APPOINTMENTS_FILE, lineNumber, "invalid ID");
        } else if (findAppointmentIndex(a.id) != -1) {
            reportProblem(report, problems, APPOINTMENTS_FILE, lineNumber, "duplicate ID");
        } else if (!parseInteger(f[1], a.patientId) || a.patientId <= 0 ||
                   !parseInteger(f[2], a.doctorId) || a.doctorId <= 0) {
            reportProblem(report, problems, APPOINTMENTS_FILE, lineNumber, "invalid patient or doctor ID");
        } else if (!isValidDate(f[3]) || !isValidTime(f[4])) {
            reportProblem(report, problems, APPOINTMENTS_FILE, lineNumber, "invalid date or time");
        } else if (f[5] != STATUS_BOOKED && f[5] != STATUS_COMPLETED) {
            reportProblem(report, problems, APPOINTMENTS_FILE, lineNumber, "invalid status");
        } else if (appointmentCount >= MAX_APPOINTMENTS) {
            reportProblem(report, problems, APPOINTMENTS_FILE, lineNumber, "appointment list is full");
        } else {
            a.date = f[3];
            a.time = f[4];
            a.status = f[5];
            appointments[appointmentCount] = a;
            appointmentCount++;
        }
    }
}

// Sample records so the program looks alive on its very first run
static void seedSampleData()
{
    Patient samplePatients[5] = {
        { 1, "Ali Raza", 34, "Hypertension", DEFAULT_PASSWORD },
        { 2, "Ayesha Khan", 27, "Migraine", DEFAULT_PASSWORD },
        { 3, "Usman Tariq", 52, "Type 2 Diabetes", DEFAULT_PASSWORD },
        { 4, "Fatima Noor", 8, "Asthma", DEFAULT_PASSWORD },
        { 5, "Bilal Ahmed", 45, "Lower back pain", DEFAULT_PASSWORD }
    };
    Doctor sampleDoctors[5] = {
        { 101, "Dr. Sara Malik", "Cardiology", "0300-1234567", DEFAULT_PASSWORD },
        { 102, "Dr. Imran Qureshi", "Neurology", "0321-7654321", DEFAULT_PASSWORD },
        { 103, "Dr. Hina Shah", "Pediatrics", "0333-1112233", DEFAULT_PASSWORD },
        { 104, "Dr. Kamran Javed", "Orthopedics", "0345-9988776", DEFAULT_PASSWORD },
        { 105, "Dr. Zainab Iqbal", "General Physician", "0312-4455667", DEFAULT_PASSWORD }
    };
    Appointment sampleAppointments[5] = {
        { 1001, 1, 101, "2026-12-14", "10:00", STATUS_BOOKED },
        { 1002, 2, 102, "2026-12-14", "11:30", STATUS_BOOKED },
        { 1003, 4, 103, "2026-12-15", "09:30", STATUS_BOOKED },
        { 1004, 3, 105, "2026-12-15", "14:00", STATUS_BOOKED },
        { 1005, 5, 104, "2026-12-16", "12:00", STATUS_BOOKED }
    };

    for (int i = 0; i < 5; i++) {
        patients[i] = samplePatients[i];
        doctors[i] = sampleDoctors[i];
        appointments[i] = sampleAppointments[i];
    }
    patientCount = 5;
    doctorCount = 5;
    appointmentCount = 5;
}

int loadAllData(string& report)
{
    report = "";
    int problems = 0;

    bool firstRun = !fileExists(PATIENTS_FILE) &&
                    !fileExists(DOCTORS_FILE) &&
                    !fileExists(APPOINTMENTS_FILE);
    if (firstRun) {
        seedSampleData();
        savePatients();
        saveDoctors();
        saveAppointments();
        return 0;
    }

    loadPatients(report, problems);
    loadDoctors(report, problems);
    loadAppointments(report, problems);

    if (problems > MAX_REPORTED_PROBLEMS) {
        report += "...and " + to_string(problems - MAX_REPORTED_PROBLEMS) + " more.\n";
    }
    return problems;
}

// =====================================================================
//  Saving (the whole file is rewritten after every change)
// =====================================================================

bool savePatients()
{
    ofstream file(filePath(PATIENTS_FILE));
    if (!file.is_open()) {
        return false;
    }
    for (int i = 0; i < patientCount; i++) {
        file << patients[i].id << FIELD_SEPARATOR
             << patients[i].name << FIELD_SEPARATOR
             << patients[i].age << FIELD_SEPARATOR
             << patients[i].disease << FIELD_SEPARATOR
             << patients[i].password << "\n";
    }
    return file.good();
}

bool saveDoctors()
{
    ofstream file(filePath(DOCTORS_FILE));
    if (!file.is_open()) {
        return false;
    }
    for (int i = 0; i < doctorCount; i++) {
        file << doctors[i].id << FIELD_SEPARATOR
             << doctors[i].name << FIELD_SEPARATOR
             << doctors[i].specialization << FIELD_SEPARATOR
             << doctors[i].phone << FIELD_SEPARATOR
             << doctors[i].password << "\n";
    }
    return file.good();
}

bool saveAppointments()
{
    ofstream file(filePath(APPOINTMENTS_FILE));
    if (!file.is_open()) {
        return false;
    }
    for (int i = 0; i < appointmentCount; i++) {
        file << appointments[i].id << FIELD_SEPARATOR
             << appointments[i].patientId << FIELD_SEPARATOR
             << appointments[i].doctorId << FIELD_SEPARATOR
             << appointments[i].date << FIELD_SEPARATOR
             << appointments[i].time << FIELD_SEPARATOR
             << appointments[i].status << "\n";
    }
    return file.good();
}
