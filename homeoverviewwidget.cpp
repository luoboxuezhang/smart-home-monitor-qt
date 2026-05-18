#include "homeoverviewwidget.h"
#include "databasemanager.h"
#include <QDateTime>
#include <QFont>
#include <QStyle>

HomeOverviewWidget::HomeOverviewWidget(QWidget *parent) : QWidget(parent)
{
    setupUi();

    m_updateTimer = new QTimer(this);
    connect(m_updateTimer, &QTimer::timeout, this, &HomeOverviewWidget::updateDeviceStats);
    m_updateTimer->start(5000);

    updateDeviceStats();
}

void HomeOverviewWidget::setupUi()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(20);

    QHBoxLayout *headerLayout = new QHBoxLayout();
    
    m_welcomeLabel = new QLabel("👋 欢迎回家！", this);
    m_welcomeLabel->setObjectName("welcomeLabel");
    QFont welcomeFont = m_welcomeLabel->font();
    welcomeFont.setPointSize(24);
    welcomeFont.setBold(true);
    m_welcomeLabel->setFont(welcomeFont);

    m_timeLabel = new QLabel(QDateTime::currentDateTime().toString("yyyy年MM月dd日 hh:mm:ss"), this);
    m_timeLabel->setObjectName("timeLabel");
    QFont timeFont = m_timeLabel->font();
    timeFont.setPointSize(14);
    m_timeLabel->setFont(timeFont);

    headerLayout->addWidget(m_welcomeLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(m_timeLabel);

    QHBoxLayout *contentLayout = new QHBoxLayout();
    contentLayout->setSpacing(20);

    QVBoxLayout *leftLayout = new QVBoxLayout();
    leftLayout->setSpacing(15);
    createAssistantArea(leftLayout);
    createStatCards(leftLayout);

    QVBoxLayout *rightLayout = new QVBoxLayout();
    rightLayout->setSpacing(15);
    createAlertsArea(rightLayout);

    QGridLayout *quickActionsLayout = new QGridLayout();
    quickActionsLayout->setSpacing(15);
    createQuickActions(quickActionsLayout);

    contentLayout->addLayout(leftLayout, 1);
    contentLayout->addLayout(rightLayout, 1);

    mainLayout->addLayout(headerLayout);
    mainLayout->addLayout(contentLayout);
    mainLayout->addLayout(quickActionsLayout);
    mainLayout->addStretch();
}

void HomeOverviewWidget::createStatCards(QVBoxLayout *layout)
{
    QLabel *sectionTitle = new QLabel("📊 设备状态概览", this);
    sectionTitle->setObjectName("sectionTitle");
    QFont titleFont = sectionTitle->font();
    titleFont.setPointSize(16);
    titleFont.setBold(true);
    sectionTitle->setFont(titleFont);
    layout->addWidget(sectionTitle);

    QGridLayout *gridLayout = new QGridLayout();
    gridLayout->setSpacing(15);

    QWidget *totalCard = new QWidget(this);
    totalCard->setObjectName("statCard");
    totalCard->setStyleSheet("QWidget#statCard { background-color: #f0f4ff; border-radius: 12px; padding: 15px; }");
    QVBoxLayout *totalLayout = new QVBoxLayout(totalCard);
    QLabel *totalIcon = new QLabel("🏠", this);
    totalIcon->setFont(QFont("Arial", 28));
    m_totalDevicesLabel = new QLabel("0", this);
    m_totalDevicesLabel->setFont(QFont("Arial", 32, QFont::Bold));
    m_totalDevicesLabel->setStyleSheet("color: #3b82f6;");
    QLabel *totalText = new QLabel("设备总数", this);
    totalText->setStyleSheet("color: #64748b; font-size: 14px;");
    totalLayout->addWidget(totalIcon);
    totalLayout->addWidget(m_totalDevicesLabel);
    totalLayout->addWidget(totalText);
    totalLayout->setAlignment(Qt::AlignCenter);

    QWidget *onlineCard = new QWidget(this);
    onlineCard->setObjectName("statCard");
    onlineCard->setStyleSheet("QWidget#statCard { background-color: #f0fdf4; border-radius: 12px; padding: 15px; }");
    QVBoxLayout *onlineLayout = new QVBoxLayout(onlineCard);
    QLabel *onlineIcon = new QLabel("🟢", this);
    onlineIcon->setFont(QFont("Arial", 28));
    m_onlineDevicesLabel = new QLabel("0", this);
    m_onlineDevicesLabel->setFont(QFont("Arial", 32, QFont::Bold));
    m_onlineDevicesLabel->setStyleSheet("color: #22c55e;");
    QLabel *onlineText = new QLabel("在线设备", this);
    onlineText->setStyleSheet("color: #64748b; font-size: 14px;");
    onlineLayout->addWidget(onlineIcon);
    onlineLayout->addWidget(m_onlineDevicesLabel);
    onlineLayout->addWidget(onlineText);
    onlineLayout->setAlignment(Qt::AlignCenter);

    QWidget *offlineCard = new QWidget(this);
    offlineCard->setObjectName("statCard");
    offlineCard->setStyleSheet("QWidget#statCard { background-color: #fef2f2; border-radius: 12px; padding: 15px; }");
    QVBoxLayout *offlineLayout = new QVBoxLayout(offlineCard);
    QLabel *offlineIcon = new QLabel("🔴", this);
    offlineIcon->setFont(QFont("Arial", 28));
    m_offlineDevicesLabel = new QLabel("0", this);
    m_offlineDevicesLabel->setFont(QFont("Arial", 32, QFont::Bold));
    m_offlineDevicesLabel->setStyleSheet("color: #ef4444;");
    QLabel *offlineText = new QLabel("离线设备", this);
    offlineText->setStyleSheet("color: #64748b; font-size: 14px;");
    offlineLayout->addWidget(offlineIcon);
    offlineLayout->addWidget(m_offlineDevicesLabel);
    offlineLayout->addWidget(offlineText);
    offlineLayout->setAlignment(Qt::AlignCenter);

    gridLayout->addWidget(totalCard, 0, 0);
    gridLayout->addWidget(onlineCard, 0, 1);
    gridLayout->addWidget(offlineCard, 1, 0);

    layout->addLayout(gridLayout);
}

void HomeOverviewWidget::createAssistantArea(QVBoxLayout *layout)
{
    QLabel *sectionTitle = new QLabel("🤖 我是您的智能家居助手", this);
    sectionTitle->setObjectName("sectionTitle");
    QFont titleFont = sectionTitle->font();
    titleFont.setPointSize(16);
    titleFont.setBold(true);
    sectionTitle->setFont(titleFont);
    layout->addWidget(sectionTitle);
    
    m_userLabel = new QLabel("当前用户：未登录用户", this);
    QFont userFont = m_userLabel->font();
    userFont.setPointSize(14);
    userFont.setBold(true);
    m_userLabel->setFont(userFont);
    m_userLabel->setStyleSheet("color: #333; margin-top: 10px;");
    layout->addWidget(m_userLabel);
    
    // 更新用户信息
    updateUserInfo();
    
    layout->addStretch(1);
}

void HomeOverviewWidget::createQuickActions(QGridLayout *layout)
{
    QLabel *sectionTitle = new QLabel("⚡ 快捷功能", this);
    sectionTitle->setObjectName("sectionTitle");
    QFont titleFont = sectionTitle->font();
    titleFont.setPointSize(16);
    titleFont.setBold(true);
    sectionTitle->setFont(titleFont);
    layout->addWidget(sectionTitle, 0, 0, 1, 4);

    struct QuickAction {
        QString icon;
        QString text;
        int index;
        QString color;
    };

    QList<QuickAction> actions = {
        {"📱", "设备控制", 1, "#3b82f6"},
        {"🎬", "场景模式", 2, "#8b5cf6"},
        {"📊", "历史记录", 3, "#14b8a6"},
        {"🤖", "AI助手", 4, "#f59e0b"},
        {"⚠️", "异常报警", 5, "#ef4444"},
        {"⚙️", "系统设置", 6, "#64748b"},
        {"👤", "重置人脸", 7, "#ec4899"},
        {"🚪", "退出登录", 8, "#ef4444"}
    };

    for (int i = 0; i < actions.size(); ++i) {
        QPushButton *btn = new QPushButton(actions[i].icon + "\n" + actions[i].text, this);
        btn->setObjectName("quickActionBtn");
        btn->setFixedSize(140, 100);
        btn->setStyleSheet(QString(
            "QPushButton#quickActionBtn { "
            "background-color: white; "
            "border: 2px solid %1; "
            "border-radius: 12px; "
            "padding: 10px; "
            "font-size: 14px; "
            "color: %1; "
            "} "
            "QPushButton#quickActionBtn:hover { "
            "background-color: %1; "
            "color: white; "
            "}").arg(actions[i].color));
        
        if (actions[i].index == 7) {
            connect(btn, &QPushButton::clicked, [this]() {
                onResetFaceClicked();
            });
        } else if (actions[i].index == 8) {
            connect(btn, &QPushButton::clicked, [this]() {
                onLogoutClicked();
            });
        } else {
            connect(btn, &QPushButton::clicked, [this, index = actions[i].index]() {
                onQuickActionClicked(index);
            });
        }

        layout->addWidget(btn, 1 + (i / 4), i % 4);
    }
}

void HomeOverviewWidget::createAlertsArea(QVBoxLayout *layout)
{
    QLabel *sectionTitle = new QLabel("⚠️ 系统提醒", this);
    sectionTitle->setObjectName("sectionTitle");
    QFont titleFont = sectionTitle->font();
    titleFont.setPointSize(16);
    titleFont.setBold(true);
    sectionTitle->setFont(titleFont);
    
    QWidget *titleContainer = new QWidget(this);
    titleContainer->setObjectName("titleContainer");
    titleContainer->setStyleSheet("QWidget#titleContainer { min-height: 30px; }");
    QHBoxLayout *titleLayout = new QHBoxLayout(titleContainer);
    titleLayout->setContentsMargins(0, 0, 0, 0);
    titleLayout->addStretch();
    titleLayout->addWidget(sectionTitle);
    titleLayout->addStretch();
    
    layout->addWidget(titleContainer);

    QWidget *alertsWidget = new QWidget(this);
    alertsWidget->setObjectName("alertsWidget");
    alertsWidget->setStyleSheet("QWidget#alertsWidget { background-color: #fffbeb; border-radius: 12px; padding: 15px; }");
    QVBoxLayout *alertsLayout = new QVBoxLayout(alertsWidget);

    m_alertsLabel = new QLabel("✅ 系统运行正常\n所有设备状态良好", this);
    m_alertsLabel->setWordWrap(true);
    m_alertsLabel->setStyleSheet("color: #92400e; font-size: 14px; line-height: 1.6;");
    alertsLayout->addWidget(m_alertsLabel);

    layout->addWidget(alertsWidget);

    QWidget *tipsWidget = new QWidget(this);
    tipsWidget->setObjectName("tipsWidget");
    tipsWidget->setStyleSheet("QWidget#tipsWidget { background-color: #f0f9ff; border-radius: 12px; padding: 15px; }");
    QVBoxLayout *tipsLayout = new QVBoxLayout(tipsWidget);
    QLabel *tipsLabel = new QLabel("💡 小贴士：\n• 点击左侧菜单可切换功能\n• 使用快捷按钮快速访问常用功能\n• 定期检查设备状态确保正常运行", this);
    tipsLabel->setWordWrap(true);
    tipsLabel->setStyleSheet("color: #0c4a6e; font-size: 13px; line-height: 1.8;");
    tipsLayout->addWidget(tipsLabel);
    layout->addWidget(tipsWidget);
}

void HomeOverviewWidget::updateDeviceStats()
{
    m_timeLabel->setText(QDateTime::currentDateTime().toString("yyyy年MM月dd日 hh:mm:ss"));

    auto devices = DatabaseManager::instance().getAllDevices();
    int total = devices.size();
    int online = 0;
    int offline = 0;

    if (total == 0) {
        total = 8;
        online = 5;
        offline = 3;
    } else {
        for (const auto &dev : devices) {
            bool isOnline = false;
            if (dev.type == "CURTAIN") {
                isOnline = (dev.status != 0);
            } else {
                isOnline = (dev.status == 1);
            }
            if (isOnline) {
                online++;
            } else {
                offline++;
            }
        }
    }

    m_totalDevicesLabel->setText(QString::number(total));
    m_onlineDevicesLabel->setText(QString::number(online));
    m_offlineDevicesLabel->setText(QString::number(offline));

    auto alarms = DatabaseManager::instance().getAlarms(true);
    if (!alarms.isEmpty()) {
        QString alertText = QString("⚠️ 有 %1 条未读警报\n\n").arg(alarms.size());
        for (int i = 0; i < qMin(3, alarms.size()); ++i) {
            alertText += QString("[%1] %2\n").arg(alarms[i].timestamp, alarms[i].content);
        }
        m_alertsLabel->setText(alertText);
        m_alertsLabel->parentWidget()->setStyleSheet("QWidget { background-color: #fef2f2; border-radius: 12px; padding: 15px; }");
        m_alertsLabel->setStyleSheet("color: #991b1b; font-size: 14px; line-height: 1.6;");
    }
}

void HomeOverviewWidget::onQuickActionClicked(int index)
{
    emit navigateToModule(index);
}

void HomeOverviewWidget::onResetFaceClicked()
{
    emit resetFaceClicked();
}

void HomeOverviewWidget::updateUserInfo()
{
    QString currentUser = DatabaseManager::instance().currentUser();
    if (currentUser.isEmpty()) {
        currentUser = "未登录用户";
    }
    m_userLabel->setText("当前用户：" + currentUser);
}

void HomeOverviewWidget::onLogoutClicked()
{
    emit logoutRequested();
}
