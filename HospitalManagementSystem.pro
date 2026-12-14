QT += widgets

CONFIG += c++17

SOURCES += \
    accounts.cpp \
    appointments.cpp \
    appointmenttab.cpp \
    database.cpp \
    doctors.cpp \
    doctorportal.cpp \
    doctortab.cpp \
    logindialog.cpp \
    main.cpp \
    mainwindow.cpp \
    patientform.cpp \
    patientportal.cpp \
    patients.cpp

HEADERS += \
    accounts.h \
    appointments.h \
    appointmenttab.h \
    data.h \
    database.h \
    doctors.h \
    doctorportal.h \
    doctortab.h \
    logindialog.h \
    mainwindow.h \
    patientform.h \
    patientportal.h \
    patients.h \
    uihelpers.h

# The stylesheet and its images are compiled into the program
RESOURCES += \
    resources.qrc

OTHER_FILES += \
    style/app.qss

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
