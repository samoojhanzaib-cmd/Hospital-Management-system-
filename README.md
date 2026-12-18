# Hospital Management System

CS110 (Fundamentals of Computer Programming) semester project: a desktop
Hospital Management System written in C++ with Qt Widgets.

**Team:** Jhanzeb Jameel (584642), Hassan Warind (585660)

## Features

The program opens on a **login screen**. Choose Admin, Doctor or Patient:

| Who | Logs in with | Sees |
|---|---|---|
| **Admin** | username `admin`, password `admin123` | The full system in three tabs (below) |
| **Doctor** | Doctor ID + password | **Doctor portal**: all their appointments, earliest first, with each patient's age and disease. They can mark an appointment as completed (on or after its date) or cancel it |
| **Patient** | Patient ID + password | **Patient portal**: their details, a form to book an appointment with any doctor (taken times are marked), and their own appointments, which they can cancel |

The sample doctors (101-105) and patients (1-5) all use the password `1234`.
The admin sets each doctor's and patient's password in the admin tabs.
**Log Out** (top right) goes back to the login screen.

The admin window has three tabs.

| Tab | Operations |
|---|---|
| **Patients** | Add, view in a table, search by name / disease / ID, update, delete |
| **Doctors** | Add, view in a table, search by specialization / name / ID, update, delete |
| **Appointments** | Book (patient and doctor are picked from lists, taken times are marked), view, search by appointment ID / patient ID / doctor ID / date, reschedule, cancel |

- All records are saved to text files after every change and loaded again
  when the program starts.
- Deleting a patient or doctor who still has appointments asks first, then
  cancels those appointments too.
- An appointment can only be booked if the patient and doctor exist and the
  doctor (and patient) are free at that date and time.
- Completed appointments cannot be cancelled or rescheduled.
- Every wrong input shows a message box and leaves the data unchanged.

## How to build and run

1. Install Qt (Qt 6 with the MinGW kit is fine) and Qt Creator.
2. Open `HospitalManagementSystem.pro` in Qt Creator.
3. Pick a kit, then press **Run**.

On the first run the program creates `patients.txt`, `doctors.txt` and
`appointments.txt` with sample records, next to the program file (the
build folder).
Delete the three files to start again with the sample data. The sample
appointments are for today and the next two days.

## Tests

`tests/logic_test.cpp` is a small console program that checks the logic
files (142 checks). Open `tests/logic_test.pro` in Qt Creator and press
**Run**. It prints the message for each wrong input it tries, and the number
of checks that passed and failed. It uses its own `test_data` folder, so the
real records are not touched.

## Project structure

| File | What it holds |
|---|---|
| `data.h` | The shared `Patient`, `Doctor` and `Appointment` structs and the list limits |
| `database.h/.cpp` | The record arrays (made with `new[]`, they grow when full), loading and saving the `.txt` files, `find...Index()` and pointer `find...()` lookups, and text/number/date checks |
| `patients.h/.cpp` | Patient logic: `addPatient()`, `updatePatient()`, `deletePatient()`, `searchPatients()` |
| `accounts.h/.cpp` | Logging in: `checkLogin()` and the password rules (`isValidPassword()`) |
| `doctors.h/.cpp` | Doctor logic: `addDoctor()`, `updateDoctor()`, `deleteDoctor()`, `searchDoctors()` |
| `appointments.h/.cpp` | Appointment logic: `bookAppointment()`, `rescheduleAppointment()`, `cancelAppointment()`, `searchAppointments()`, the double-booking check |
| `doctortab.h/.cpp` | The admin Doctors tab |
| `appointmenttab.h/.cpp` | The admin Appointments tab |
| `logindialog.h/.cpp` | The login screen |
| `patientportal.h/.cpp` | The patient portal (book and cancel own appointments) |
| `doctorportal.h/.cpp` | The doctor portal (own schedule, mark completed, cancel) |
| `patientform.h/.cpp` | The admin Patients tab |
| `uihelpers.h` | Small helpers shared by the screens (buttons, labels, the "Logged in as" bar, reading an ID box, table setup, time slots) |
| `style/app.qss` | The whole look of the app: colours, fonts, buttons, inputs, tables, tabs, dialogs |
| `resources.qrc` | Compiles `style/app.qss` and its icon into the program, so the look loads from any folder |
| `mainwindow.h/.cpp` | The admin window: a "Logged in as" bar with Log Out, and the three tabs |
| `main.cpp` | Loads all data, shows the login screen, then opens the right window (and the login screen again after Log Out) |
| `tests/` | The console test program for the logic files |
| `hospital0.cpp` | The original console version of the patient module (not part of the Qt build) |

The logic files (`database`, `accounts`, `patients`, `doctors`, `appointments`) are plain C++ with
no Qt code: structs, dynamic arrays (`new[]`/`delete[]`) with counters,
pointers, functions, references, `switch`, strings, loops and `fstream`. The `...tab` files only read the screen, call those functions
and show the result.

### Data file format

One record per line, fields separated by `|`, so names with spaces stay
in one field:

```
patients.txt      1|Ali Raza|34|Hypertension|1234
doctors.txt       101|Dr. Sara Malik|Cardiology|0300-1234567|1234
appointments.txt  1001|1|101|2026-12-14|10:00|Booked
```

The last field is the password (patients and doctors) or the status,
`Booked` or `Completed` (appointments).

Blank lines are ignored. Damaged lines (wrong number of fields, bad ID,
blank name, bad date, a repeated ID...) are skipped, and a message box
says how many were skipped when the program starts. The original file is
copied first (for example to `patients_backup.txt`), because the next save
writes the file again without the damaged lines.

## Styling

All styling lives in `style/app.qss`. Screens pick a look by setting a
property instead of writing their own styles, for example:

```cpp
button->setProperty("variant", "primary");   // the main action; or "danger"
label->setProperty("role", "sectionTitle");   // a bold heading; see the top of app.qss
```

`makeButton()` and `makeLabel()` in `uihelpers.h` do this for you. Plain widgets with no property still get the base look automatically.

## Validation test checklist

Each of these should show a message box and change nothing:

| # | Where | Wrong input |
|---|---|---|
| 1 | Doctors | Empty doctor name |
| 2 | Doctors | Empty specialization |
| 3 | Doctors | Letters in the Doctor ID box (e.g. `12a`) |
| 4 | Doctors | Doctor ID `0` or `-5` |
| 5 | Doctors | Doctor ID that already exists |
| 6 | Doctors | Phone number with letters or too few digits |
| 7 | Doctors | Update or delete an ID that does not exist |
| 8 | Appointments | Reschedule with a different patient picked |
| 9 | Appointments | Reschedule without changing the doctor, date or time |
| 10 | Appointments | Same doctor, same date and time as another appointment |
| 11 | Appointments | Same patient booked twice at the same date and time |
| 12 | Appointments | Date in the past, or a time that has already passed today |
| 13 | Appointments | Cancel or reschedule a completed appointment |
| 14 | Appointments | Reschedule or cancel with no appointment selected |
| 15 | All | Search with an empty box, or a date not written as YYYY-MM-DD |
| 16 | All | A name, disease, specialization or phone containing the `\|` character |
| 17 | Startup | A damaged line typed into one of the `.txt` files |
| 18 | All | A full list (100 patients / 100 doctors / 200 appointments) |
| 19 | Patients | Empty name or disease |
| 20 | Patients | Age empty, with letters, or outside 1 to 120 |
| 21 | Patients | Patient ID with letters, `0`, or one that already exists |
| 22 | Patients | Update or delete a patient ID that does not exist |
| 23 | Patients / Doctors | Password empty, shorter than 4 or longer than 20 characters, or with a space |
| 24 | Login | Empty username/ID or password |
| 25 | Login | Letters in the ID, or an ID that does not exist |
| 26 | Login | Wrong password |
| 27 | Patient portal | Booking a time the doctor (or the patient) already has |
| 28 | Patient portal | Cancelling a past or completed appointment, or with nothing selected |
| 29 | Doctor portal | Marking a future appointment as completed, or one that is already completed |
| 30 | Doctor portal | Cancelling a completed appointment |

Persistence check: add a doctor and book an appointment, close the
program, open it again, and the records are still there.
