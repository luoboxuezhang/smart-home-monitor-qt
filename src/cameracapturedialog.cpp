#include "cameracapturedialog.h"

#include "facecomparisonservice.h"

#include <QCamera>
#include <QDateTime>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QLabel>
#include <QMediaDevices>
#include <QPixmap>
#include <QPushButton>
#include <QStandardPaths>
#include <QVBoxLayout>
#include <QVideoWidget>

namespace
{
QString zh(const char *text)
{
    return QString::fromUtf8(text);
}

bool isImageTooDark(const QImage &image)
{
    if (image.isNull())
    {
        return true;
    }

    qint64 brightnessSum = 0;
    qint64 sampleCount = 0;
    const int stepY = qMax(1, image.height() / 32);
    const int stepX = qMax(1, image.width() / 32);

    for (int y = 0; y < image.height(); y += stepY)
    {
        const QRgb *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); x += stepX)
        {
            const QColor color(line[x]);
            brightnessSum += color.red() + color.green() + color.blue();
            ++sampleCount;
        }
    }

    if (sampleCount == 0)
    {
        return true;
    }

    const double averageBrightness = static_cast<double>(brightnessSum) / (sampleCount * 3.0);
    return averageBrightness < 18.0;
}
}

CameraCaptureDialog::CameraCaptureDialog(const QString &title,
                                         Mode mode,
                                         FaceComparisonService *faceService,
                                         QWidget *parent)
    : QDialog(parent),
      m_camera(nullptr),
      m_imageCapture(nullptr),
      m_videoWidget(nullptr),
      m_previewLabel(nullptr),
      m_statusLabel(nullptr),
      m_captureBtn(nullptr),
      m_buttonBox(nullptr),
      m_mode(mode),
      m_faceService(faceService),
      m_autoScanInProgress(false)
{
    setupUi(title);

    connect(&m_autoCaptureTimer, &QTimer::timeout, this, &CameraCaptureDialog::triggerAutoCapture);
    m_autoCaptureTimer.setSingleShot(true);

    const QList<QCameraDevice> cameras = QMediaDevices::videoInputs();
    if (cameras.isEmpty())
    {
        m_lastErrorMessage = zh(u8"未检测到可用摄像头");
        m_statusLabel->setText(m_lastErrorMessage);
        m_captureBtn->setEnabled(false);
        return;
    }

    m_camera = new QCamera(cameras.constFirst(), this);
    m_imageCapture = new QImageCapture(this);
    m_captureSession.setCamera(m_camera);
    m_captureSession.setVideoOutput(m_videoWidget);
    m_captureSession.setImageCapture(m_imageCapture);

    connect(m_captureBtn, &QPushButton::clicked, this, &CameraCaptureDialog::onCaptureClicked);
    connect(m_imageCapture, &QImageCapture::imageSaved, this, &CameraCaptureDialog::onImageSaved);
    connect(m_imageCapture, &QImageCapture::errorOccurred, this, &CameraCaptureDialog::onCaptureErrorOccurred);

    m_camera->start();

    if (m_mode == Mode::AutoLoginScan)
    {
        m_captureBtn->hide();
        if (QPushButton *okButton = m_buttonBox->button(QDialogButtonBox::Ok))
        {
            okButton->hide();
        }
        m_statusLabel->setText(zh(u8"正在自动扫描人脸，请保持正视摄像头"));
        scheduleNextAutoCapture(800);
    }
    else
    {
        enterRegisterScanState(true);
    }
}

QString CameraCaptureDialog::capturedImagePath() const
{
    return m_capturedImagePath;
}

QString CameraCaptureDialog::matchedUserId() const
{
    return m_matchedUserId;
}

QString CameraCaptureDialog::lastErrorMessage() const
{
    return m_lastErrorMessage;
}

void CameraCaptureDialog::onCaptureClicked()
{
    if (!m_imageCapture || !m_imageCapture->isReadyForCapture())
    {
        m_statusLabel->setText(zh(u8"摄像头尚未准备好，请稍后重试"));
        scheduleNextAutoCapture(1000);
        return;
    }

    cleanupTemporaryCapture();

    const QString baseDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir dir(baseDir);
    dir.mkpath(QStringLiteral("."));

    const QString filePath = dir.filePath(QStringLiteral("face_capture_%1.jpg").arg(QDateTime::currentMSecsSinceEpoch()));
    m_imageCapture->captureToFile(filePath);

    if (m_mode == Mode::AutoLoginScan)
    {
        m_statusLabel->setText(zh(u8"正在识别人脸，请保持不动"));
    }
    else
    {
        m_statusLabel->setText(zh(u8"正在采集注册照片，请保持不动"));
    }
}

void CameraCaptureDialog::onImageSaved(int, const QString &filePath)
{
    m_capturedImagePath = filePath;
    const QImage image(filePath);

    if (m_mode == Mode::AutoRegisterCapture)
    {
        if (isImageTooDark(image))
        {
            cleanupTemporaryCapture();
            m_statusLabel->setText(zh(u8"检测到画面过暗，正在重新采集"));
            enterRegisterScanState(true);
            return;
        }

        showRegisterPreview(filePath);
        return;
    }

    if (!m_faceService)
    {
        m_lastErrorMessage = zh(u8"人脸服务未初始化");
        reject();
        return;
    }

    m_autoScanInProgress = true;
    const FaceComparisonService::FaceSearchResult result = m_faceService->searchFace(filePath);
    m_autoScanInProgress = false;

    if (result.requestSucceeded && result.matched)
    {
        m_matchedUserId = result.matchedUserId;
        m_statusLabel->setText(zh(u8"匹配成功，正在登录"));
        accept();
        return;
    }

    if (!result.requestSucceeded)
    {
        m_lastErrorMessage = result.message;
        m_statusLabel->setText(zh(u8"人脸服务不可用，请改用账号密码登录"));
        reject();
        return;
    }

    m_statusLabel->setText(zh(u8"未识别到已注册账号，继续扫描中"));
    scheduleNextAutoCapture(1200);
}

void CameraCaptureDialog::onCaptureErrorOccurred(int, QImageCapture::Error, const QString &errorString)
{
    Q_UNUSED(errorString);

    if (m_mode == Mode::AutoLoginScan)
    {
        m_statusLabel->setText(zh(u8"采集失败，正在重试"));
        scheduleNextAutoCapture(1000);
        return;
    }

    m_statusLabel->setText(zh(u8"注册采集失败，正在重新采集"));
    enterRegisterScanState(true);
}

void CameraCaptureDialog::triggerAutoCapture()
{
    if (m_autoScanInProgress)
    {
        return;
    }

    onCaptureClicked();
}

void CameraCaptureDialog::setupUi(const QString &title)
{
    setWindowTitle(title);
    resize(720, 620);

    auto *layout = new QVBoxLayout(this);

    m_videoWidget = new QVideoWidget(this);
    m_videoWidget->setMinimumSize(640, 420);
    layout->addWidget(m_videoWidget);

    m_previewLabel = new QLabel(this);
    m_previewLabel->setMinimumSize(640, 420);
    m_previewLabel->setAlignment(Qt::AlignCenter);
    m_previewLabel->setStyleSheet(QStringLiteral("background: #101820; color: #ffffff; border-radius: 8px;"));
    m_previewLabel->hide();
    layout->addWidget(m_previewLabel);

    m_statusLabel = new QLabel(zh(u8"正在初始化摄像头..."), this);
    layout->addWidget(m_statusLabel);

    m_captureBtn = new QPushButton(zh(u8"重新采集"), this);
    m_captureBtn->hide();
    layout->addWidget(m_captureBtn);

    m_buttonBox = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(m_buttonBox, &QDialogButtonBox::accepted, this, [this]() {
        if (m_capturedImagePath.isEmpty())
        {
            m_statusLabel->setText(zh(u8"请先完成采集"));
            return;
        }
        accept();
    });
    connect(m_buttonBox, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addWidget(m_buttonBox);
}

void CameraCaptureDialog::scheduleNextAutoCapture(int delayMs)
{
    m_autoCaptureTimer.start(delayMs);
}

void CameraCaptureDialog::cleanupTemporaryCapture(const QString &keepPath)
{
    if (!m_capturedImagePath.isEmpty() && m_capturedImagePath != keepPath && QFile::exists(m_capturedImagePath))
    {
        QFile::remove(m_capturedImagePath);
    }

    if (keepPath.isEmpty())
    {
        m_capturedImagePath.clear();
    }
}

void CameraCaptureDialog::enterRegisterScanState(bool scheduleCapture)
{
    if (m_previewLabel)
    {
        m_previewLabel->hide();
        m_previewLabel->clear();
    }
    if (m_videoWidget)
    {
        m_videoWidget->show();
    }
    if (m_captureBtn)
    {
        m_captureBtn->show();
        m_captureBtn->setText(zh(u8"重新采集"));
    }
    if (QPushButton *okButton = m_buttonBox->button(QDialogButtonBox::Ok))
    {
        okButton->hide();
    }

    m_statusLabel->setText(zh(u8"3 秒后自动采集注册人脸，请保持正视摄像头"));
    if (scheduleCapture)
    {
        scheduleNextAutoCapture(3000);
    }
}

void CameraCaptureDialog::showRegisterPreview(const QString &filePath)
{
    const QPixmap preview(filePath);
    if (preview.isNull())
    {
        cleanupTemporaryCapture();
        m_statusLabel->setText(zh(u8"预览加载失败，正在重新采集"));
        enterRegisterScanState(true);
        return;
    }

    if (m_videoWidget)
    {
        m_videoWidget->hide();
    }
    if (m_previewLabel)
    {
        m_previewLabel->setPixmap(preview.scaled(m_previewLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
        m_previewLabel->show();
    }
    if (m_captureBtn)
    {
        m_captureBtn->show();
        m_captureBtn->setText(zh(u8"重新采集"));
    }
    if (QPushButton *okButton = m_buttonBox->button(QDialogButtonBox::Ok))
    {
        okButton->show();
        okButton->setText(zh(u8"确认使用"));
    }

    m_statusLabel->setText(zh(u8"已完成注册人脸采集，请确认或重新采集"));
}
