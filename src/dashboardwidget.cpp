#include "dashboardwidget.h"

#include "aiassistantwidget.h"
#include "alarmwidget.h"
#include "cameracapturedialog.h"
#include "databasemanager.h"
#include "devicecontrolwidget.h"
#include "facecomparisonservice.h"
#include "historywidget.h"
#include "scenewidget.h"
#include "settingswidget.h"
#include "tcpmanager.h"

#include <QApplication>
#include <QDebug>
#include <QFile>
#include <QMessageBox>
#include <QStringList>

namespace
{
QString zh(const char *text)
{
    return QString::fromUtf8(text);
}
}

DashboardWidget::DashboardWidget(QWidget *parent)
    : QWidget(parent),
      m_menuList(nullptr),
      m_contentStack(nullptr),
      m_homeOverviewWidget(nullptr),
      m_faceComparisonService(new FaceComparisonService(this))
{
    setupUi();

    connect(&TcpManager::instance(), &TcpManager::dataReceived, this, [this](const QString &data) {
        if (!data.startsWith("ENV_DATA:"))
        {
            return;
        }

        double temp = 0.0;
        double humid = 0.0;

        const QString content = data.mid(9);
        const QStringList parts = content.split(",");
        for (const QString &part : parts)
        {
            if (part.startsWith("TEMP="))
                temp = part.mid(5).toDouble();
            if (part.startsWith("HUMID="))
                humid = part.mid(6).toDouble();
        }

        HistoryWidget *hist = qobject_cast<HistoryWidget *>(m_contentStack->widget(3));
        if (hist)
        {
            hist->addDataPoint(temp, humid);
        }

        AlarmWidget *alarm = qobject_cast<AlarmWidget *>(m_contentStack->widget(5));
        if (alarm)
        {
            qDebug() << "AlarmWidget found, checking conditions:" << temp << humid;
            alarm->checkAlarmCondition(temp, humid);
        }
        else
        {
            qDebug() << "AlarmWidget not found!";
        }
    });
}

void DashboardWidget::setupUi()
{
    QHBoxLayout *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    setupSidebar();
    setupContentArea();

    mainLayout->addWidget(m_menuList, 1);
    mainLayout->addWidget(m_contentStack, 4);
}

void DashboardWidget::setupSidebar()
{
    m_menuList = new QListWidget(this);
    m_menuList->addItem(zh(u8"🏠 首页总览"));  // 0
    m_menuList->addItem(zh(u8"📱 设备控制"));  // 1
    m_menuList->addItem(zh(u8"🎬 场景模式"));  // 2
    m_menuList->addItem(zh(u8"📊 历史记录"));  // 3
    m_menuList->addItem(zh(u8"🤖 AI助手"));    // 4
    m_menuList->addItem(zh(u8"⚠️ 异常报警")); // 5
    m_menuList->addItem(zh(u8"⚙️ 系统设置")); // 6

    m_menuList->setObjectName("sidebar");
    m_menuList->setCurrentRow(0);
}

void DashboardWidget::setupContentArea()
{
    m_contentStack = new QStackedWidget(this);

    m_homeOverviewWidget = new HomeOverviewWidget(this);
    connect(m_homeOverviewWidget, &HomeOverviewWidget::navigateToModule, this, &DashboardWidget::onNavigateToModule);
    connect(m_homeOverviewWidget, &HomeOverviewWidget::resetFaceClicked, this, &DashboardWidget::onResetFaceClicked);
    connect(m_homeOverviewWidget, &HomeOverviewWidget::logoutRequested, this, &DashboardWidget::logoutRequested);
    m_contentStack->addWidget(m_homeOverviewWidget);

    m_contentStack->addWidget(new DeviceControlWidget(this));
    m_contentStack->addWidget(new SceneWidget(this));
    m_contentStack->addWidget(new HistoryWidget(this));
    m_contentStack->addWidget(new AIAssistantWidget(this));
    m_contentStack->addWidget(new AlarmWidget(this));
    m_contentStack->addWidget(new SettingsWidget(this));

    connect(m_menuList, &QListWidget::currentRowChanged, m_contentStack, &QStackedWidget::setCurrentIndex);
}

void DashboardWidget::onNavigateToModule(int index)
{
    if (index >= 0 && index < m_contentStack->count())
    {
        m_menuList->setCurrentRow(index);
        m_contentStack->setCurrentIndex(index);
    }
}

void DashboardWidget::onResetFaceClicked()
{
    DatabaseManager &db = DatabaseManager::instance();
    if (!db.openDatabase())
    {
        QMessageBox::warning(this, zh(u8"重置人脸失败"), zh(u8"数据库打开失败"));
        return;
    }

    const QString currentUser = db.currentUser().trimmed();
    if (currentUser.isEmpty())
    {
        QMessageBox::warning(this, zh(u8"重置人脸失败"), zh(u8"未检测到当前登录用户"));
        return;
    }

    if (!db.userExists(currentUser))
    {
        QMessageBox::warning(this, zh(u8"重置人脸失败"), zh(u8"当前用户不存在，请重新登录后再试"));
        return;
    }

    CameraCaptureDialog dialog(zh(u8"重置人脸采集"),
                               CameraCaptureDialog::Mode::AutoRegisterCapture,
                               nullptr,
                               this);
    if (dialog.exec() != QDialog::Accepted)
    {
        return;
    }

    const QString capturedImagePath = dialog.capturedImagePath();
    if (capturedImagePath.isEmpty())
    {
        QMessageBox::warning(this, zh(u8"重置人脸失败"), zh(u8"未获取到新的人脸图片"));
        return;
    }

    const auto cleanupCapturedFile = [capturedImagePath]() {
        if (!capturedImagePath.isEmpty() && QFile::exists(capturedImagePath))
        {
            QFile::remove(capturedImagePath);
        }
    };

    QApplication::setOverrideCursor(Qt::WaitCursor);
    const FaceComparisonService::FaceOperationResult cloudResult =
        m_faceComparisonService->upsertUserFace(currentUser, capturedImagePath);
    QApplication::restoreOverrideCursor();

    if (!cloudResult.success)
    {
        cleanupCapturedFile();
        QMessageBox::warning(this,
                             zh(u8"重置人脸失败"),
                             cloudResult.message.isEmpty() ? zh(u8"百度智能云人脸库更新失败，请稍后重试")
                                                           : cloudResult.message);
        return;
    }

    if (!db.updateUserFaceImage(currentUser, capturedImagePath))
    {
        cleanupCapturedFile();
        QMessageBox::warning(this,
                             zh(u8"重置人脸失败"),
                             zh(u8"百度智能云人脸库已更新，但本地人脸图片保存失败，请稍后重试"));
        return;
    }

    cleanupCapturedFile();
    QMessageBox::information(this, zh(u8"重置人脸成功"), zh(u8"当前账号的人脸信息已重新采集并完成替换"));
}
