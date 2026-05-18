#ifndef CAMERACAPTUREDIALOG_H
#define CAMERACAPTUREDIALOG_H

#include <QDialog>
#include <QImageCapture>
#include <QMediaCaptureSession>
#include <QString>
#include <QTimer>

class FaceComparisonService;
class QCamera;
class QDialogButtonBox;
class QLabel;
class QPushButton;
class QVideoWidget;

class CameraCaptureDialog : public QDialog
{
    Q_OBJECT
public:
    enum class Mode
    {
        AutoRegisterCapture,
        AutoLoginScan
    };

    explicit CameraCaptureDialog(const QString &title,
                                 Mode mode,
                                 FaceComparisonService *faceService = nullptr,
                                 QWidget *parent = nullptr);

    QString capturedImagePath() const;
    QString matchedUserId() const;
    QString lastErrorMessage() const;

private slots:
    void onCaptureClicked();
    void onImageSaved(int id, const QString &filePath);
    void onCaptureErrorOccurred(int id, QImageCapture::Error error, const QString &errorString);
    void triggerAutoCapture();

private:
    void setupUi(const QString &title);
    void scheduleNextAutoCapture(int delayMs);
    void cleanupTemporaryCapture(const QString &keepPath = QString());
    void enterRegisterScanState(bool scheduleCapture);
    void showRegisterPreview(const QString &filePath);

    QCamera *m_camera;
    QMediaCaptureSession m_captureSession;
    QImageCapture *m_imageCapture;
    QVideoWidget *m_videoWidget;
    QLabel *m_previewLabel;
    QLabel *m_statusLabel;
    QPushButton *m_captureBtn;
    QDialogButtonBox *m_buttonBox;
    QTimer m_autoCaptureTimer;
    QString m_capturedImagePath;
    QString m_matchedUserId;
    QString m_lastErrorMessage;
    Mode m_mode;
    FaceComparisonService *m_faceService;
    bool m_autoScanInProgress;
};

#endif // CAMERACAPTUREDIALOG_H
