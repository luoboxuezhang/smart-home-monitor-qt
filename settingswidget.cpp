#include "settingswidget.h"

#include "databasemanager.h"

#include <QFileDialog>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QSettings>
#include <QVBoxLayout>

namespace
{
QString zh(const char *text)
{
    return QString::fromUtf8(text);
}
}

SettingsWidget::SettingsWidget(QWidget *parent) : QWidget(parent)
{
    setupUi();
    loadSettings();
}

void SettingsWidget::setupUi()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(20);
    mainLayout->setContentsMargins(30, 30, 30, 30);

    QLabel *title = new QLabel(zh(u8"系统设置"), this);
    QFont titleFont = title->font();
    titleFont.setPointSize(16);
    titleFont.setBold(true);
    title->setFont(titleFont);
    title->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(title);

    QGroupBox *generalGroup = new QGroupBox(zh(u8"常规设置"), this);
    QVBoxLayout *generalLayout = new QVBoxLayout(generalGroup);

    // 页面主题/调色功能已停用，不再提供入口。

    QHBoxLayout *soundLayout = new QHBoxLayout();
    m_alarmSoundCheck = new QCheckBox(zh(u8"开启报警提示音"), this);
    soundLayout->addWidget(m_alarmSoundCheck);
    soundLayout->addStretch();
    generalLayout->addLayout(soundLayout);

    QHBoxLayout *rateLayout = new QHBoxLayout();
    rateLayout->addWidget(new QLabel(zh(u8"数据刷新频率:"), this));
    m_refreshRateCombo = new QComboBox(this);
    m_refreshRateCombo->addItems({
        zh(u8"1秒"),
        zh(u8"3秒"),
        zh(u8"5秒"),
        zh(u8"10秒")
    });
    rateLayout->addWidget(m_refreshRateCombo);
    rateLayout->addStretch();
    generalLayout->addLayout(rateLayout);

    m_btnSave = new QPushButton(zh(u8"保存设置"), this);
    m_btnSave->setFixedWidth(100);
    QHBoxLayout *saveLayout = new QHBoxLayout();
    saveLayout->addStretch();
    saveLayout->addWidget(m_btnSave);
    generalLayout->addLayout(saveLayout);

    mainLayout->addWidget(generalGroup);

    QGroupBox *dbGroup = new QGroupBox(zh(u8"数据管理"), this);
    QVBoxLayout *dbLayout = new QVBoxLayout(dbGroup);

    QHBoxLayout *backupLayout = new QHBoxLayout();
    m_btnBackup = new QPushButton(zh(u8"备份数据库"), this);
    m_btnRestore = new QPushButton(zh(u8"恢复数据库"), this);
    backupLayout->addWidget(m_btnBackup);
    backupLayout->addWidget(m_btnRestore);
    backupLayout->addStretch();

    QLabel *tipLabel = new QLabel(
        zh(u8"提示: 恢复数据库会覆盖当前所有数据，请谨慎操作。"),
        this);
    tipLabel->setStyleSheet(QStringLiteral("color: gray; font-size: 12px;"));

    dbLayout->addLayout(backupLayout);
    dbLayout->addWidget(tipLabel);

    mainLayout->addWidget(dbGroup);
    mainLayout->addStretch();

    connect(m_btnBackup, &QPushButton::clicked, this, &SettingsWidget::onBackupClicked);
    connect(m_btnRestore, &QPushButton::clicked, this, &SettingsWidget::onRestoreClicked);
    connect(m_btnSave, &QPushButton::clicked, this, &SettingsWidget::onSaveSettingsClicked);
}

void SettingsWidget::loadSettings()
{
    QSettings settings(QStringLiteral("MyCompany"), QStringLiteral("SmartHome"));

    const bool sound = settings.value(QStringLiteral("alarmSound"), true).toBool();
    m_alarmSoundCheck->setChecked(sound);

    const QString refreshRate = settings.value(QStringLiteral("refreshRate"), zh(u8"3秒")).toString();
    m_refreshRateCombo->setCurrentText(refreshRate);
}

void SettingsWidget::onSaveSettingsClicked()
{
    QSettings settings(QStringLiteral("MyCompany"), QStringLiteral("SmartHome"));
    settings.setValue(QStringLiteral("alarmSound"), m_alarmSoundCheck->isChecked());
    settings.setValue(QStringLiteral("refreshRate"), m_refreshRateCombo->currentText());

    QMessageBox::information(this, zh(u8"成功"), zh(u8"设置已保存"));
}

void SettingsWidget::onBackupClicked()
{
    const QString fileName = QFileDialog::getSaveFileName(
        this,
        zh(u8"备份数据库"),
        QStringLiteral("backup.db"),
        QStringLiteral("Database Files (*.db)"));
    if (fileName.isEmpty())
    {
        return;
    }

    if (DatabaseManager::instance().backupDatabase(fileName))
    {
        QMessageBox::information(this, zh(u8"成功"), zh(u8"数据库备份成功"));
    }
    else
    {
        QMessageBox::critical(this, zh(u8"失败"), zh(u8"数据库备份失败"));
    }
}

void SettingsWidget::onRestoreClicked()
{
    const QString fileName = QFileDialog::getOpenFileName(
        this,
        zh(u8"恢复数据库"),
        QString(),
        QStringLiteral("Database Files (*.db)"));
    if (fileName.isEmpty())
    {
        return;
    }

    const QString warningText =
        zh(u8"恢复操作将覆盖当前所有数据，且不可撤销。\n确定要继续吗？");
    if (QMessageBox::warning(this,
                             zh(u8"警告"),
                             warningText,
                             QMessageBox::Yes | QMessageBox::No) != QMessageBox::Yes)
    {
        return;
    }

    if (DatabaseManager::instance().restoreDatabase(fileName))
    {
        QMessageBox::information(this,
                                 zh(u8"成功"),
                                 zh(u8"数据库恢复成功，请重启应用以确保数据正常加载。"));
    }
    else
    {
        QMessageBox::critical(this, zh(u8"失败"), zh(u8"数据库恢复失败"));
    }
}
