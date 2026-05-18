#ifndef VOICECONTROL_H
#define VOICECONTROL_H

#include <QObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QByteArray>
#include <QAudioSource>
#include <QFile>
#include <QMediaDevices>
#include <QTimer>

class VoiceControl : public QObject
{
    Q_OBJECT

public:
    explicit VoiceControl(QObject *parent = nullptr);
    ~VoiceControl();

    void startRecording();
    void stopRecording();
    bool isRecording() const;

signals:
    void statusChanged(const QString &message);
    void jsonResponseReceived(const QString &jsonResponse);

private slots:
    void onNetworkFinished(QNetworkReply *reply);
    void uploadToOSS(const QByteArray &data);
    void sendToCoze(const QString &url);

private:
    QNetworkAccessManager *manager;
    QString apiKey;
    QByteArray audioData;
    bool m_isRecording;
    QAudioSource *audioSource;
    QFile *audioFile;
    QMediaDevices *mediaDevices;
    
    QString ossAccessKeyId;
    QString ossAccessKeySecret;
    QString ossBucketName;
    QString ossEndpoint;
    QString cozeEndpoint;
    
    QByteArray calculateHMACSHA1(const QByteArray &message, const QByteArray &key);
    QByteArray createWavFile(const QByteArray &pcmData, int sampleRate, int channels, int bitsPerSample);
};

#endif // VOICECONTROL_H
