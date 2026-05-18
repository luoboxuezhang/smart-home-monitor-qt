#ifndef SETTINGSWIDGET_H
#define SETTINGSWIDGET_H

#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QPushButton>
#include <QWidget>

class SettingsWidget : public QWidget
{
    Q_OBJECT
public:
    explicit SettingsWidget(QWidget *parent = nullptr);

private slots:
    void onBackupClicked();
    void onRestoreClicked();
    void onSaveSettingsClicked();

private:
    void setupUi();
    void loadSettings();

    QCheckBox *m_alarmSoundCheck;
    QComboBox *m_refreshRateCombo;
    QPushButton *m_btnBackup;
    QPushButton *m_btnRestore;
    QPushButton *m_btnSave;
};

#endif // SETTINGSWIDGET_H
