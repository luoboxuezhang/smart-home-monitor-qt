#ifndef FACECOMPARISONSERVICE_H
#define FACECOMPARISONSERVICE_H

#include <QDateTime>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>
#include <QUrl>

class FaceComparisonService : public QObject
{
    Q_OBJECT
public:
    struct FaceSearchResult
    {
        bool requestSucceeded = false;
        bool matched = false;
        QString matchedUserId;
        QString message;
        double score = -1.0;
    };

    struct FaceOperationResult
    {
        bool success = false;
        QString message;
    };

    explicit FaceComparisonService(QObject *parent = nullptr);

    FaceSearchResult searchFace(const QString &verifyFacePath);
    FaceOperationResult upsertUserFace(const QString &userId, const QString &faceImagePath);

private:
    bool ensureAccessToken(QString *errorMessage);
    QJsonObject getJson(const QUrl &url, QString *errorMessage);
    QJsonObject postJson(const QString &endpointPath, const QJsonObject &body, QString *errorMessage);
    QString encodeImageBase64(const QString &filePath) const;

    QNetworkAccessManager *m_networkManager;
    QString m_apiKey;
    QString m_secretKey;
    QString m_groupId;
    QString m_accessToken;
    QDateTime m_accessTokenExpireAt;
    double m_matchThreshold;
};

#endif // FACECOMPARISONSERVICE_H
