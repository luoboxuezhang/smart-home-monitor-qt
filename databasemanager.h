#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QList>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

class DatabaseManager : public QObject
{
    Q_OBJECT
public:
    static DatabaseManager &instance();

    struct SceneData
    {
        int id;
        QString name;
        QString description;
        bool enabled;
        // Could store icon path, trigger type, etc.
    };

    struct SceneDeviceBinding
    {
        int id;
        int sceneId;
        int deviceId;
        QString deviceName;  // Join from Device table
        QString deviceType;  // Join from Device table
        QString identifier;  // Join from Device table (e.g. LIGHT_LIVING)
        QString targetState; // ON/OFF/OPEN/CLOSE/SET_TEMP/SET_MODE
        QString targetValue; // For temp or mode (e.g. 25 or COOL)
        int delayMs;         // Execution delay
    };

    struct UserFaceProfile
    {
        QString username;
        QString faceImagePath;
    };

    bool openDatabase();
    void closeDatabase();
    bool initTables(); // Create necessary tables if not exist

    // Scene Management
    QList<SceneData> getAllScenes();
    QList<SceneDeviceBinding> getSceneBindings(int sceneId);
    bool addScene(const SceneData &scene, const QList<SceneDeviceBinding> &bindings);
    bool updateScene(const SceneData &scene, const QList<SceneDeviceBinding> &bindings);
    bool deleteScene(int sceneId);
    SceneData getScene(int sceneId);

    // Device Management
    struct DeviceData
    {
        int id;
        QString name;
        QString type;
        QString room; // Added room field
        int status;
        QString params;
        QString deviceId; // Internal ID like light_living
    };
    QList<DeviceData> getAllDevices();
    DeviceData getDeviceById(int id);
    DeviceData getDeviceByDeviceId(const QString &deviceId);
    bool addDevice(const DeviceData &device);
    bool updateDevice(const DeviceData &device);
    bool deleteDevice(int id);
    bool applyDeviceCommandState(int id, const QString &targetState, const QString &targetValue = QString());
    bool applyDeviceCommandStateByDeviceId(const QString &deviceId, const QString &targetState, const QString &targetValue = QString());

    // System Settings
    bool backupDatabase(const QString &destPath);
    bool restoreDatabase(const QString &srcPath);

    // Alarm Management
    struct AlarmData
    {
        int id;
        QString timestamp;
        QString type;
        QString content;
        bool isRead;
    };
    bool addAlarm(const QString &type, const QString &content);
    QList<AlarmData> getAlarms(bool onlyUnread = false);
    bool clearAlarms();
    bool markAlarmRead(int id);

    // Alarm Settings
    struct AlarmSettings
    {
        double tempHighThreshold;
        double humidHighThreshold;
        bool soundEnabled;
    };
    void saveAlarmSettings(const AlarmSettings &settings);
    AlarmSettings getAlarmSettings();

    // Log Management
    struct LogData
    {
        int id;
        QString timestamp;
        QString user;
        QString deviceName;
        QString action;
        QString result;
    };
    bool addLog(const LogData &log);
    QList<LogData> getLogs(const QString &deviceType = "",
                           const QString &startTime = "",
                           const QString &endTime = "",
                           const QString &actionType = "");
    bool clearLogs();

    // Environment Data Management
    struct EnvData
    {
        int id;
        QString timestamp;
        double temperature;
        double humidity;
        double airQuality; // Placeholder if needed
    };
    bool addEnvData(double temp, double humidity);
    QList<EnvData> getEnvData(const QString &startTime = "", const QString &endTime = "");
    bool clearEnvData();

    // User Management
    bool validateUser(const QString &username, const QString &password);
    bool registerUser(const QString &username, const QString &password, const QString &faceImagePath);
    bool updateUserFaceImage(const QString &username, const QString &faceImagePath);
    bool deleteUser(const QString &username);
    bool resetPassword(const QString &username, const QString &newPassword);
    bool userExists(const QString &username);
    QString getUserFaceImagePath(const QString &username);
    QList<UserFaceProfile> getAllUserFaceProfiles();

    void setCurrentUser(const QString &user) { m_currentUser = user; }
    QString currentUser() const { return m_currentUser; }

private:
    explicit DatabaseManager(QObject *parent = nullptr);
    ~DatabaseManager();
    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    bool ensureDefaultDevices();
    bool ensureDefaultScenes();

    QSqlDatabase m_db;
    QString m_currentUser;
};

#endif // DATABASEMANAGER_H
