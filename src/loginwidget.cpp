#include "loginwidget.h"

#include "databasemanager.h"

#include <QColor>
#include <QFont>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QMessageBox>

namespace
{
QString zh(const char *text)
{
    return QString::fromUtf8(text);
}
}

LoginWidget::LoginWidget(QWidget *parent)
    : QWidget(parent),
      m_usernameEdit(nullptr),
      m_passwordEdit(nullptr),
      m_faceImageLabel(nullptr),
      m_loginHintLabel(nullptr),
      m_loginModeBtn(nullptr),
      m_registerModeBtn(nullptr),
      m_actionBtn(nullptr),
      m_backBtn(nullptr),
      m_selectVerifyFaceBtn(nullptr),
      m_passwordFallbackWidget(nullptr),
      m_formWidget(nullptr),
      m_modeGroup(nullptr),
      m_isLoginMode(false),
      m_passwordFallbackVisible(false),
      m_faceComparisonService(new FaceComparisonService(this))
{
    setupUi();
}

void LoginWidget::setupUi()
{
    setObjectName(QStringLiteral("LoginWidget"));
    setStyleSheet(QStringLiteral(
        "QWidget#LoginWidget {"
        " background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #2c3e50, stop:1 #4ca1af);"
        "}"));

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setAlignment(Qt::AlignCenter);

    auto *centerCard = new QFrame(this);
    centerCard->setObjectName(QStringLiteral("LoginCard"));
    centerCard->setFixedWidth(400);
    centerCard->setStyleSheet(QStringLiteral(
        "QFrame#LoginCard {\n"
        "    background-color: #ffffff;\n"
        "    border-radius: 15px;\n"
        "}"));

    auto *shadowEffect = new QGraphicsDropShadowEffect(centerCard);
    shadowEffect->setBlurRadius(20);
    shadowEffect->setColor(QColor(0, 0, 0, 50));
    shadowEffect->setOffset(0, 5);
    centerCard->setGraphicsEffect(shadowEffect);
    mainLayout->addWidget(centerCard);

    auto *cardLayout = new QVBoxLayout(centerCard);
    cardLayout->setContentsMargins(40, 50, 40, 50);
    cardLayout->setSpacing(20);

    auto *titleLabel = new QLabel(zh(u8"智能家居监控平台"), centerCard);
    titleLabel->setAlignment(Qt::AlignCenter);
    QFont titleFont = titleLabel->font();
    titleFont.setPointSize(20);
    titleFont.setBold(true);
    titleLabel->setFont(titleFont);
    titleLabel->setStyleSheet(QStringLiteral("color: #2c3e50; margin-bottom: 20px;"));
    cardLayout->addWidget(titleLabel);

    const QString primaryBtnStyle = QStringLiteral(
        "QPushButton {\n"
        "    background-color: #3498db;\n"
        "    color: white;\n"
        "    border: none;\n"
        "    border-radius: 20px;\n"
        "    font-size: 15px;\n"
        "    padding: 10px 20px;\n"
        "    font-weight: bold;\n"
        "}\n"
        "QPushButton:hover {\n"
        "    background-color: #2980b9;\n"
        "}\n"
        "QPushButton:pressed {\n"
        "    background-color: #1f618d;\n"
        "}");

    const QString registerBtnStyle = QStringLiteral(
        "QPushButton {\n"
        "    background-color: #2ecc71;\n"
        "    color: white;\n"
        "    border: none;\n"
        "    border-radius: 20px;\n"
        "    font-size: 15px;\n"
        "    padding: 10px 20px;\n"
        "    font-weight: bold;\n"
        "}\n"
        "QPushButton:hover {\n"
        "    background-color: #27ae60;\n"
        "}\n"
        "QPushButton:pressed {\n"
        "    background-color: #219150;\n"
        "}");

    const QString secondaryBtnStyle = QStringLiteral(
        "QPushButton {\n"
        "    background-color: transparent;\n"
        "    color: #7f8c8d;\n"
        "    border: 1px solid #bdc3c7;\n"
        "    border-radius: 20px;\n"
        "    font-size: 14px;\n"
        "    padding: 8px 16px;\n"
        "}\n"
        "QPushButton:hover {\n"
        "    background-color: #ecf0f1;\n"
        "    color: #34495e;\n"
        "}");

    const QString inputStyle = QStringLiteral(
        "QLineEdit {\n"
        "    border: 1px solid #dfe6e9;\n"
        "    border-radius: 8px;\n"
        "    padding: 10px 15px;\n"
        "    font-size: 14px;\n"
        "    background-color: #fdfdfd;\n"
        "    selection-background-color: #3498db;\n"
        "}\n"
        "QLineEdit:focus {\n"
        "    border: 1px solid #3498db;\n"
        "    background-color: #ffffff;\n"
        "}");

    m_modeGroup = new QGroupBox(centerCard);
    m_modeGroup->setStyleSheet(QStringLiteral("QGroupBox { border: none; }"));
    auto *modeLayout = new QVBoxLayout(m_modeGroup);
    modeLayout->setContentsMargins(0, 0, 0, 0);
    modeLayout->setSpacing(15);

    m_loginModeBtn = new QPushButton(zh(u8"登录"), m_modeGroup);
    m_registerModeBtn = new QPushButton(zh(u8"注册"), m_modeGroup);
    m_loginModeBtn->setStyleSheet(primaryBtnStyle);
    m_registerModeBtn->setStyleSheet(registerBtnStyle);
    m_loginModeBtn->setMinimumHeight(45);
    m_registerModeBtn->setMinimumHeight(45);
    m_loginModeBtn->setCursor(Qt::PointingHandCursor);
    m_registerModeBtn->setCursor(Qt::PointingHandCursor);
    modeLayout->addWidget(m_loginModeBtn);
    modeLayout->addWidget(m_registerModeBtn);
    cardLayout->addWidget(m_modeGroup);

    m_formWidget = new QWidget(centerCard);
    auto *formLayout = new QVBoxLayout(m_formWidget);
    formLayout->setContentsMargins(0, 0, 0, 0);
    formLayout->setSpacing(15);

    m_selectVerifyFaceBtn = new QPushButton(zh(u8"打开摄像头采集"), centerCard);
    m_selectVerifyFaceBtn->setStyleSheet(secondaryBtnStyle);
    m_selectVerifyFaceBtn->setMinimumHeight(40);
    m_selectVerifyFaceBtn->setCursor(Qt::PointingHandCursor);
    formLayout->addWidget(m_selectVerifyFaceBtn);

    m_faceImageLabel = new QLabel(zh(u8"未进行人脸采集"), centerCard);
    m_faceImageLabel->setWordWrap(true);
    m_faceImageLabel->setStyleSheet(QStringLiteral("color: #7f8c8d; font-size: 12px;"));
    formLayout->addWidget(m_faceImageLabel);

    m_loginHintLabel = new QLabel(zh(u8"请先通过摄像头采集人脸"), centerCard);
    m_loginHintLabel->setWordWrap(true);
    m_loginHintLabel->setStyleSheet(QStringLiteral("color: #7f8c8d; font-size: 12px;"));
    formLayout->addWidget(m_loginHintLabel);

    m_passwordFallbackWidget = new QWidget(centerCard);
    auto *fallbackLayout = new QVBoxLayout(m_passwordFallbackWidget);
    fallbackLayout->setContentsMargins(0, 0, 0, 0);
    fallbackLayout->setSpacing(15);

    m_usernameEdit = new QLineEdit(centerCard);
    m_usernameEdit->setPlaceholderText(zh(u8"用户名"));
    m_usernameEdit->setStyleSheet(inputStyle);
    m_usernameEdit->setMinimumHeight(45);

    m_passwordEdit = new QLineEdit(centerCard);
    m_passwordEdit->setEchoMode(QLineEdit::Password);
    m_passwordEdit->setPlaceholderText(zh(u8"密码"));
    m_passwordEdit->setStyleSheet(inputStyle);
    m_passwordEdit->setMinimumHeight(45);

    fallbackLayout->addWidget(m_usernameEdit);
    fallbackLayout->addWidget(m_passwordEdit);
    formLayout->addWidget(m_passwordFallbackWidget);
    cardLayout->addWidget(m_formWidget);

    m_actionBtn = new QPushButton(centerCard);
    m_actionBtn->setStyleSheet(primaryBtnStyle);
    m_actionBtn->setMinimumHeight(45);
    m_actionBtn->setCursor(Qt::PointingHandCursor);
    cardLayout->addWidget(m_actionBtn);

    m_backBtn = new QPushButton(zh(u8"返回"), centerCard);
    m_backBtn->setStyleSheet(secondaryBtnStyle);
    m_backBtn->setMinimumHeight(35);
    m_backBtn->setCursor(Qt::PointingHandCursor);
    cardLayout->addWidget(m_backBtn);

    m_formWidget->hide();
    m_actionBtn->hide();
    m_backBtn->hide();

    connect(m_loginModeBtn, &QPushButton::clicked, this, &LoginWidget::onLoginModeSelected);
    connect(m_registerModeBtn, &QPushButton::clicked, this, &LoginWidget::onRegisterModeSelected);
    connect(m_actionBtn, &QPushButton::clicked, this, &LoginWidget::onActionButtonClicked);
    connect(m_backBtn, &QPushButton::clicked, this, &LoginWidget::onBackButtonClicked);
    connect(m_selectVerifyFaceBtn, &QPushButton::clicked, this, &LoginWidget::onCaptureFaceClicked);

    updateFaceSelectorTexts();
}

void LoginWidget::onLoginClicked()
{
    DatabaseManager &db = DatabaseManager::instance();
    if (!db.openDatabase())
    {
        QMessageBox::warning(this, zh(u8"登录失败"), zh(u8"数据库打开失败"));
        return;
    }

    onCaptureFaceClicked();
}

void LoginWidget::onRegisterClicked()
{
    const QString username = m_usernameEdit->text().trimmed();
    const QString password = m_passwordEdit->text();

    if (username.isEmpty() || password.isEmpty())
    {
        QMessageBox::warning(this, zh(u8"提示"), zh(u8"用户名和密码不能为空"));
        return;
    }

    if (m_selectedFacePath.isEmpty())
    {
        QMessageBox::warning(this, zh(u8"提示"), zh(u8"注册时必须先通过摄像头采集参考人脸"));
        return;
    }

    DatabaseManager &db = DatabaseManager::instance();
    if (!db.openDatabase())
    {
        QMessageBox::warning(this, zh(u8"注册失败"), zh(u8"数据库打开失败"));
        return;
    }

    if (db.userExists(username))
    {
        QMessageBox::warning(this, zh(u8"注册失败"), zh(u8"用户名已存在"));
        return;
    }

    if (!db.registerUser(username, password, m_selectedFacePath))
    {
        QMessageBox::warning(this, zh(u8"注册失败"), zh(u8"本地账号或参考人脸保存失败"));
        return;
    }

    setBusyState(true);
    const QString storedFacePath = db.getUserFaceImagePath(username);
    const FaceComparisonService::FaceOperationResult result = m_faceComparisonService->upsertUserFace(username, storedFacePath);
    setBusyState(false);

    if (!result.success)
    {
        db.deleteUser(username);
        QMessageBox::warning(this, zh(u8"注册失败"), zh(u8"百度人脸库注册失败，请重试"));
        return;
    }

    QMessageBox::information(this, zh(u8"注册成功"), zh(u8"用户注册成功，请登录"));
    m_selectedFacePath.clear();
    m_usernameEdit->clear();
    m_passwordEdit->clear();
    onLoginModeSelected();
}

void LoginWidget::onLoginModeSelected()
{
    m_isLoginMode = true;
    m_selectedFacePath.clear();
    m_usernameEdit->clear();
    m_passwordEdit->clear();

    m_formWidget->show();
    m_actionBtn->show();
    m_backBtn->show();
    m_modeGroup->hide();

    setPasswordFallbackVisible(false);
}

void LoginWidget::onRegisterModeSelected()
{
    m_isLoginMode = false;
    m_selectedFacePath.clear();
    m_usernameEdit->clear();
    m_passwordEdit->clear();

    m_formWidget->show();
    m_actionBtn->show();
    m_backBtn->show();
    m_modeGroup->hide();

    setPasswordFallbackVisible(true);
}

void LoginWidget::onActionButtonClicked()
{
    if (m_isLoginMode)
    {
        if (m_passwordFallbackVisible)
        {
            if (!tryPasswordFallbackLogin())
            {
                QMessageBox::warning(this, zh(u8"登录失败"), zh(u8"用户名或密码错误"));
            }
            return;
        }

        onLoginClicked();
        return;
    }

    onRegisterClicked();
}

void LoginWidget::onBackButtonClicked()
{
    m_isLoginMode = false;
    m_passwordFallbackVisible = false;
    m_selectedFacePath.clear();

    m_usernameEdit->clear();
    m_passwordEdit->clear();

    m_formWidget->hide();
    m_actionBtn->hide();
    m_backBtn->hide();
    m_modeGroup->show();

    updateFaceSelectorTexts();
}

void LoginWidget::onCaptureFaceClicked()
{
    const QString title = m_isLoginMode ? zh(u8"登录人脸扫描") : zh(u8"注册人脸采集");
    const CameraCaptureDialog::Mode mode = m_isLoginMode ? CameraCaptureDialog::Mode::AutoLoginScan
                                                         : CameraCaptureDialog::Mode::AutoRegisterCapture;
    CameraCaptureDialog dialog(title, mode, m_isLoginMode ? m_faceComparisonService : nullptr, this);
    const int dialogResult = dialog.exec();

    if (m_isLoginMode)
    {
        if (dialogResult == QDialog::Accepted && !dialog.matchedUserId().isEmpty())
        {
            DatabaseManager &db = DatabaseManager::instance();
            if (!db.openDatabase())
            {
                QMessageBox::warning(this, zh(u8"登录失败"), zh(u8"数据库打开失败"));
                return;
            }

            if (!db.userExists(dialog.matchedUserId()))
            {
                setPasswordFallbackVisible(true);
                QMessageBox::warning(this, zh(u8"安全提示"), zh(u8"未识别到符合人脸，请使用账号密码登录"));
                return;
            }

            db.setCurrentUser(dialog.matchedUserId());
            emit loginSuccessful();
            return;
        }

        setPasswordFallbackVisible(true);
        QMessageBox::warning(this, zh(u8"安全提示"), zh(u8"未识别到符合人脸，请使用账号密码登录"));
        return;
    }

    if (dialogResult != QDialog::Accepted)
    {
        return;
    }

    m_selectedFacePath = dialog.capturedImagePath();
    if (m_selectedFacePath.isEmpty())
    {
        return;
    }

    updateFaceSelectorTexts();
}

void LoginWidget::setBusyState(bool busy)
{
    m_actionBtn->setEnabled(!busy);
    m_backBtn->setEnabled(!busy);
    m_loginModeBtn->setEnabled(!busy);
    m_registerModeBtn->setEnabled(!busy);

    if (m_selectVerifyFaceBtn)
    {
        m_selectVerifyFaceBtn->setEnabled(!busy);
    }
    if (m_passwordFallbackWidget)
    {
        m_passwordFallbackWidget->setEnabled(!busy);
    }

    if (busy)
    {
        m_actionBtn->setText(zh(u8"处理中..."));
        return;
    }

    if (m_isLoginMode)
    {
        m_actionBtn->setText(m_passwordFallbackVisible ? zh(u8"账号密码登录")
                                                       : zh(u8"刷脸登录"));
        return;
    }

    m_actionBtn->setText(zh(u8"注册"));
}

void LoginWidget::updateFaceSelectorTexts()
{
    if (!m_selectVerifyFaceBtn || !m_faceImageLabel || !m_loginHintLabel)
    {
        return;
    }

    m_selectVerifyFaceBtn->setText(zh(u8"打开摄像头采集"));

    if (m_isLoginMode)
    {
        m_faceImageLabel->setText(zh(u8"打开摄像头后将自动扫描并尝试登录"));
        m_loginHintLabel->setText(
            m_passwordFallbackVisible
                ? zh(u8"未识别到符合人脸后，请输入用户名和密码继续登录")
                : zh(u8"点击“刷脸登录”或打开摄像头后，系统会自动扫描并直接登录"));
        return;
    }

    m_faceImageLabel->setText(m_selectedFacePath.isEmpty()
                                  ? zh(u8"未进行注册参考人脸采集")
                                  : zh(u8"已完成注册参考人脸采集"));
    m_loginHintLabel->setText(
        zh(u8"注册时请填写账号密码，系统会自动采集并显示预览，确认后再完成注册"));
}

void LoginWidget::setPasswordFallbackVisible(bool visible)
{
    m_passwordFallbackVisible = visible;

    if (m_selectVerifyFaceBtn)
    {
        m_selectVerifyFaceBtn->setVisible(!(m_isLoginMode && visible));
    }
    if (m_faceImageLabel)
    {
        m_faceImageLabel->setVisible(!(m_isLoginMode && visible));
    }
    if (m_passwordFallbackWidget)
    {
        m_passwordFallbackWidget->setVisible(m_isLoginMode ? visible : true);
    }
    if (visible && m_isLoginMode && m_usernameEdit)
    {
        m_usernameEdit->setFocus();
    }

    updateFaceSelectorTexts();
    setBusyState(false);
}

bool LoginWidget::tryPasswordFallbackLogin()
{
    const QString username = m_usernameEdit->text().trimmed();
    const QString password = m_passwordEdit->text();

    if (username.isEmpty() || password.isEmpty())
    {
        return false;
    }

    DatabaseManager &db = DatabaseManager::instance();
    if (!db.openDatabase())
    {
        return false;
    }

    if (!db.validateUser(username, password))
    {
        return false;
    }

    db.setCurrentUser(username);
    emit loginSuccessful();
    return true;
}
