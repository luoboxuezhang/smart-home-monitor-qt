#ifndef LOGINWIDGET_H
#define LOGINWIDGET_H

#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QString>
#include <QVBoxLayout>
#include <QWidget>

#include "cameracapturedialog.h"
#include "facecomparisonservice.h"

class LoginWidget : public QWidget
{
    Q_OBJECT
public:
    explicit LoginWidget(QWidget *parent = nullptr);

signals:
    void loginSuccessful();

private slots:
    void onLoginClicked();
    void onRegisterClicked();
    void onLoginModeSelected();
    void onRegisterModeSelected();
    void onActionButtonClicked();
    void onBackButtonClicked();
    void onCaptureFaceClicked();

private:
    void setupUi();
    void setBusyState(bool busy);
    void updateFaceSelectorTexts();
    void setPasswordFallbackVisible(bool visible);
    bool tryPasswordFallbackLogin();

    QLineEdit *m_usernameEdit;
    QLineEdit *m_passwordEdit;
    QLabel *m_faceImageLabel;
    QLabel *m_loginHintLabel;
    QPushButton *m_loginModeBtn;
    QPushButton *m_registerModeBtn;
    QPushButton *m_actionBtn;
    QPushButton *m_backBtn;
    QPushButton *m_selectVerifyFaceBtn;
    QWidget *m_passwordFallbackWidget;
    QWidget *m_formWidget;
    QGroupBox *m_modeGroup;
    bool m_isLoginMode;
    bool m_passwordFallbackVisible;
    QString m_selectedFacePath;
    FaceComparisonService *m_faceComparisonService;
};

#endif // LOGINWIDGET_H
