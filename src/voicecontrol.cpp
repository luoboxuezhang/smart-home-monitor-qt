#include "voicecontrol.h"
#include <QDebug>
#include <QDir>
#include <QStandardPaths>
#include <QDateTime>
#include <QCryptographicHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QAudioDevice>
#include <QProcessEnvironment>

VoiceControl::VoiceControl(QObject *parent)
    : QObject(parent)
    , manager(new QNetworkAccessManager(this))
    , apiKey()
    , m_isRecording(false)
    , audioSource(nullptr)
    , audioFile(nullptr)
    , ossAccessKeyId()
    , ossAccessKeySecret()
    , ossBucketName()
    , ossEndpoint("oss-cn-beijing.aliyuncs.com")
    , cozeEndpoint()
{
    const QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    apiKey = env.value(QStringLiteral("COZE_VOICE_API_TOKEN"));
    cozeEndpoint = env.value(QStringLiteral("COZE_VOICE_ENDPOINT"));
    ossAccessKeyId = env.value(QStringLiteral("ALIYUN_OSS_ACCESS_KEY_ID"));
    ossAccessKeySecret = env.value(QStringLiteral("ALIYUN_OSS_ACCESS_KEY_SECRET"));
    ossBucketName = env.value(QStringLiteral("ALIYUN_OSS_BUCKET"));
    const QString envEndpoint = env.value(QStringLiteral("ALIYUN_OSS_ENDPOINT"));
    if (!envEndpoint.isEmpty()) {
        ossEndpoint = envEndpoint;
    }

    mediaDevices = new QMediaDevices(this);
    connect(manager, &QNetworkAccessManager::finished, this, &VoiceControl::onNetworkFinished);
}

VoiceControl::~VoiceControl()
{
    if (audioSource) {
        audioSource->stop();
        delete audioSource;
    }
    if (audioFile) {
        audioFile->close();
        delete audioFile;
    }
}

bool VoiceControl::isRecording() const
{
    return m_isRecording;
}

void VoiceControl::startRecording()
{
    if (m_isRecording) return;
    
    m_isRecording = true;
    emit statusChanged("正在录音...");
    
    QString tempDir = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    QString fileName = QString("recording_%1.mp3").arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"));
    QString audioFilePath = QDir(tempDir).absoluteFilePath(fileName);
    
    audioFile = new QFile(audioFilePath);
    if (!audioFile->open(QIODevice::WriteOnly)) {
        m_isRecording = false;
        emit statusChanged("无法创建录音文件");
        delete audioFile;
        audioFile = nullptr;
        return;
    }
    
    QAudioFormat format;
    format.setSampleRate(44100);
    format.setChannelCount(1);
    format.setSampleFormat(QAudioFormat::Int16);
    
    QAudioDevice info = QMediaDevices::defaultAudioInput();
    if (info.isNull()) {
        emit statusChanged("未找到音频输入设备");
        m_isRecording = false;
        audioFile->close();
        delete audioFile;
        audioFile = nullptr;
        return;
    }

    audioSource = new QAudioSource(info, format, this);
    if (audioSource->error() != QAudio::NoError) {
        emit statusChanged("音频源创建失败");
        delete audioSource;
        audioSource = nullptr;
        audioFile->close();
        delete audioFile;
        audioFile = nullptr;
        m_isRecording = false;
        return;
    }
    
    audioSource->start(audioFile);
    qDebug() << "Recording started to file:" << audioFilePath;
}

void VoiceControl::stopRecording()
{
    if (!m_isRecording) return;

    if (audioSource) {
        audioSource->stop();
        delete audioSource;
        audioSource = nullptr;
    }
    
    if (audioFile) {
        audioFile->close();
        if (audioFile->open(QIODevice::ReadOnly)) {
            audioData = audioFile->readAll();
            // Convert to WAV format as in demo
            QByteArray wavData = createWavFile(audioData, 44100, 1, 16);
            audioData = wavData;
            audioFile->close();
        }
        audioFile->deleteLater();
        audioFile = nullptr;
    }
    
    m_isRecording = false;
    emit statusChanged("录音完成，正在上传...");
    
    if (!audioData.isEmpty()) {
        QTimer::singleShot(100, this, [this]() { uploadToOSS(audioData); });
    } else {
        emit statusChanged("录音为空");
    }
}

void VoiceControl::uploadToOSS(const QByteArray &data)
{
    if (ossAccessKeyId.isEmpty() || ossAccessKeySecret.isEmpty() || ossBucketName.isEmpty()) {
        emit statusChanged("OSS environment variables are not configured");
        return;
    }

    QString objectName = QString("workflow_test_run_file/%1_%2.mp3")
                             .arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"))
                             .arg(QDateTime::currentMSecsSinceEpoch() % 10000);

    QString urlString = QString("https://%1.%2/%3").arg(ossBucketName).arg(ossEndpoint).arg(objectName);
    QUrl url(urlString);

    QNetworkRequest request;
    request.setUrl(url);

    QString date = QDateTime::currentDateTimeUtc().toString("ddd, dd MMM yyyy hh:mm:ss 'GMT'");
    QString contentType = "audio/mpeg";

    QString stringToSign = QString("PUT\n\n%1\n%2\n/%3/%4").arg(contentType).arg(date).arg(ossBucketName).arg(objectName);
    
    QByteArray message = stringToSign.toUtf8();
    QByteArray secretKey = ossAccessKeySecret.toUtf8();
    
    QByteArray signature = calculateHMACSHA1(message, secretKey);
    QByteArray signatureBase64 = signature.toBase64();
    QString authHeader = "OSS " + ossAccessKeyId + ":" + signatureBase64;

    request.setRawHeader("Host", QString("%1.%2").arg(ossBucketName).arg(ossEndpoint).toUtf8());
    request.setRawHeader("Date", date.toUtf8());
    request.setRawHeader("Content-Type", contentType.toUtf8());
    request.setRawHeader("Authorization", authHeader.toUtf8());

    QNetworkReply *reply = manager->put(request, data);
    
    // Connect locally for this specific reply to handle success/failure
    connect(reply, &QNetworkReply::finished, this, [this, reply, objectName]() {
        if (reply->error() == QNetworkReply::NoError) {
            QString fileUrl = QString("https://%1.%2/%3").arg(ossBucketName).arg(ossEndpoint).arg(objectName);
            emit statusChanged("上传成功，正在调用 Coze API...");
            QTimer::singleShot(100, this, [this, fileUrl]() { sendToCoze(fileUrl); });
        } else {
            emit statusChanged("OSS 上传失败: " + reply->errorString());
            qDebug() << "OSS Upload Error:" << reply->errorString();
        }
        reply->deleteLater();
    });
}

void VoiceControl::sendToCoze(const QString &url)
{
    if (cozeEndpoint.isEmpty() || apiKey.isEmpty()) {
        emit statusChanged("Coze voice environment variables are not configured");
        return;
    }

    QNetworkRequest request;
    request.setUrl(QUrl(cozeEndpoint));
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    if (!apiKey.isEmpty()) {
        request.setRawHeader("Authorization", ("Bearer " + apiKey).toUtf8());
    }

    QJsonObject voiceAudio;
    voiceAudio["url"] = url;
    voiceAudio["file_type"] = "audio";

    QJsonObject root;
    root["voice_audio"] = voiceAudio;

    QJsonDocument doc(root);
    QByteArray jsonData = doc.toJson(QJsonDocument::Compact);

    QNetworkReply *reply = manager->post(request, jsonData);
    
    // We handle the response in onNetworkFinished or specific connection here
    // The user wants to print the JSON string to console
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray response = reply->readAll();
            QString jsonString = QString::fromUtf8(response);
            qDebug() << "Coze Response JSON:" << jsonString; // As requested
            emit jsonResponseReceived(jsonString);
            emit statusChanged("API 调用成功");
        } else {
            emit statusChanged("API 调用失败: " + reply->errorString());
            qDebug() << "Coze API Error:" << reply->errorString();
        }
        reply->deleteLater();
    });
}

void VoiceControl::onNetworkFinished(QNetworkReply *reply)
{
    // General handler if needed, but we used specific handlers above.
    // This slot is connected in constructor but might be redundant if we use lambda for specific requests.
    // We can keep it for logging other network activities if any.
}

QByteArray VoiceControl::calculateHMACSHA1(const QByteArray &message, const QByteArray &key)
{
    QByteArray hmac;
    const int block_size = 64;
    
    QByteArray innerKeyPad(block_size, 0x36);
    QByteArray outerKeyPad(block_size, 0x5c);
    
    QByteArray tempKey = key;
    if (tempKey.length() > block_size) {
        tempKey = QCryptographicHash::hash(tempKey, QCryptographicHash::Sha1);
    }
    
    for (int i = 0; i < tempKey.length(); i++) {
        innerKeyPad[i] ^= tempKey[i];
        outerKeyPad[i] ^= tempKey[i];
    }
    
    QByteArray innerMessage = innerKeyPad + message;
    QByteArray innerHash = QCryptographicHash::hash(innerMessage, QCryptographicHash::Sha1);
    
    QByteArray outerMessage = outerKeyPad + innerHash;
    hmac = QCryptographicHash::hash(outerMessage, QCryptographicHash::Sha1);
    
    return hmac;
}

QByteArray VoiceControl::createWavFile(const QByteArray &pcmData, int sampleRate, int channels, int bitsPerSample)
{
    QByteArray wavData;
    QDataStream stream(&wavData, QIODevice::WriteOnly);
    stream.setByteOrder(QDataStream::LittleEndian);
    
    stream.writeRawData("RIFF", 4);
    int fileSize = 36 + pcmData.size();
    stream << quint32(fileSize);
    stream.writeRawData("WAVE", 4);
    stream.writeRawData("fmt ", 4);
    stream << quint32(16);
    stream << quint16(1);
    stream << quint16(channels);
    stream << quint32(sampleRate);
    stream << quint32(sampleRate * channels * bitsPerSample / 8);
    stream << quint16(channels * bitsPerSample / 8);
    stream << quint16(bitsPerSample);
    stream.writeRawData("data", 4);
    stream << quint32(pcmData.size());
    stream.writeRawData(pcmData.constData(), pcmData.size());
    
    return wavData;
}
