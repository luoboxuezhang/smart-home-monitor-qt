QT       += core gui sql printsupport network multimedia multimediawidgets

greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

# QCustomPlot is large, this flag can help with "file too big" errors
QMAKE_CXXFLAGS += -Wa,-mbig-obj

INCLUDEPATH += \
    include \
    third_party/qcustomplot

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    src/aiassistant.cpp \
    src/aiassistantwidget.cpp \
    src/alarmwidget.cpp \
    src/cameracapturedialog.cpp \
    src/dashboardwidget.cpp \
    src/databasemanager.cpp \
    src/devicecontrolwidget.cpp \
    src/deviceeditdialog.cpp \
    src/facecomparisonservice.cpp \
    src/historywidget.cpp \
    src/home.cpp \
    src/homeoverviewwidget.cpp \
    src/loginwidget.cpp \
    src/main.cpp \
    src/sceneeditdialog.cpp \
    src/sceneexecutor.cpp \
    src/sceneitemwidget.cpp \
    src/scenewidget.cpp \
    src/settingswidget.cpp \
    src/tcpmanager.cpp \
    src/weathermanager.cpp \
    src/voicecontrol.cpp \
    third_party/qcustomplot/qcustomplot.cpp

HEADERS += \
    include/aiassistant.h \
    include/aiassistantwidget.h \
    include/alarmwidget.h \
    include/cameracapturedialog.h \
    include/dashboardwidget.h \
    include/databasemanager.h \
    include/devicecontrolwidget.h \
    include/deviceeditdialog.h \
    include/facecomparisonservice.h \
    include/historywidget.h \
    include/home.h \
    include/homeoverviewwidget.h \
    include/loginwidget.h \
    include/sceneeditdialog.h \
    include/sceneexecutor.h \
    include/sceneitemwidget.h \
    include/scenewidget.h \
    include/settingswidget.h \
    include/tcpmanager.h \
    include/weathermanager.h \
    include/voicecontrol.h \
    third_party/qcustomplot/qcustomplot.h

FORMS += \
    forms/home.ui

RESOURCES += \
    resources/resources.qrc

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target
