// database.cpp
// Loading and saving the three text files, finding records by ID, and the
// small text-checking helpers that the rest of the program uses.

#include "database.h"

#include <cctype>    // isspace()
#include <ctime>     // time() and strftime(), for the sample dates
#include <fstream>   // ifstream and ofstream for reading and writing files
#include <sstream>   // stringstream, used to split a line at each '|'

// The actual arrays. Everything else in the program uses these through
// the "extern" lines in database.h. They start as nullptr (no array yet).
// The first makeRoomFor...() call creates them with new[].
Patient* patients = nullptr;
int patientCount = 0;
int patientCapacity = 0;

Doctor* doctors = nullptr;
int doctorCount = 0;
int doctorCapacity = 0;

Appointment* appointments = nullptr;
int appointmentCount = 0;
int appointmentCapacity = 0;

// Where the files are kept. "." means the current folder until main.cpp
// changes it.
static string dataFolder = ".";

static const string PATIENTS_FILE = "patients.txt";
static const string DOCTORS_FILE = "doctors.txt";
static const string APPOINTMENTS_FILE = "appointments.txt";


// ---------------------------------------------------------------------
// Text helpers
// ---------------------------------------------------------------------

// Returns the text without any spaces, tabs or newlines at the start or end.
string trim(const string& text)
{
    int start = 0;
    int end = (int)text.length() - 1;

    // Move start forward past any spaces at the beginning
    while (start <= end && isspace((unsigned char)text[start])) {
        start++;
    }
    // Move end backward past any spaces at the end
    while (end >= start && isspace((unsigned char)text[end])) {
        end--;
    }
    return text.substr(start, end - start + 1);
}

bool isBlank(const string& text)
{
    return trim(text).empty();
}

// Turns every capital letter into a small letter, so that searching for
// "ali" also finds "Ali".
static string toLowerCase(string text)
{
    for (int i = 0; i < (int)text.length(); i++) {
        if (text[i] >= 'A' && text[i] <= 'Z') {
            text[i] = text[i] + ('a' - 'A');
        }
    }
    return text;
}

// True if query appears anywhere inside text, ignoring capital letters.
bool containsIgnoreCase(const string& text, const string& query)
{
    return toLowerCase(text).find(toLowerCase(query)) != string::npos;
}

// A '|' inside a name would break our file format, so we refuse it.
bool hasSeparator(const string& text)
{
    return text.find(FIELD_SEPARATOR) != string::npos;
}

// Turns text like "42" into the number 42. Returns false for anything that
// is not a whole number, for example "", "12a" or "3.5".
// We wrote this ourselves instead of using stoi(), because stoi("12a")
// quietly gives back 12 and we want that to count as a mistake.
bool parseInteger(const string& text, int& value)
{
    string s = trim(text);

    // Allow a minus sign at the front
    int i = 0;
    bool negative = false;
    if (!s.empty() && s[0] == '-') {
        negative = true;
        i = 1;
    }

    // Need at least one digit. More than 9 digits might not fit in an int.
    int digitCount = (int)s.length() - i;
    if (digitCount < 1 || digitCount > 9) {
        return false;
    }

    // Build the number one digit at a time: "42" -> 4 -> 4*10 + 2 = 42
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

// Checks a date written as YYYY-MM-DD, including how many days the month
// has (so 2026-02-30 is rejected).
bool isValidDate(const string& date)
{
    // It must be exactly 10 characters with dashes in the right places
    if (date.length() != 10 || date[4] != '-' || date[7] != '-') {
        return false;
    }

    int year, month, day;
    if (!parseInteger(date.substr(0, 4), year) ||
        !parseInteger(date.substr(5, 2), month) ||
        !parseInteger(date.substr(8, 2), day)) {
        return false;
    }
    if (year < 2000 || year > 2100 || month < 1 || month > 12) {
        return false;
    }

    // February has 29 days in a leap year
    int daysInMonth[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    bool leapYear = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    if (leapYear) {
        daysInMonth[1] = 29;
    }
    return day >= 1 && day <= daysInMonth[month - 1];
}

// Checks a time written as HH:MM on a 24-hour clock.
bool isValidTime(const string& time)
{
    if (time.length() != 5 || time[2] != ':') {
        return false;
    }

    int hour, minute;
    if (!parseInteger(time.substr(0, 2), hour) || !parseInteger(time.substr(3, 2), minute)) {
        return false;
    }
    return hour >= 0 && hour <= 23 && minute >= 0 && minute <= 59;
}

// A phone number may contain digits, spaces and dashes, and may start
// with a '+'. It must have between 7 and 15 digits in total.
bool isValidPhone(const string& phone)
{
    string s = trim(phone);
    int digitCount = 0;

    for (int i = 0; i < (int)s.length(); i++) {
        char c = s[i];
        if (c >= '0' && c <= '9') {
            digitCount++;
        } else if (c == '+' && i == 0) {
            // a + at the very start is fine
        } else if (c != '-' && c != ' ') {
            return false;   // any other character is not allowed
        }
    }
    return digitCount >= 7 && digitCount <= 15;
}


// ---------------------------------------------------------------------
// Dynamic memory: growing the arrays
// ---------------------------------------------------------------------

// The new size for a full array: START_CAPACITY the first time, then
// double, but never more than the limit.
static int biggerCapacity(int capacity, int limit)
{
    int bigger = capacity * 2;
    if (capacity == 0) {
        bigger = START_CAPACITY;
    }
    if (bigger > limit) {
        bigger = limit;
    }
    return bigger;
}

bool makeRoomForPatient()
{
    if (patientCount < patientCapacity) {
        return true;    // there is still a free place
    }
    if (patientCapacity >= MAX_PATIENTS) {
        return false;   // the list is as big as we allow
    }

    // Ask for a bigger block of memory. new[] gives back its address.
    int newCapacity = biggerCapacity(patientCapacity, MAX_PATIENTS);
    Patient* bigger = new Patient[newCapacity];

    // Copy the records we already have into the new array
    for (int i = 0; i < patientCount; i++) {
        bigger[i] = patients[i];
    }

    // Give the old array's memory back, or it would be lost (a memory
    // leak). delete[] on nullptr does nothing, so the first time is safe.
    delete[] patients;

    // From now on 'patients' points at the new array
    patients = bigger;
    patientCapacity = newCapacity;
    return true;
}

// The same steps as makeRoomForPatient(), for the doctors array
bool makeRoomForDoctor()
{
    if (doctorCount < doctorCapacity) {
        return true;
    }
    if (doctorCapacity >= MAX_DOCTORS) {
        return false;
    }
    int newCapacity = biggerCapacity(doctorCapacity, MAX_DOCTORS);
    Doctor* bigger = new Doctor[newCapacity];
    for (int i = 0; i < doctorCount; i++) {
        bigger[i] = doctors[i];
    }
    delete[] doctors;
    doctors = bigger;
    doctorCapacity = newCapacity;
    return true;
}

// The same steps again, for the appointments array
bool makeRoomForAppointment()
{
    if (appointmentCount < appointmentCapacity) {
        return true;
    }
    if (appointmentCapacity >= MAX_APPOINTMENTS) {
        return false;
    }
    int newCapacity = biggerCapacity(appointmentCapacity, MAX_APPOINTMENTS);
    Appointment* bigger = new Appointment[newCapacity];
    for (int i = 0; i < appointmentCount; i++) {
        bigger[i] = appointments[i];
    }
    delete[] appointments;
    appointments = bigger;
    appointmentCapacity = newCapacity;
    return true;
}

void freeAllData()
{
    delete[] patients;
    delete[] doctors;
    delete[] appointments;

    // Set the pointers to nullptr so nothing can use the freed memory
    patients = nullptr;
    doctors = nullptr;
    appointments = nullptr;

    patientCount = doctorCount = appointmentCount = 0;
    patientCapacity = doctorCapacity = appointmentCapacity = 0;
}


// ---------------------------------------------------------------------
// Finding records by ID (simple linear search)
// ---------------------------------------------------------------------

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

// The pointer versions. &patients[index] is the address of that record in
// the array (the same as patients + index). nullptr means "points at nothing".
Patient* findPatient(int id)
{
    int index = findPatientIndex(id);
    if (index == -1) {
        return nullptr;
    }
    return &patients[index];
}

Doctor* findDoctor(int id)
{
    int index = findDoctorIndex(id);
    if (index == -1) {
        return nullptr;
    }
    return &doctors[index];
}

Appointment* findAppointment(int id)
{
    int index = findAppointmentIndex(id);
    if (index == -1) {
        return nullptr;
    }
    return &appointments[index];
}


// ---------------------------------------------------------------------
// Loading the files
// ---------------------------------------------------------------------

void setDataFolder(const string& folder)
{
    dataFolder = folder;
}

// Joins the folder and the file name, e.g. "C:/hms" + "patients.txt"
static string filePath(const string& fileName)
{
    return dataFolder + "/" + fileName;
}

static bool fileExists(const string& fileName)
{
    ifstream file(filePath(fileName));
    return file.is_open();
}

// Cuts one line like "1|Ali Raza|34|Hypertension|1234" into its fields.
// Returns how many fields the line had, so the caller can check it.
static int splitLine(const string& line, string fields[], int maxFields)
{
    stringstream stream(line);
    string field;
    int count = 0;

    while (getline(stream, field, FIELD_SEPARATOR)) {
        if (count < maxFields) {
            fields[count] = trim(field);
        }
        count++;
    }
    return count;
}

// Each load function reads its file line by line. A line is skipped if it
// has the wrong number of fields, a number that is not really a number, a
// blank name, or an ID we already loaded. Each function returns how many
// lines it skipped, so main.cpp can warn the user.

static int loadPatients()
{
    int skipped = 0;
    patientCount = 0;
    ifstream file(filePath(PATIENTS_FILE));
    string line;

    while (getline(file, line)) {
        if (isBlank(line)) {
            continue;   // ignore empty lines
        }

        string f[5];
        Patient p;
        bool ok = splitLine(line, f, 5) == 5 &&
                  parseInteger(f[0], p.id) &&
                  !f[1].empty() &&                  // every patient needs a name
                  parseInteger(f[2], p.age) &&
                  findPatientIndex(p.id) == -1 &&   // no two patients with the same ID
                  makeRoomForPatient();             // false only if the list is full
        if (!ok) {
            skipped++;
            continue;
        }

        p.name = f[1];
        p.disease = f[3];
        p.password = f[4];
        patients[patientCount] = p;
        patientCount++;
    }
    return skipped;
}

static int loadDoctors()
{
    int skipped = 0;
    doctorCount = 0;
    ifstream file(filePath(DOCTORS_FILE));
    string line;

    while (getline(file, line)) {
        if (isBlank(line)) {
            continue;
        }

        string f[5];
        Doctor d;
        bool ok = splitLine(line, f, 5) == 5 &&
                  parseInteger(f[0], d.id) &&
                  !f[1].empty() &&
                  findDoctorIndex(d.id) == -1 &&
                  makeRoomForDoctor();
        if (!ok) {
            skipped++;
            continue;
        }

        d.name = f[1];
        d.specialization = f[2];
        d.phone = f[3];
        d.password = f[4];
        doctors[doctorCount] = d;
        doctorCount++;
    }
    return skipped;
}

static int loadAppointments()
{
    int skipped = 0;
    appointmentCount = 0;
    ifstream file(filePath(APPOINTMENTS_FILE));
    string line;

    while (getline(file, line)) {
        if (isBlank(line)) {
            continue;
        }

        string f[6];
        Appointment a;
        bool ok = splitLine(line, f, 6) == 6 &&
                  parseInteger(f[0], a.id) &&
                  parseInteger(f[1], a.patientId) &&
                  parseInteger(f[2], a.doctorId) &&
                  isValidDate(f[3]) && isValidTime(f[4]) &&
                  (f[5] == STATUS_BOOKED || f[5] == STATUS_COMPLETED) &&
                  findAppointmentIndex(a.id) == -1 &&
                  makeRoomForAppointment();
        if (!ok) {
            skipped++;
            continue;
        }

        a.date = f[3];
        a.time = f[4];
        a.status = f[5];
        appointments[appointmentCount] = a;
        appointmentCount++;
    }
    return skipped;
}

// The date this many days from today, as YYYY-MM-DD (0 = today, 1 = tomorrow)
static string dateFromToday(int days)
{
    // time() counts in seconds, so we add a day's worth of seconds per day
    time_t seconds = time(nullptr) + days * 24 * 60 * 60;
    char text[11];   // 10 characters, plus the '\0' that ends the text
    strftime(text, sizeof(text), "%Y-%m-%d", localtime(&seconds));
    return text;
}

// Puts a few sample records in the arrays, so the program has something to
// show the first time it is run. Everyone's password is 1234. The sample
// appointments are for today and the next two days.
static void addSampleData()
{
    string today = dateFromToday(0);
    string tomorrow = dateFromToday(1);
    string dayAfter = dateFromToday(2);

    Patient samplePatients[5] = {
        { 1, "Ali Raza", 34, "Hypertension", "1234" },
        { 2, "Ayesha Khan", 27, "Migraine", "1234" },
        { 3, "Usman Tariq", 52, "Type 2 Diabetes", "1234" },
        { 4, "Fatima Noor", 8, "Asthma", "1234" },
        { 5, "Bilal Ahmed", 45, "Lower back pain", "1234" }
    };
    Doctor sampleDoctors[5] = {
        { 101, "Dr. Sara Malik", "Cardiology", "0300-1234567", "1234" },
        { 102, "Dr. Imran Qureshi", "Neurology", "0321-7654321", "1234" },
        { 103, "Dr. Hina Shah", "Pediatrics", "0333-1112233", "1234" },
        { 104, "Dr. Kamran Javed", "Orthopedics", "0345-9988776", "1234" },
        { 105, "Dr. Zainab Iqbal", "General Physician", "0312-4455667", "1234" }
    };
    Appointment sampleAppointments[5] = {
        { 1001, 1, 101, today, "10:00", STATUS_BOOKED },
        { 1002, 2, 102, today, "11:30", STATUS_BOOKED },
        { 1003, 4, 103, tomorrow, "09:30", STATUS_BOOKED },
        { 1004, 3, 105, tomorrow, "14:00", STATUS_BOOKED },
        { 1005, 5, 104, dayAfter, "12:00", STATUS_BOOKED }
    };

    patientCount = doctorCount = appointmentCount = 0;
    for (int i = 0; i < 5; i++) {
        makeRoomForPatient();
        patients[patientCount] = samplePatients[i];
        patientCount++;

        makeRoomForDoctor();
        doctors[doctorCount] = sampleDoctors[i];
        doctorCount++;

        makeRoomForAppointment();
        appointments[appointmentCount] = sampleAppointments[i];
        appointmentCount++;
    }
}

// Copies a data file line by line, for example patients.txt into
// patients_backup.txt. The next save writes the file again without its
// damaged lines, so this copy is the only place they can still be found.
static void backUpFile(const string& fileName, const string& backupName)
{
    ifstream original(filePath(fileName));
    ofstream copy(filePath(backupName));
    string line;

    while (getline(original, line)) {
        copy << line << "\n";
    }
}

int loadAllData()
{
    // First run: none of the files exist yet
    if (!fileExists(PATIENTS_FILE) && !fileExists(DOCTORS_FILE) &&
        !fileExists(APPOINTMENTS_FILE)) {
        addSampleData();
        savePatients();
        saveDoctors();
        saveAppointments();
        return 0;
    }

    int badPatients = loadPatients();
    int badDoctors = loadDoctors();
    int badAppointments = loadAppointments();

    // Only copy the files that really have damaged lines in them
    if (badPatients > 0) {
        backUpFile(PATIENTS_FILE, "patients_backup.txt");
    }
    if (badDoctors > 0) {
        backUpFile(DOCTORS_FILE, "doctors_backup.txt");
    }
    if (badAppointments > 0) {
        backUpFile(APPOINTMENTS_FILE, "appointments_backup.txt");
    }
    return badPatients + badDoctors + badAppointments;
}


// ---------------------------------------------------------------------
// Saving the files
// The whole file is written again after every change. With at most a few
// hundred records this is fast, and it is much simpler than editing one
// line in the middle of a file.
// ---------------------------------------------------------------------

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
