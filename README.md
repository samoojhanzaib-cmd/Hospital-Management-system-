# Hospital Management System

CS110 (Fundamentals of Computer Programming) semester project: a desktop
Hospital Management System written in C++ with Qt Widgets.

**Team:** Jhanzeb Jameel (584642), Hassan Warind (585660)

## Features

The main window has three tabs.

| Tab | Operations |
|---|---|
| **Patients** | Add, view in a table, search by ID, update, delete *(in progress, Jhanzeb)* |
| **Doctors** | Add, view in a table, search by specialization / name / ID, update, delete |
| **Appointments** | Book, view, search by appointment ID / patient ID / doctor ID / date, reschedule, cancel |

- All records are saved to text files after every change and loaded again
  when the program starts.
- An appointment can only be booked if the patient and doctor exist and the
  doctor (and patient) are free at that date and time.
- Every wrong input shows a message box and leaves the data unchanged.

## How to build and run

1. Install Qt (Qt 6 with the MinGW kit is fine) and Qt Creator.
2. Open `HospitalManagementSystem.pro` in Qt Creator.
3. Pick a kit, then press **Run**.

On the first run the program creates `patients.txt`, `doctors.txt` and
`appointments.txt` with sample records, next to the program file (the
build folder). The status bar at the bottom shows the exact folder.
Delete the three files to start again with the sample data.

## Project structure

| File | What it holds |
|---|---|
| `data.h` | The shared `Patient`, `Doctor` and `Appointment` structs and the array sizes |
| `database.h/.cpp` | The record arrays and counters, loading and saving the `.txt` files, `find...Index()` lookups, and text/number/date checks |
| `doctors.h/.cpp` | Doctor logic: `addDoctor()`, `updateDoctor()`, `deleteDoctor()`, `searchDoctors()` |
| `appointments.h/.cpp` | Appointment logic: `bookAppointment()`, `rescheduleAppointment()`, `cancelAppointment()`, `searchAppointments()`, the double-booking check |
| `doctortab.h/.cpp` | The Doctors screen |
| `appointmenttab.h/.cpp` | The Appointments screen |
| `patientform.h/.cpp/.ui` | The Patients screen |
| `uihelpers.h` | Small helpers shared by the screens (buttons, cards, labels, reading an ID box, table setup) |
| `style/app.qss` | The whole look of the app: colours, fonts, buttons, inputs, tables, tabs, dialogs |
| `resources.qrc` | Compiles `style/app.qss` and its icon into the program, so the look loads from any folder |
| `mainwindow.h/.cpp/.ui` | The main window with the three tabs and the status bar |
| `main.cpp` | Loads all data, then opens the main window |
| `hospital0.cpp` | The original console version of the patient module (not part of the Qt build) |

The logic files (`database`, `doctors`, `appointments`) are plain C++ with
no Qt code: structs, arrays with counters, functions, strings, loops and
`fstream`. The `...tab` files only read the screen, call those functions
and show the result.

### Data file format

One record per line, fields separated by `|`, so names with spaces stay
in one field:

```
patients.txt      1|Ali Raza|34|Hypertension
doctors.txt       101|Dr. Sara Malik|Cardiology|0300-1234567
appointments.txt  1001|1|101|2026-12-14|10:00
```

Blank lines are ignored. Damaged lines (wrong number of fields, bad ID,
bad date...) are skipped, and a message box lists them when the program
starts.

## Styling

All styling lives in `style/app.qss`. Screens pick a look by setting a
property instead of writing their own styles, for example:

```cpp
button->setProperty("variant", "primary");   // or "secondary", "danger", "ghost"
label->setProperty("role", "cardTitle");      // see the list at the top of app.qss
```

`makeButton()`, `makeLabel()` and `makeCard()` in `uihelpers.h` do this
for you. Plain widgets with no property (like the ones in
`patientform.ui`) still get the base look automatically.

## Wiring up the Patients tab (for Jhanzeb)

Everything the patient screen needs already exists:

- `patients[]` and `patientCount` (in `database.h`) are already loaded from
  `patients.txt` when the program starts.
- Use `findPatientIndex(id)` from `database.h`. It replaces the one in
  `hospital0.cpp`.
- After every add, update or delete, call `savePatients()`.
- For the ID box, `readIdField(this, ui->idEdit, "Patient ID", id)` from
  `uihelpers.h` shows the right error message for empty, non-numeric, zero
  or negative IDs.
- `trim()`, `isBlank()`, `parseInteger()` and `hasSeparator()` in
  `database.h` help with the other checks (empty name, age 1 to 120, no `|`
  in text).
- Before deleting a patient, check whether they still have appointments
  (look for `appointments[i].patientId == id`), the same way
  `deleteDoctor()` does for doctors.
- The Appointments tab redraws itself every time it is opened, so new
  patient names show up there automatically.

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
| 8 | Appointments | Patient ID that does not exist |
| 9 | Appointments | Doctor ID that does not exist |
| 10 | Appointments | Same doctor, same date and time as another appointment |
| 11 | Appointments | Same patient booked twice at the same date and time |
| 12 | Appointments | Date in the past |
| 13 | Appointments | Appointment ID that already exists |
| 14 | Appointments | Reschedule or cancel an appointment ID that does not exist |
| 15 | Both | Search with an empty box, or a date not written as YYYY-MM-DD |
| 16 | Doctors | A name, specialization or phone containing the `\|` character |
| 17 | Startup | A damaged line typed into one of the `.txt` files |
| 18 | Both | A full list (100 doctors / 200 appointments) |

Persistence check: add a doctor and book an appointment, close the
program, open it again, and the records are still there.
