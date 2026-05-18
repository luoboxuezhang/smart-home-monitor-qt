#ifndef DEVICECONTROLWIDGET_H
#define DEVICECONTROLWIDGET_H

#include <QWidget>
#include <QListWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QPushButton>
#include <QLabel>
#include <QLineEdit>
#include <QSpinBox>
#include <QComboBox>
#include <QSlider>
#include <QGroupBox>
#include "databasemanager.h"

// Custom Widget for List Item
class DeviceItemWidget : public QWidget
{
    Q_OBJECT
public:
    explicit DeviceItemWidget(const QString &name, const QString &type, const QString &status, const QString &id, QWidget *parent = nullptr);
    void setStatus(const QString &status);
    void setAcSettings(int temperature, const QString &modeValue, const QString &fanValue);
    void setLightSettings(int brightness, const QString &colorValue);
    void setCurtainPosition(int position);
    QString getName() const { return m_name; }
    QString getType() const { return m_type; }
    QString getId() const { return m_id; } // Add ID for better identification

signals:
    void controlClicked(const QString &cmd);

private:
    QLabel *m_iconLabel = nullptr;
    QLabel *m_nameLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_controlBtn = nullptr;
    
    // AC Specific Controls
    QWidget *m_acControlWidget = nullptr;
    QSpinBox *m_tempSpinBox = nullptr;
    QComboBox *m_modeCombo = nullptr;
    QComboBox *m_fanCombo = nullptr;
    
    // Light Specific Controls
    QWidget *m_lightControlWidget = nullptr;
    QSpinBox *m_brightnessSpinBox = nullptr; // 0-100%
    QComboBox *m_colorTempCombo = nullptr;   // Warm, Neutral, Cold
    
    // Curtain Specific Controls
    QWidget *m_curtainControlWidget = nullptr;
    QSlider *m_curtainSlider = nullptr;
    QLabel *m_curtainValueLabel = nullptr;
    
    QString m_name; // Display Name (e.g. 客厅灯)
    QString m_id;   // Internal ID (e.g. light_living)
    QString m_type; // Type (e.g. LIGHT)

    void updateCurtainDisplay(int position);
};

class DeviceControlWidget : public QWidget
{
    Q_OBJECT
public:
    explicit DeviceControlWidget(QWidget *parent = nullptr);

public slots:
    void updateDeviceStatus(const QString &data); // Parse data from TcpManager
    void reloadDeviceStatesFromDatabase();

private slots:
    void onRefreshClicked();
    void onConnectClicked();
    void onDeviceControl(const QString &cmd);
    void onRoomSelected(const QString &room); // New slot for room filtering
    void onAddDeviceClicked();
    void onEditDeviceClicked();
    void onDeleteDeviceClicked();
    void onTestDeviceClicked();

private:
    void setupUi();
    void loadDevices(); 
    void filterDevices(const QString &room); // Helper to filter list
    void syncDeviceCache(const DatabaseManager::DeviceData &device);
    void applyDeviceDataToVisibleWidgets(const DatabaseManager::DeviceData &device);
    void applyRuntimeCommand(const QString &deviceId, const QString &targetState, const QString &targetValue = QString());

    QLineEdit *m_ipEdit;
    QLineEdit *m_portEdit;
    QListWidget *m_deviceList;
    QPushButton *m_connectBtn;
    
    // Store all devices data
    struct DeviceInfo {
        QString name;
        QString type;
        QString status;
        QString id;
        QString room; // New field for Room
    };
    QList<DeviceInfo> m_allDevices;
};

#endif // DEVICECONTROLWIDGET_H
