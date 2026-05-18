#include "facecomparisonservice.h"

#include <QDebug>
#include <QEventLoop>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcessEnvironment>
#include <QTimer>
#include <QUrlQuery>

namespace
{
const char kTokenUrl[] = "https://aip.baidubce.com/oauth/2.0/token";
const char kSearchPath[] = "/rest/2.0/face/v3/search";
const char kAddUserPath[] = "/rest/2.0/face/v3/faceset/user/add";
const char kApiHost[] = "https://aip.baidubce.com";
constexpr int kNetworkTimeoutMs = 15000;

QString zh(const char *text)
{
    return QString::fromUtf8(text);
}

bool isRecoverableSearchError(int errorCode)
{
    return errorCode >= 222200 && errorCode < 222300;
}

QString buildBaiduError(const QString &prefix, const QJsonObject &object)
{
    const int errorCode = object.value(QStringLiteral("error_code")).toInt(-1);
    const QString errorMsg = object.value(QStringLiteral("error_msg")).toString();
    if (errorMsg.isEmpty())
    {
        return prefix;
    }
    return QStringLiteral("%1：%2 (%3)").arg(prefix, errorMsg).arg(errorCode);
}
}

FaceComparisonService::FaceComparisonService(QObject *parent)
    : QObject(parent),
      m_networkManager(new QNetworkAccessManager(this)),
      m_apiKey(),
      m_secretKey(),
      m_groupId(QStringLiteral("qiyeshixun")),
      m_matchThreshold(80.0)
{
    const QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    const QString envApiKey = env.value(QStringLiteral("BAIDU_FACE_API_KEY"));
    const QString envSecretKey = env.value(QStringLiteral("BAIDU_FACE_SECRET_KEY"));
    const QString envGroupId = env.value(QStringLiteral("BAIDU_FACE_GROUP_ID"));
    const QString envThreshold = env.value(QStringLiteral("BAIDU_FACE_MATCH_THRESHOLD"));

    if (!envApiKey.isEmpty())
    {
        m_apiKey = envApiKey;
    }
    if (!envSecretKey.isEmpty())
    {
        m_secretKey = envSecretKey;
    }
    if (!envGroupId.isEmpty())
    {
        m_groupId = envGroupId;
    }
    if (!envThreshold.isEmpty())
    {
        bool ok = false;
        const double threshold = envThreshold.toDouble(&ok);
        if (ok)
        {
            m_matchThreshold = threshold;
        }
    }
}

FaceComparisonService::FaceSearchResult FaceComparisonService::searchFace(const QString &verifyFacePath)
{
    FaceSearchResult result;

    const QString verifyImageBase64 = encodeImageBase64(verifyFacePath);
    if (verifyImageBase64.isEmpty())
    {
        result.message = zh(u8"待验证人脸照片读取失败");
        return result;
    }

    QString errorMessage;
    if (!ensureAccessToken(&errorMessage))
    {
        result.message = errorMessage;
        return result;
    }

    const QJsonObject body{
        {QStringLiteral("image"), verifyImageBase64},
        {QStringLiteral("image_type"), QStringLiteral("BASE64")},
        {QStringLiteral("group_id_list"), m_groupId},
        {QStringLiteral("quality_control"), QStringLiteral("NORMAL")},
        {QStringLiteral("liveness_control"), QStringLiteral("NORMAL")},
        {QStringLiteral("max_user_num"), 1}};

    const QJsonObject response = postJson(QString::fromLatin1(kSearchPath), body, &errorMessage);
    if (!errorMessage.isEmpty())
    {
        result.message = errorMessage;
        return result;
    }

    const int errorCode = response.value(QStringLiteral("error_code")).toInt(-1);
    if (errorCode != 0)
    {
        if (isRecoverableSearchError(errorCode))
        {
            result.requestSucceeded = true;
            result.message = zh(u8"未检测到可匹配的人脸");
            return result;
        }

        result.message = buildBaiduError(zh(u8"百度人脸搜索失败"), response);
        return result;
    }

    result.requestSucceeded = true;

    const QJsonArray userList = response.value(QStringLiteral("result")).toObject().value(QStringLiteral("user_list")).toArray();
    if (userList.isEmpty())
    {
        result.message = zh(u8"未找到匹配账号");
        return result;
    }

    const QJsonObject matchedUser = userList.first().toObject();
    result.score = matchedUser.value(QStringLiteral("score")).toDouble(-1.0);
    result.matchedUserId = matchedUser.value(QStringLiteral("user_id")).toString();

    if (result.score >= m_matchThreshold && !result.matchedUserId.isEmpty())
    {
        result.matched = true;
        return result;
    }

    result.message = zh(u8"未找到满足阈值的匹配账号");
    return result;
}

FaceComparisonService::FaceOperationResult FaceComparisonService::upsertUserFace(const QString &userId,
                                                                                  const QString &faceImagePath)
{
    FaceOperationResult result;

    const QString trimmedUserId = userId.trimmed();
    if (trimmedUserId.isEmpty())
    {
        result.message = zh(u8"用户标识不能为空");
        return result;
    }

    const QString imageBase64 = encodeImageBase64(faceImagePath);
    if (imageBase64.isEmpty())
    {
        result.message = zh(u8"参考人脸照片读取失败");
        return result;
    }

    QString errorMessage;
    if (!ensureAccessToken(&errorMessage))
    {
        result.message = errorMessage;
        return result;
    }

    const QJsonObject body{
        {QStringLiteral("image"), imageBase64},
        {QStringLiteral("image_type"), QStringLiteral("BASE64")},
        {QStringLiteral("group_id"), m_groupId},
        {QStringLiteral("user_id"), trimmedUserId},
        {QStringLiteral("user_info"), trimmedUserId},
        {QStringLiteral("quality_control"), QStringLiteral("NORMAL")},
        {QStringLiteral("liveness_control"), QStringLiteral("NORMAL")},
        {QStringLiteral("action_type"), QStringLiteral("REPLACE")}};

    const QJsonObject response = postJson(QString::fromLatin1(kAddUserPath), body, &errorMessage);
    if (!errorMessage.isEmpty())
    {
        result.message = errorMessage;
        return result;
    }

    const int errorCode = response.value(QStringLiteral("error_code")).toInt(-1);
    if (errorCode != 0)
    {
        result.message = buildBaiduError(zh(u8"百度人脸入库失败"), response);
        return result;
    }

    result.success = true;
    return result;
}

bool FaceComparisonService::ensureAccessToken(QString *errorMessage)
{
    if (m_apiKey.isEmpty() || m_secretKey.isEmpty())
    {
        *errorMessage = QStringLiteral("BAIDU_FACE_API_KEY or BAIDU_FACE_SECRET_KEY is not configured");
        return false;
    }

    if (!m_accessToken.isEmpty() && QDateTime::currentDateTimeUtc() < m_accessTokenExpireAt)
    {
        return true;
    }

    QUrl url(QString::fromLatin1(kTokenUrl));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("grant_type"), QStringLiteral("client_credentials"));
    query.addQueryItem(QStringLiteral("client_id"), m_apiKey);
    query.addQueryItem(QStringLiteral("client_secret"), m_secretKey);
    url.setQuery(query);

    const QJsonObject response = getJson(url, errorMessage);
    if (!errorMessage->isEmpty())
    {
        return false;
    }

    const QString accessToken = response.value(QStringLiteral("access_token")).toString();
    const int expiresIn = response.value(QStringLiteral("expires_in")).toInt();
    if (accessToken.isEmpty())
    {
        *errorMessage = zh(u8"获取百度 access_token 失败");
        qWarning() << "Baidu token response missing access_token:" << response;
        return false;
    }

    m_accessToken = accessToken;
    m_accessTokenExpireAt = QDateTime::currentDateTimeUtc().addSecs(qMax(0, expiresIn - 300));
    return true;
}

QJsonObject FaceComparisonService::getJson(const QUrl &url, QString *errorMessage)
{
    QNetworkRequest request(url);
    QNetworkReply *reply = m_networkManager->get(request);

    QEventLoop loop;
    QTimer timer;
    bool timedOut = false;
    timer.setSingleShot(true);

    connect(&timer, &QTimer::timeout, &loop, [&]() {
        timedOut = true;
        if (reply)
        {
            reply->abort();
        }
    });
    connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);

    timer.start(kNetworkTimeoutMs);
    loop.exec();
    timer.stop();

    const QByteArray responseBytes = reply->readAll();
    const QString responseText = QString::fromUtf8(responseBytes);

    if (timedOut)
    {
        *errorMessage = zh(u8"百度服务请求超时");
        qWarning() << "Baidu GET timeout:" << url;
        reply->deleteLater();
        return {};
    }

    if (reply->error() != QNetworkReply::NoError)
    {
        *errorMessage = QStringLiteral("%1：%2").arg(zh(u8"百度服务请求失败"), reply->errorString());
        qWarning() << "Baidu GET error:" << reply->errorString() << responseText;
        reply->deleteLater();
        return {};
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(responseBytes, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
    {
        *errorMessage = zh(u8"百度服务响应解析失败");
        qWarning() << "Baidu GET parse error:" << parseError.errorString() << responseText;
        reply->deleteLater();
        return {};
    }

    reply->deleteLater();
    return document.object();
}

QJsonObject FaceComparisonService::postJson(const QString &endpointPath, const QJsonObject &body, QString *errorMessage)
{
    QUrl url(QString::fromLatin1(kApiHost) + endpointPath);
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("access_token"), m_accessToken);
    url.setQuery(query);

    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::ContentTypeHeader, QStringLiteral("application/json"));

    QNetworkReply *reply = m_networkManager->post(request, QJsonDocument(body).toJson(QJsonDocument::Compact));

    QEventLoop loop;
    QTimer timer;
    bool timedOut = false;
    timer.setSingleShot(true);

    connect(&timer, &QTimer::timeout, &loop, [&]() {
        timedOut = true;
        if (reply)
        {
            reply->abort();
        }
    });
    connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);

    timer.start(kNetworkTimeoutMs);
    loop.exec();
    timer.stop();

    const QByteArray responseBytes = reply->readAll();
    const QString responseText = QString::fromUtf8(responseBytes);

    if (timedOut)
    {
        *errorMessage = zh(u8"百度服务请求超时");
        qWarning() << "Baidu POST timeout:" << endpointPath;
        reply->deleteLater();
        return {};
    }

    if (reply->error() != QNetworkReply::NoError)
    {
        *errorMessage = QStringLiteral("%1：%2").arg(zh(u8"百度服务请求失败"), reply->errorString());
        qWarning() << "Baidu POST error:" << reply->errorString() << responseText;
        reply->deleteLater();
        return {};
    }

    QJsonParseError parseError;
    const QJsonDocument document = QJsonDocument::fromJson(responseBytes, &parseError);
    if (parseError.error != QJsonParseError::NoError || !document.isObject())
    {
        *errorMessage = zh(u8"百度服务响应解析失败");
        qWarning() << "Baidu POST parse error:" << parseError.errorString() << responseText;
        reply->deleteLater();
        return {};
    }

    reply->deleteLater();
    return document.object();
}

QString FaceComparisonService::encodeImageBase64(const QString &filePath) const
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly))
    {
        return QString();
    }

    return QString::fromLatin1(file.readAll().toBase64());
}
