#include "sceneeditdialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHash>
#include <QLabel>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QSignalBlocker>
#include <QSlider>
#include <QStyle>
#include <QTextEdit>
#include <QVBoxLayout>

namespace
{
QString normalizedPowerState(const QString &type, int status)
{
    if (type == "CURTAIN")
    {
        return QString::number(status);
    }
    return status == 1 ? "ON" : "OFF";
}

QString colorValueToLabel(const QString &value)
{
    if (value == "WARM")
        return "暖光";
    if (value == "COLD")
        return "冷白光";
    return "自然光";
}

QString colorLabelToValue(const QString &label)
{
    if (label == "暖光")
        return "WARM";
    if (label == "冷白光")
        return "COLD";
    return "NATURAL";
}

QString acModeValueToLabel(const QString &value)
{
    if (value == "HEAT")
        return "制热";
    if (value == "FAN")
        return "送风";
    if (value == "DRY")
        return "除湿";
    return "制冷";
}

QString acModeLabelToValue(const QString &label)
{
    if (label == "制热")
        return "HEAT";
    if (label == "送风")
        return "FAN";
    if (label == "除湿")
        return "DRY";
    return "COOL";
}

QString acFanValueToLabel(const QString &value)
{
    if (value == "LOW")
        return "低风";
    if (value == "MID")
        return "中风";
    if (value == "HIGH")
        return "高风";
    return "自动";
}

QString acFanLabelToValue(const QString &label)
{
    if (label == "低风")
        return "LOW";
    if (label == "中风")
        return "MID";
    if (label == "高风")
        return "HIGH";
    return "AUTO";
}
}

class SceneDeviceConfigWidget : public QWidget
{
public:
    explicit SceneDeviceConfigWidget(const DatabaseManager::DeviceData &device, QWidget *parent = nullptr)
        : QWidget(parent), m_device(device), m_powerState(normalizedPowerState(device.type, device.status))
    {
        QHBoxLayout *layout = new QHBoxLayout(this);
        layout->setContentsMargins(10, 10, 10, 10);
        layout->setSpacing(15);

        m_bindCheck = new QCheckBox(this);
        layout->addWidget(m_bindCheck, 0, Qt::AlignTop);

        m_iconLabel = new QLabel(this);
        m_iconLabel->setFixedSize(50, 50);
        m_iconLabel->setAlignment(Qt::AlignCenter);
        m_iconLabel->setObjectName("deviceIcon");
        QFont iconFont = m_iconLabel->font();
        iconFont.setPixelSize(24);
        m_iconLabel->setFont(iconFont);

        layout->addWidget(m_iconLabel, 0, Qt::AlignTop);

        QVBoxLayout *infoLayout = new QVBoxLayout();
        m_nameLabel = new QLabel(device.name, this);
        m_nameLabel->setObjectName("deviceTitle");
        m_statusLabel = new QLabel(this);
        m_statusLabel->setObjectName("deviceStatus");
        infoLayout->addWidget(m_nameLabel);
        infoLayout->addWidget(m_statusLabel);

        m_controlsWidget = new QWidget(this);
        m_controlsLayout = new QHBoxLayout(m_controlsWidget);
        m_controlsLayout->setContentsMargins(0, 0, 0, 0);
        m_controlsLayout->setSpacing(5);
        infoLayout->addWidget(m_controlsWidget);

        layout->addLayout(infoLayout, 1);

        m_actionButton = new QPushButton(this);
        m_actionButton->setFixedSize(100, 36);
        m_actionButton->setObjectName("actionButton");
        layout->addWidget(m_actionButton, 0, Qt::AlignTop);

        buildControls();
        connectSignals();
        refreshVisualState();
    }

    void applyBindings(const QList<DatabaseManager::SceneDeviceBinding> &bindings)
    {
        if (bindings.isEmpty())
        {
            return;
        }

        m_bindCheck->setChecked(true);

        for (const auto &binding : bindings)
        {
            if (m_device.type == "CURTAIN")
            {
                if (binding.targetState == "POSITION")
                {
                    QSignalBlocker blocker(m_curtainSlider);
                    m_curtainSlider->setValue(binding.targetValue.toInt());
                    continue;
                }
                if (binding.targetState == "OPEN")
                {
                    QSignalBlocker blocker(m_curtainSlider);
                    m_curtainSlider->setValue(100);
                    continue;
                }
                if (binding.targetState == "CLOSE")
                {
                    QSignalBlocker blocker(m_curtainSlider);
                    m_curtainSlider->setValue(0);
                    continue;
                }
            }

            if (binding.targetState == "ON" || binding.targetState == "OFF")
            {
                m_powerState = binding.targetState;
                continue;
            }

            if (binding.targetState == "TEMP" && m_tempSpinBox)
            {
                QSignalBlocker blocker(m_tempSpinBox);
                m_tempSpinBox->setValue(binding.targetValue.toInt());
                m_powerState = "ON";
            }
            else if (binding.targetState == "MODE" && m_modeCombo)
            {
                QSignalBlocker blocker(m_modeCombo);
                m_modeCombo->setCurrentText(acModeValueToLabel(binding.targetValue));
                m_powerState = "ON";
            }
            else if (binding.targetState == "FAN" && m_fanCombo)
            {
                QSignalBlocker blocker(m_fanCombo);
                m_fanCombo->setCurrentText(acFanValueToLabel(binding.targetValue));
                m_powerState = "ON";
            }
            else if (binding.targetState == "BRI" && m_brightnessSpinBox)
            {
                QSignalBlocker blocker(m_brightnessSpinBox);
                m_brightnessSpinBox->setValue(binding.targetValue.toInt());
                m_powerState = "ON";
            }
            else if (binding.targetState == "COLOR" && m_colorTempCombo)
            {
                QSignalBlocker blocker(m_colorTempCombo);
                m_colorTempCombo->setCurrentText(colorValueToLabel(binding.targetValue));
                m_powerState = "ON";
            }
        }

        refreshVisualState();
    }

    void appendBindings(QList<DatabaseManager::SceneDeviceBinding> &bindings, int sceneId) const
    {
        if (!m_bindCheck->isChecked())
        {
            return;
        }

        auto appendBinding = [&](const QString &state, const QString &value = QString()) {
            DatabaseManager::SceneDeviceBinding binding;
            binding.id = -1;
            binding.sceneId = sceneId;
            binding.deviceId = m_device.id;
            binding.deviceName = m_device.name;
            binding.deviceType = m_device.type;
            binding.identifier = m_device.deviceId;
            binding.targetState = state;
            binding.targetValue = value;
            binding.delayMs = 0;
            bindings.append(binding);
        };

        if (m_device.type == "CURTAIN")
        {
            appendBinding("POSITION", QString::number(m_curtainSlider ? m_curtainSlider->value() : 0));
            return;
        }

        appendBinding(m_powerState == "ON" ? "ON" : "OFF");

        if (m_powerState != "ON")
        {
            return;
        }

        if (m_device.type == "AC")
        {
            appendBinding("TEMP", QString::number(m_tempSpinBox->value()));
            appendBinding("MODE", acModeLabelToValue(m_modeCombo->currentText()));
            appendBinding("FAN", acFanLabelToValue(m_fanCombo->currentText()));
        }
        else if (m_device.type == "LIGHT")
        {
            appendBinding("BRI", QString::number(m_brightnessSpinBox->value()));
            appendBinding("COLOR", colorLabelToValue(m_colorTempCombo->currentText()));
        }
    }

private:
    void buildControls()
    {
        if (m_device.type == "LIGHT")
        {
            m_iconLabel->setText("💡");

            QLabel *brightnessLabel = new QLabel("亮度:", this);
            m_brightnessSpinBox = new QSpinBox(this);
            m_brightnessSpinBox->setRange(0, 100);
            m_brightnessSpinBox->setValue(80);
            m_brightnessSpinBox->setSuffix("%");
            m_brightnessSpinBox->setMinimumWidth(80);
            m_brightnessSpinBox->setMinimumHeight(30);
            m_brightnessSpinBox->setStyleSheet("QSpinBox { border: 1px solid #ccc; border-radius: 4px; padding: 4px; font-size: 12px; } QSpinBox::up-button, QSpinBox::down-button { width: 20px; height: 15px; }");

            m_colorTempCombo = new QComboBox(this);
            m_colorTempCombo->addItems({"暖光", "自然光", "冷白光"});
            m_colorTempCombo->setMinimumWidth(100);
            m_colorTempCombo->setMinimumHeight(30);
            m_colorTempCombo->setStyleSheet("QComboBox { border: 1px solid #ccc; border-radius: 4px; padding: 4px; font-size: 12px; } QComboBox::drop-down { width: 20px; }");

            m_controlsLayout->addWidget(brightnessLabel);
            m_controlsLayout->addWidget(m_brightnessSpinBox);
            m_controlsLayout->addWidget(m_colorTempCombo);
        }
        else if (m_device.type == "AC")
        {
            m_iconLabel->setText("❄️");

            m_tempSpinBox = new QSpinBox(this);
            m_tempSpinBox->setRange(16, 30);
            m_tempSpinBox->setValue(26);
            m_tempSpinBox->setSuffix("C");
            m_tempSpinBox->setMinimumWidth(90);
            m_tempSpinBox->setMinimumHeight(30);
            m_tempSpinBox->setStyleSheet("QSpinBox { border: 1px solid #ccc; border-radius: 4px; padding: 4px; font-size: 12px; } QSpinBox::up-button, QSpinBox::down-button { width: 20px; height: 15px; }");

            m_modeCombo = new QComboBox(this);
            m_modeCombo->addItems({"制冷", "制热", "送风", "除湿"});
            m_modeCombo->setMinimumWidth(90);
            m_modeCombo->setMinimumHeight(30);
            m_modeCombo->setStyleSheet("QComboBox { border: 1px solid #ccc; border-radius: 4px; padding: 4px; font-size: 12px; } QComboBox::drop-down { width: 20px; }");

            m_fanCombo = new QComboBox(this);
            m_fanCombo->addItems({"自动", "低风", "中风", "高风"});
            m_fanCombo->setMinimumWidth(90);
            m_fanCombo->setMinimumHeight(30);
            m_fanCombo->setStyleSheet("QComboBox { border: 1px solid #ccc; border-radius: 4px; padding: 4px; font-size: 12px; } QComboBox::drop-down { width: 20px; }");

            m_controlsLayout->addWidget(m_tempSpinBox);
            m_controlsLayout->addWidget(m_modeCombo);
            m_controlsLayout->addWidget(m_fanCombo);
        }
        else if (m_device.type == "CURTAIN")
        {
            m_iconLabel->setText("🪟");

            QLabel *positionLabel = new QLabel("开合度:", this);
            m_curtainSlider = new QSlider(Qt::Horizontal, this);
            m_curtainSlider->setRange(0, 100);
            m_curtainSlider->setValue(m_device.status);
            m_curtainSlider->setMinimumWidth(150);
            m_curtainSlider->setMaximumWidth(200);
            m_curtainSlider->setTickPosition(QSlider::TicksBelow);
            m_curtainSlider->setTickInterval(10);
            m_curtainSlider->setStyleSheet("QSlider::handle:horizontal { background: #4CAF50; border: 1px solid #4CAF50; width: 18px; margin: -8px 0; border-radius: 9px; } QSlider::sub-page:horizontal { background: #4CAF50; border-radius: 4px; } QSlider::add-page:horizontal { background: #ccc; border-radius: 4px; }");

            m_positionValueLabel = new QLabel(this);
            m_positionValueLabel->setMinimumWidth(40);

            m_controlsLayout->addWidget(positionLabel);
            m_controlsLayout->addWidget(m_curtainSlider);
            m_controlsLayout->addWidget(m_positionValueLabel);
        }
        else if (m_device.type == "FAN")
        {
            m_iconLabel->setText("🌀");
        }
        else
        {
            m_iconLabel->setText("操作");
        }
    }

    void connectSignals()
    {
        connect(m_bindCheck, &QCheckBox::toggled, this, [this]() {
            refreshVisualState();
        });

        connect(m_actionButton, &QPushButton::clicked, this, [this]() {
            if (m_device.type == "CURTAIN")
            {
                m_bindCheck->setChecked(true);
                m_curtainSlider->setValue((m_curtainSlider && m_curtainSlider->value() == 0) ? 100 : 0);
                return;
            }

            m_bindCheck->setChecked(true);
            m_powerState = (m_powerState == "ON") ? "OFF" : "ON";
            refreshVisualState();
        });

        if (m_tempSpinBox)
        {
            connect(m_tempSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, [this]() {
                m_bindCheck->setChecked(true);
                m_powerState = "ON";
                refreshVisualState();
            });
        }

        if (m_modeCombo)
        {
            connect(m_modeCombo, &QComboBox::currentTextChanged, this, [this]() {
                m_bindCheck->setChecked(true);
                m_powerState = "ON";
                refreshVisualState();
            });
        }

        if (m_fanCombo)
        {
            connect(m_fanCombo, &QComboBox::currentTextChanged, this, [this]() {
                m_bindCheck->setChecked(true);
                m_powerState = "ON";
                refreshVisualState();
            });
        }

        if (m_brightnessSpinBox)
        {
            connect(m_brightnessSpinBox, QOverload<int>::of(&QSpinBox::valueChanged), this, [this]() {
                m_bindCheck->setChecked(true);
                m_powerState = "ON";
                refreshVisualState();
            });
        }

        if (m_colorTempCombo)
        {
            connect(m_colorTempCombo, &QComboBox::currentTextChanged, this, [this]() {
                m_bindCheck->setChecked(true);
                m_powerState = "ON";
                refreshVisualState();
            });
        }

        if (m_curtainSlider)
        {
            connect(m_curtainSlider, &QSlider::valueChanged, this, [this](int value) {
                m_bindCheck->setChecked(true);
                if (m_positionValueLabel)
                {
                    m_positionValueLabel->setText(QString("%1%").arg(value));
                }
                refreshVisualState();
            });
        }
    }

    void refreshVisualState()
    {
        const bool isCurtain = m_device.type == "CURTAIN";
        const bool checked = m_bindCheck->isChecked();
        const bool active = isCurtain ? (m_curtainSlider && m_curtainSlider->value() > 0) : (m_powerState == "ON");

        m_iconLabel->setProperty("active", active);
        style()->unpolish(m_iconLabel);
        style()->polish(m_iconLabel);

        if (isCurtain)
        {
            const int value = m_curtainSlider ? m_curtainSlider->value() : 0;
            m_statusLabel->setText(QString("开合度 %1%").arg(value));
            if (m_positionValueLabel)
            {
                m_positionValueLabel->setText(QString("%1%").arg(value));
            }
            m_actionButton->setText(value == 0 ? "开启窗帘" : "关闭窗帘");
        }
        else
        {
            m_statusLabel->setText(active ? "ON" : "OFF");
            if (m_device.type == "AC")
            {
                m_actionButton->setText(active ? "关闭空调" : "开启空调");
            }
            else
            {
                m_actionButton->setText(active ? "关闭" : "开启");
            }
        }

        if (m_controlsWidget)
        {
            Q_UNUSED(checked);
            m_controlsWidget->setEnabled(true);
        }
    }

    DatabaseManager::DeviceData m_device;
    QString m_powerState;

    QCheckBox *m_bindCheck = nullptr;
    QLabel *m_iconLabel = nullptr;
    QLabel *m_nameLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    QPushButton *m_actionButton = nullptr;
    QWidget *m_controlsWidget = nullptr;
    QHBoxLayout *m_controlsLayout = nullptr;

    QSpinBox *m_tempSpinBox = nullptr;
    QComboBox *m_modeCombo = nullptr;
    QComboBox *m_fanCombo = nullptr;

    QSpinBox *m_brightnessSpinBox = nullptr;
    QComboBox *m_colorTempCombo = nullptr;

    QSlider *m_curtainSlider = nullptr;
    QLabel *m_positionValueLabel = nullptr;
};

SceneEditDialog::SceneEditDialog(QWidget *parent, int sceneId)
    : QDialog(parent), m_sceneId(sceneId)
{
    setupUi();
    populateDeviceList();
    if (m_sceneId != -1)
    {
        loadData();
        setWindowTitle("编辑场景");
    }
    else
    {
        setWindowTitle("新增场景");
    }
    resize(780, 720);
}

void SceneEditDialog::setupUi()
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    QGroupBox *infoGroup = new QGroupBox("基本信息", this);
    QFormLayout *formLayout = new QFormLayout(infoGroup);

    m_nameEdit = new QLineEdit(this);
    m_descEdit = new QTextEdit(this);
    m_descEdit->setMaximumHeight(60);
    m_enabledCheck = new QCheckBox("启用该场景", this);
    m_enabledCheck->setChecked(true);

    formLayout->addRow("场景名称:", m_nameEdit);
    formLayout->addRow("场景描述:", m_descEdit);
    formLayout->addRow("", m_enabledCheck);

    mainLayout->addWidget(infoGroup);

    QGroupBox *deviceGroup = new QGroupBox("设备配置", this);
    QVBoxLayout *deviceLayout = new QVBoxLayout(deviceGroup);
    m_deviceList = new QListWidget(this);
    m_deviceList->setSelectionMode(QAbstractItemView::NoSelection);
    m_deviceList->setSpacing(8);
    deviceLayout->addWidget(m_deviceList);

    mainLayout->addWidget(deviceGroup);

    QDialogButtonBox *buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, this);
    connect(buttons, &QDialogButtonBox::accepted, this, [this]() {
        if (validate())
        {
            accept();
        }
    });
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLayout->addWidget(buttons);
}

void SceneEditDialog::populateDeviceList()
{
    const auto devices = DatabaseManager::instance().getAllDevices();
    m_deviceList->clear();
    m_rows.clear();

    for (const auto &device : devices)
    {
        QListWidgetItem *item = new QListWidgetItem(m_deviceList);
        item->setSizeHint(QSize(0, (device.type == "AC" || device.type == "LIGHT" || device.type == "CURTAIN") ? 130 : 95));

        SceneDeviceConfigWidget *widget = new SceneDeviceConfigWidget(device, m_deviceList);
        m_deviceList->setItemWidget(item, widget);

        DeviceRow row;
        row.deviceId = device.id;
        row.deviceName = device.name;
        row.deviceType = device.type;
        row.widget = widget;
        m_rows.append(row);
    }
}

void SceneEditDialog::loadData()
{
    const auto scene = DatabaseManager::instance().getScene(m_sceneId);
    m_nameEdit->setText(scene.name);
    m_descEdit->setText(scene.description);
    m_enabledCheck->setChecked(scene.enabled);

    QHash<int, QList<DatabaseManager::SceneDeviceBinding>> groupedBindings;
    const auto bindings = DatabaseManager::instance().getSceneBindings(m_sceneId);
    for (const auto &binding : bindings)
    {
        groupedBindings[binding.deviceId].append(binding);
    }

    for (auto &row : m_rows)
    {
        row.widget->applyBindings(groupedBindings.value(row.deviceId));
    }
}

bool SceneEditDialog::validate()
{
    if (m_nameEdit->text().trimmed().isEmpty())
    {
        QMessageBox::warning(this, "校验失败", "场景名称不能为空");
        return false;
    }

    return true;
}

DatabaseManager::SceneData SceneEditDialog::getSceneData() const
{
    DatabaseManager::SceneData data;
    data.id = m_sceneId;
    data.name = m_nameEdit->text().trimmed();
    data.description = m_descEdit->toPlainText().trimmed();
    data.enabled = m_enabledCheck->isChecked();
    return data;
}

QList<DatabaseManager::SceneDeviceBinding> SceneEditDialog::getBindings() const
{
    QList<DatabaseManager::SceneDeviceBinding> bindings;
    for (const auto &row : m_rows)
    {
        row.widget->appendBindings(bindings, m_sceneId);
    }
    return bindings;
}
