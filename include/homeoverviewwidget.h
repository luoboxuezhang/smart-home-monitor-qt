#ifndef HOMEOVERVIEWWIDGET_H
#define HOMEOVERVIEWWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QTimer>

class HomeOverviewWidget : public QWidget
{
    Q_OBJECT
public:
    explicit HomeOverviewWidget(QWidget *parent = nullptr);

signals:
    void navigateToModule(int index);
    void resetFaceClicked();
    void logoutRequested();

public slots:
    void updateUserInfo();

private slots:
    void updateDeviceStats();
    void onQuickActionClicked(int index);
    void onResetFaceClicked();
    void onLogoutClicked();

private:
    void setupUi();
    void createAssistantArea(QVBoxLayout *layout);
    void createStatCards(QVBoxLayout *layout);
    void createQuickActions(QGridLayout *layout);
    void createAlertsArea(QVBoxLayout *layout);

    QLabel *m_totalDevicesLabel;
    QLabel *m_onlineDevicesLabel;
    QLabel *m_offlineDevicesLabel;
    QLabel *m_alertsLabel;
    QLabel *m_welcomeLabel;
    QLabel *m_timeLabel;
    QLabel *m_userLabel;

    QTimer *m_updateTimer;
};

#endif // HOMEOVERVIEWWIDGET_H
