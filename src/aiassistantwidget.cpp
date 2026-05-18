#include "aiassistantwidget.h"
#include "databasemanager.h"
#include "tcpmanager.h"
#include <QMessageBox>
#include <QFont>
#include <QDateTime>
#include <QGraphicsDropShadowEffect>
#include <QGridLayout>
#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QScrollArea>

AIAssistantWidget::AIAssistantWidget(QWidget *parent) : QWidget(parent), m_voiceControl(new VoiceControl(this)), m_commandTimer(new QTimer(this))
{
    setupUi();

    // Setup Command Timer
    m_commandTimer->setInterval(200); // 200ms delay between commands
    connect(m_commandTimer, &QTimer::timeout, this, &AIAssistantWidget::processNextCommand);

    connect(&WeatherManager::instance(), &WeatherManager::weatherReceived, this, &AIAssistantWidget::onWeatherReceived);
    connect(&WeatherManager::instance(), &WeatherManager::errorOccurred, this, &AIAssistantWidget::onWeatherErrorOccurred);

    connect(m_voiceControl, &VoiceControl::statusChanged, this, &AIAssistantWidget::onVoiceStatusChanged);
    connect(m_voiceControl, &VoiceControl::jsonResponseReceived, this, &AIAssistantWidget::onVoiceResponseReceived);
}

void AIAssistantWidget::setupUi()
{
    // 1. 设置主背景
    this->setObjectName("AIAssistantWidget");
    this->setStyleSheet("QWidget#AIAssistantWidget { background-color: #f4f6f9; }");

    QVBoxLayout *outerLayout = new QVBoxLayout(this);
    outerLayout->setContentsMargins(0, 0, 0, 0);

    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    // 设置透明背景，让主窗口背景色透过来
    scrollArea->setStyleSheet("QScrollArea { background: transparent; border: none; } QWidget#ScrollContent { background: transparent; }");

    QWidget *scrollContent = new QWidget(scrollArea);
    scrollContent->setObjectName("ScrollContent");

    QVBoxLayout *mainLayout = new QVBoxLayout(scrollContent);
    mainLayout->setContentsMargins(30, 30, 30, 30);
    mainLayout->setSpacing(20);

    scrollArea->setWidget(scrollContent);
    outerLayout->addWidget(scrollArea);

    // 2. 顶部搜索区域卡片
    QFrame *topCard = new QFrame(this);
    topCard->setObjectName("TopCard");
    topCard->setStyleSheet(
        "QFrame#TopCard {\n"
        "    background-color: #ffffff;\n"
        "    border-radius: 12px;\n"
        "}\n");
    QGraphicsDropShadowEffect *topShadow = new QGraphicsDropShadowEffect(topCard);
    topShadow->setBlurRadius(15);
    topShadow->setColor(QColor(0, 0, 0, 30));
    topShadow->setOffset(0, 3);
    topCard->setGraphicsEffect(topShadow);

    QHBoxLayout *topLayout = new QHBoxLayout(topCard);
    topLayout->setContentsMargins(20, 15, 20, 15);
    topLayout->setSpacing(15);

    QLabel *iconLabel = new QLabel("🌤️", topCard);
    QFont iconFont = iconLabel->font();
    iconFont.setPointSize(24);
    iconLabel->setFont(iconFont);

    QLabel *titleLabel = new QLabel("天气查询", topCard);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(16);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);
    titleLabel->setStyleSheet("color: #2c3e50;");

    m_locationEdit = new QLineEdit(topCard);
    m_locationEdit->setPlaceholderText("请输入城市名称 (如: 长春)");
    m_locationEdit->setText("长春");
    m_locationEdit->setStyleSheet(
        "QLineEdit {\n"
        "    border: 1px solid #dfe6e9;\n"
        "    border-radius: 6px;\n"
        "    padding: 8px 12px;\n"
        "    font-size: 14px;\n"
        "    background-color: #fdfdfd;\n"
        "}\n"
        "QLineEdit:focus {\n"
        "    border: 1px solid #3498db;\n"
        "}\n");
    m_locationEdit->setFixedWidth(200);

    m_weatherBtn = new QPushButton("查询天气", topCard);
    m_weatherBtn->setCursor(Qt::PointingHandCursor);
    m_weatherBtn->setStyleSheet(
        "QPushButton {\n"
        "    background-color: #4CAF50;\n" // 绿色主题
        "    color: white;\n"
        "    border: none;\n"
        "    border-radius: 6px;\n"
        "    padding: 8px 20px;\n"
        "    font-size: 14px;\n"
        "    font-weight: bold;\n"
        "}\n"
        "QPushButton:hover {\n"
        "    background-color: #45a049;\n"
        "}\n"
        "QPushButton:pressed {\n"
        "    background-color: #3d8b40;\n"
        "}\n"
        "QPushButton:disabled {\n"
        "    background-color: #bdc3c7;\n"
        "}\n");

    topLayout->addWidget(iconLabel);
    topLayout->addWidget(titleLabel);
    topLayout->addStretch();
    topLayout->addWidget(new QLabel("城市:", topCard));
    topLayout->addWidget(m_locationEdit);
    topLayout->addWidget(m_weatherBtn);

    mainLayout->addWidget(topCard);

    // 3. 结果显示区域卡片
    QFrame *resultCard = new QFrame(this);
    resultCard->setObjectName("ResultCard");
    resultCard->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    resultCard->setStyleSheet(
        "QFrame#ResultCard {\n"
        "    background-color: #ffffff;\n"
        "    border-radius: 12px;\n"
        "    border: 1px solid #e0e0e0;\n" // 加个边框
        "}\n");

    QVBoxLayout *resultLayout = new QVBoxLayout(resultCard);
    resultLayout->setContentsMargins(30, 30, 30, 30);
    resultLayout->setSpacing(25);

    // 3.1 天气概览 (图标 + 温度 + 状态)
    QHBoxLayout *overviewLayout = new QHBoxLayout();

    // 左侧：主要天气信息
    QVBoxLayout *weatherInfoLayout = new QVBoxLayout();

    // 天气状况 (大字)
    m_weatherConditionLabel = new QLabel("天气状况: ", resultCard);
    QFont condFont = m_weatherConditionLabel->font();
    condFont.setPointSize(18);
    m_weatherConditionLabel->setFont(condFont);
    m_weatherConditionLabel->setStyleSheet("color: #34495e;");

    // 温度 (特大字)
    m_weatherTemperatureLabel = new QLabel("温度：", resultCard); // 示例
    QFont tempFont = m_weatherTemperatureLabel->font();
    tempFont.setPointSize(36);
    tempFont.setBold(true);
    m_weatherTemperatureLabel->setFont(tempFont);
    m_weatherTemperatureLabel->setStyleSheet("color: #2c3e50;");

    weatherInfoLayout->addWidget(m_weatherConditionLabel);
    weatherInfoLayout->addWidget(m_weatherTemperatureLabel);

    // 右侧：详细指标 (湿度、风力)
    QFrame *detailFrame = new QFrame(resultCard);
    detailFrame->setStyleSheet("background-color: transparent; border-radius: 8px; padding: 10px;");
    QVBoxLayout *detailLayout = new QVBoxLayout(detailFrame);

    m_weatherHumidityLabel = new QLabel("湿度: ", detailFrame);
    m_weatherWindLabel = new QLabel("风力: ", detailFrame);

    QFont detailFont = m_weatherHumidityLabel->font();
    detailFont.setPointSize(14);
    m_weatherHumidityLabel->setFont(detailFont);
    m_weatherWindLabel->setFont(detailFont);
    m_weatherHumidityLabel->setStyleSheet("color: #555;");
    m_weatherWindLabel->setStyleSheet("color: #555;");

    detailLayout->addWidget(m_weatherHumidityLabel);
    detailLayout->addWidget(m_weatherWindLabel);

    overviewLayout->addLayout(weatherInfoLayout);
    overviewLayout->addStretch();
    overviewLayout->addWidget(detailFrame);

    resultLayout->addLayout(overviewLayout);

    // 分割线
    QFrame *line = new QFrame(resultCard);
    line->setFrameShape(QFrame::HLine);
    line->setFrameShadow(QFrame::Sunken);
    line->setStyleSheet("background-color: #e0e0e0; max-height: 1px;");
    resultLayout->addWidget(line);

    // 3.2 AI 建议区域
    QLabel *aiTitle = new QLabel("✨ AI 智能建议", resultCard);
    QFont aiTitleFont = aiTitle->font();
    aiTitleFont.setPointSize(15);
    aiTitleFont.setBold(true);
    aiTitle->setFont(aiTitleFont);
    aiTitle->setStyleSheet("color: #4CAF50; margin-bottom: 10px;");
    resultLayout->addWidget(aiTitle);

    auto createSuggestionBox = [=](QString title, QLabel *&labelObj) -> QWidget *
    {
        QFrame *box = new QFrame(resultCard);
        box->setStyleSheet("background-color: #f9f9f9; border-radius: 8px;");
        QVBoxLayout *boxLayout = new QVBoxLayout(box);
        boxLayout->setContentsMargins(15, 15, 15, 15);

        QLabel *titleLbl = new QLabel(title, box);
        titleLbl->setStyleSheet("color: #27ae60; font-weight: bold; font-size: 14px; margin-bottom: 5px;");

        labelObj = new QLabel("建议内容...", box);
        labelObj->setWordWrap(true);
        labelObj->setStyleSheet("color: #555; font-size: 13px; line-height: 1.5;");

        boxLayout->addWidget(titleLbl);
        boxLayout->addWidget(labelObj);
        return box;
    };

    m_weatherClothingLabel = nullptr;
    m_weatherHomeSettingsLabel = nullptr;
    m_weatherAdviceLabel = nullptr;

    resultLayout->addWidget(createSuggestionBox("👕 穿衣建议:", m_weatherClothingLabel));
    resultLayout->addWidget(createSuggestionBox("🏠 家居设置:", m_weatherHomeSettingsLabel));
    resultLayout->addWidget(createSuggestionBox("💡 综合建议:", m_weatherAdviceLabel));

    resultLayout->addStretch(); // 底部弹簧

    // 4. 语音控制区域
    QFrame *voiceCard = new QFrame(this);
    voiceCard->setObjectName("VoiceCard");
    voiceCard->setStyleSheet(
        "QFrame#VoiceCard {\n"
        "    background-color: #ffffff;\n"
        "    border-radius: 12px;\n"
        "    border: 1px solid #e0e0e0;\n"
        "}\n");

    QHBoxLayout *voiceLayout = new QHBoxLayout(voiceCard);
    voiceLayout->setContentsMargins(20, 15, 20, 15);

    QLabel *voiceIcon = new QLabel("🎙️", voiceCard);
    QFont vIconFont = voiceIcon->font();
    vIconFont.setPointSize(24);
    voiceIcon->setFont(vIconFont);

    QLabel *voiceTitle = new QLabel("语音控制", voiceCard);
    QFont vTitleFont = voiceTitle->font();
    vTitleFont.setPointSize(16);
    vTitleFont.setBold(true);
    voiceTitle->setFont(vTitleFont);

    m_voiceStatusLabel = new QLabel("点击按钮开始录音", voiceCard);
    m_voiceStatusLabel->setStyleSheet("color: #7f8c8d; font-size: 14px;");

    m_voiceBtn = new QPushButton("开始录音", voiceCard);
    m_voiceBtn->setCursor(Qt::PointingHandCursor);
    m_voiceBtn->setStyleSheet(
        "QPushButton {\n"
        "    background-color: #3498db;\n"
        "    color: white;\n"
        "    border: none;\n"
        "    border-radius: 6px;\n"
        "    padding: 8px 20px;\n"
        "    font-size: 14px;\n"
        "    font-weight: bold;\n"
        "}\n"
        "QPushButton:hover {\n"
        "    background-color: #2980b9;\n"
        "}\n");
    connect(m_voiceBtn, &QPushButton::clicked, this, &AIAssistantWidget::onVoiceBtnClicked);

    voiceLayout->addWidget(voiceIcon);
    voiceLayout->addWidget(voiceTitle);
    voiceLayout->addWidget(m_voiceStatusLabel);
    voiceLayout->addStretch();
    voiceLayout->addWidget(m_voiceBtn);

    mainLayout->addWidget(voiceCard);

    mainLayout->addWidget(resultCard);

    // 连接按钮点击事件
    connect(m_weatherBtn, &QPushButton::clicked, this, &AIAssistantWidget::onQueryWeather);
}

void AIAssistantWidget::onQueryWeather()
{
    QString city = m_locationEdit->text().trimmed();
    if (city.isEmpty())
    {
        QMessageBox::warning(this, "警告", "请输入城市名称");
        return;
    }

    m_weatherBtn->setEnabled(false);
    m_weatherBtn->setText("查询中...");

    WeatherManager::instance().queryWeather(city);
}

void AIAssistantWidget::onWeatherReceived(const WeatherManager::WeatherData &weather)
{
    // 更新 UI 内容
    m_weatherConditionLabel->setText("天气状况: " + weather.condition);
    m_weatherTemperatureLabel->setText("温度: " + weather.temperature);

    m_weatherHumidityLabel->setText("湿度: " + weather.humidity);
    m_weatherWindLabel->setText("风力: " + weather.wind);

    m_weatherClothingLabel->setText(weather.clothing);
    m_weatherHomeSettingsLabel->setText(weather.homeSettings);
    m_weatherAdviceLabel->setText(weather.advice);

    m_weatherBtn->setEnabled(true);
    m_weatherBtn->setText("查询天气");

    // 记录日志
    DatabaseManager::LogData log;
    log.timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    log.user = DatabaseManager::instance().currentUser();
    if (log.user.isEmpty())
        log.user = "用户";
    log.deviceName = "AI助手";
    log.action = "天气查询: " + m_locationEdit->text();
    log.result = "成功";
    DatabaseManager::instance().addLog(log);
}

void AIAssistantWidget::onWeatherErrorOccurred(const QString &message)
{
    QMessageBox::critical(this, "错误", message);
    m_weatherBtn->setEnabled(true);
    m_weatherBtn->setText("查询天气");

    DatabaseManager::LogData log;
    log.timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    log.user = DatabaseManager::instance().currentUser();
    if (log.user.isEmpty())
        log.user = "用户";
    log.deviceName = "AI助手";
    log.action = "天气查询: " + m_locationEdit->text();
    log.result = "失败: " + message;
    DatabaseManager::instance().addLog(log);
}

void AIAssistantWidget::onVoiceBtnClicked()
{
    if (m_voiceControl->isRecording())
    {
        m_voiceControl->stopRecording();
        m_voiceBtn->setText("开始录音");
        m_voiceBtn->setStyleSheet(
            "QPushButton {\n"
            "    background-color: #3498db;\n"
            "    color: white;\n"
            "    border: none;\n"
            "    border-radius: 6px;\n"
            "    padding: 8px 20px;\n"
            "    font-size: 14px;\n"
            "    font-weight: bold;\n"
            "}\n"
            "QPushButton:hover {\n"
            "    background-color: #2980b9;\n"
            "}\n");
    }
    else
    {
        m_voiceControl->startRecording();
        m_voiceBtn->setText("停止录音");
        m_voiceBtn->setStyleSheet(
            "QPushButton {\n"
            "    background-color: #e74c3c;\n" // Red for stop
            "    color: white;\n"
            "    border: none;\n"
            "    border-radius: 6px;\n"
            "    padding: 8px 20px;\n"
            "    font-size: 14px;\n"
            "    font-weight: bold;\n"
            "}\n"
            "QPushButton:hover {\n"
            "    background-color: #c0392b;\n"
            "}\n");
    }
}

void AIAssistantWidget::onVoiceStatusChanged(const QString &message)
{
    m_voiceStatusLabel->setText(message);
}

void AIAssistantWidget::onVoiceResponseReceived(const QString &json)
{
    qDebug() << "Voice Control JSON Received:" << json;

    // Parse JSON
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(json.toUtf8(), &error);

    if (error.error != QJsonParseError::NoError)
    {
        m_voiceStatusLabel->setText("解析失败: " + error.errorString());
        return;
    }

    QJsonObject root = doc.object();

    // 支持 control_command 嵌套的情况，也支持直接是数组的情况
    QList<QJsonObject> commands;

    if (root.contains("control_command"))
    {
        QJsonValue cmdVal = root.value("control_command");

        // 情况1: control_command 是个对象，里面还有一个 control_command 数组 (如您提供的例子)
        if (cmdVal.isObject())
        {
            QJsonObject nestedObj = cmdVal.toObject();
            if (nestedObj.contains("control_command") && nestedObj.value("control_command").isArray())
            {
                QJsonArray arr = nestedObj.value("control_command").toArray();
                for (const auto &val : arr)
                {
                    if (val.isObject())
                        commands.append(val.toObject());
                }
            }
            else
            {
                // 情况2: control_command 本身就是个单个指令对象
                commands.append(nestedObj);
            }
        }
        // 情况3: control_command 直接就是数组
        else if (cmdVal.isArray())
        {
            QJsonArray arr = cmdVal.toArray();
            for (const auto &val : arr)
            {
                if (val.isObject())
                    commands.append(val.toObject());
            }
        }
    }
    else
    {
        m_voiceStatusLabel->setText("识别成功，但未包含控制指令");
        return;
    }

    if (commands.isEmpty())
    {
        m_voiceStatusLabel->setText("未识别到有效指令");
        return;
    }

    // Clear previous pending commands
    m_pendingCommands.clear();
    m_commandTimer->stop();

    int validCmdCount = 0;
    QStringList statusMsgs;

    for (const QJsonObject &cmdObj : commands)
    {
        QString room = cmdObj.value("room").toString().toLower();
        QString device = cmdObj.value("device").toString().toLower();
        QString action = cmdObj.value("action").toString().toLower();
        QJsonObject params = cmdObj.value("parameters").toObject();
        double confidence = cmdObj.value("confidence").toDouble();

        if (confidence < 0.6)
        {
            statusMsgs.append(QString("置信度过低(%.2f), 忽略").arg(confidence));
            continue;
        }

        // Map Room
        QString roomId;
        if (room == "living_room" || room == "living")
            roomId = "living";
        else if (room == "bedroom")
            roomId = "bedroom";
        else if (room == "kitchen")
            roomId = "kitchen";
        else if (room == "restroom")
            roomId = "restroom";
        else if (room == "dining_room" || room == "dining")
            roomId = "dining";
        else if (room == "all")
            roomId = "all"; // Handle all later if needed
        else
            roomId = "living"; // Default

        // Map Device Type
        QString devType;
        if (device == "lamp")
            devType = "light";
        else if (device == "air_conditioner")
            devType = "ac";
        else if (device == "curtain")
            devType = "curtain";
        else if (device == "fan")
            devType = "fan";
        else
            devType = device; // Fallback

        QString deviceId = QString("%1_%2").arg(devType).arg(roomId).toUpper();

        // Generate TCP Command(s) and add to queue
        if (devType == "light")
        {
            if (action == "turn_on")
            {
                m_pendingCommands.append(deviceId + "_ON");
                if (params.contains("brightness"))
                {
                    m_pendingCommands.append(QString("%1_BRI_%2").arg(deviceId).arg(params.value("brightness").toInt()));
                }
                if (params.contains("color"))
                {
                    m_pendingCommands.append(QString("%1_COLOR_%2").arg(deviceId).arg(params.value("color").toString()));
                }
            }
            else if (action == "turn_off")
                m_pendingCommands.append(deviceId + "_OFF");
            else if (action == "set_brightness")
            {
                m_pendingCommands.append(QString("%1_BRI_%2").arg(deviceId).arg(params.value("brightness").toInt()));
            }
            else if (action == "set_color")
            {
                m_pendingCommands.append(QString("%1_COLOR_%2").arg(deviceId).arg(params.value("color").toString()));
            }
        }
        else if (devType == "ac")
        {
            if (action == "turn_on")
            {
                m_pendingCommands.append(deviceId + "_ON");
                if (params.contains("temperature"))
                {
                    m_pendingCommands.append(QString("%1_TEMP_%2").arg(deviceId).arg(params.value("temperature").toInt()));
                }
                if (params.contains("mode"))
                {
                    m_pendingCommands.append(QString("%1_MODE_%2").arg(deviceId).arg(params.value("mode").toString()));
                }
                if (params.contains("fan_speed"))
                {
                    m_pendingCommands.append(QString("%1_FAN_%2").arg(deviceId).arg(params.value("fan_speed").toString()));
                }
            }
            else if (action == "turn_off")
                m_pendingCommands.append(deviceId + "_OFF");
            else
            {
                // 对于设置类指令(set_temperature/set_mode等)，也要检查是否携带了其他参数
                // 因为用户可能说 "把温度调到28度，制暖模式"，此时action可能是set_temperature，但也包含了mode参数

                // 1. 处理温度
                if (params.contains("temperature"))
                {
                    m_pendingCommands.append(QString("%1_TEMP_%2").arg(deviceId).arg(params.value("temperature").toInt()));
                }
                // 2. 处理模式
                if (params.contains("mode"))
                {
                    m_pendingCommands.append(QString("%1_MODE_%2").arg(deviceId).arg(params.value("mode").toString()));
                }
                // 3. 处理风速
                if (params.contains("fan_speed"))
                {
                    m_pendingCommands.append(QString("%1_FAN_%2").arg(deviceId).arg(params.value("fan_speed").toString()));
                }
            }
        }
        else if (devType == "curtain")
        {
            // 窗帘控制逻辑 (根据用户最新反馈):
            // open -> 打开窗帘 -> 闭合度 100
            // close -> 关闭窗帘 -> 闭合度 0

            if (action == "open")
            {
                if (params.contains("position"))
                {
                    m_pendingCommands.append(QString("%1_%2").arg(deviceId).arg(params.value("position").toInt()));
                }
                else
                {
                    m_pendingCommands.append(deviceId + "_100");
                }
            }
            else if (action == "close")
            {
                if (params.contains("position"))
                {
                    m_pendingCommands.append(QString("%1_%2").arg(deviceId).arg(params.value("position").toInt()));
                }
                else
                {
                    m_pendingCommands.append(deviceId + "_0");
                }
            }
            else if (action == "set_position")
            {
                m_pendingCommands.append(QString("%1_%2").arg(deviceId).arg(params.value("position").toInt()));
            }
        }
        else if (devType == "fan")
        {
            if (action == "turn_on")
                m_pendingCommands.append(deviceId + "_ON");
            else if (action == "turn_off")
                m_pendingCommands.append(deviceId + "_OFF");
        }

        validCmdCount++;
    }

    if (!m_pendingCommands.isEmpty())
    {
        if (TcpManager::instance().isConnected())
        {
            m_voiceStatusLabel->setText(QString("正在执行 %1 条指令...").arg(m_pendingCommands.size()));
            m_commandTimer->start();
            processNextCommand(); // Execute first immediately
        }
        else
        {
            m_voiceStatusLabel->setText("设备未连接，无法执行");
            m_pendingCommands.clear();
        }
    }
    else if (!statusMsgs.isEmpty())
    {
        m_voiceStatusLabel->setText(statusMsgs.join("; "));
    }
    else
    {
        m_voiceStatusLabel->setText("无有效指令执行");
    }
}

void AIAssistantWidget::processNextCommand()
{
    if (m_pendingCommands.isEmpty())
    {
        m_commandTimer->stop();
        m_voiceStatusLabel->setText("指令执行完毕");
        return;
    }

    QString cmd = m_pendingCommands.takeFirst();
    if (TcpManager::instance().isConnected())
    {
        TcpManager::instance().sendCommand(cmd);
        qDebug() << "Voice Command Executed:" << cmd;
    }
}
