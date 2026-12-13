QT += widgets

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    appointments.cpp \
    appointmenttab.cpp \
    database.cpp \
    doctors.cpp \
    doctortab.cpp \
    main.cpp \
    mainwindow.cpp \
    patientform.cpp \
    patients.cpp

HEADERS += \
    appointments.h \
    appointmenttab.h \
    data.h \
    database.h \
    doctors.h \
    doctortab.h \
    mainwindow.h \
    patientform.h \
    patients.h \
    uihelpers.h

FORMS += \
    mainwindow.ui

# The stylesheet and its images are compiled into the program
RESOURCES += \
    resources.qrc

OTHER_FILES += \
    style/app.qss

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
