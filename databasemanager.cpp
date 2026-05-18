#include "databasemanager.h"
#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QStringList>

namespace
{
QString zh(const char *text)
{
    return QString::fromUtf8(text);
}

QMap<QString, QString> parseDeviceParams(const QString &params)
{
    QMap<QString, QString> values;
    const QStringList parts = params.split(';', Qt::SkipEmptyParts);
    for (const QString &part : parts)
    {
        const int splitIndex = part.indexOf('=');
        if (splitIndex <= 0)
        {
            continue;
        }
        values.insert(part.left(splitIndex).trimmed(), part.mid(splitIndex + 1).trimmed());
    }
    return values;
}

QString serializeDeviceParams(const QMap<QString, QString> &values)
{
    QStringList parts;
    for (auto it = values.constBegin(); it != values.constEnd(); ++it)
    {
        parts.append(QString("%1=%2").arg(it.key(), it.value()));
    }
    return parts.join(';');
}

DatabaseManager::DeviceData invalidDevice()
{
    DatabaseManager::DeviceData device;
    device.id = -1;
    device.status = 0;
    return device;
}

bool updateRuntimeStateById(int id, int status, const QString &params)
{
    QSqlQuery query;
    query.prepare("UPDATE devices SET status = ?, params = ? WHERE id = ?");
    query.addBindValue(status);
    query.addBindValue(params);
    query.addBindValue(id);
    return query.exec();
}

bool tableHasColumn(const QString &tableName, const QString &columnName)
{
    QSqlQuery query;
    if (!query.exec(QString("PRAGMA table_info(%1)").arg(tableName)))
    {
        return false;
    }

    while (query.next())
    {
        if (query.value(1).toString().compare(columnName, Qt::CaseInsensitive) == 0)
        {
            return true;
        }
    }

    return false;
}
}

DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent)
{
    // Ensure the database driver is available
    if (QSqlDatabase::isDriverAvailable("QSQLITE"))
    {
        m_db = QSqlDatabase::addDatabase("QSQLITE");
        // Set database name/path
        QString dbPath = QCoreApplication::applicationDirPath() + "/smart_home.db";
        m_db.setDatabaseName(dbPath);
        qDebug() << "Database path:" << dbPath;
    }
    else
    {
        qDebug() << "SQLite driver not available!";
    }
}

DatabaseManager::~DatabaseManager()
{
    closeDatabase();
}

DatabaseManager &DatabaseManager::instance()
{
    static DatabaseManager instance;
    return instance;
}

bool DatabaseManager::openDatabase()
{
    if (m_db.isOpen())
    {
        return true;
    }
    if (m_db.open())
    {
        qDebug() << "Database opened successfully.";
        return initTables();
    }
    else
    {
        qDebug() << "Error opening database:" << m_db.lastError().text();
        return false;
    }
}

void DatabaseManager::closeDatabase()
{
    if (m_db.isOpen())
    {
        m_db.close();
        qDebug() << "Database closed.";
    }
}

bool DatabaseManager::initTables()
{
    QSqlQuery query;
    // Example: Create User table
    bool success = query.exec("CREATE TABLE IF NOT EXISTS users ("
                              "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                              "username TEXT UNIQUE NOT NULL, "
                              "password TEXT NOT NULL, "
                              "face_image_path TEXT)");
    if (!success)
    {
        qDebug() << "Failed to create users table:" << query.lastError().text();
        return false;
    }
    if (!tableHasColumn("users", "face_image_path"))
    {
        if (!query.exec("ALTER TABLE users ADD COLUMN face_image_path TEXT"))
        {
            qDebug() << "Failed to add face_image_path column:" << query.lastError().text();
            return false;
        }
    }

    // Create Device table
    success = query.exec("CREATE TABLE IF NOT EXISTS devices ("
                         "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                         "name TEXT NOT NULL, "
                         "type TEXT NOT NULL, "
                         "room TEXT, "
                         "device_id TEXT UNIQUE, "
                         "status INTEGER DEFAULT 0, "
                         "params TEXT)");
    if (!success)
    {
        qDebug() << "Failed to create devices table:" << query.lastError().text();
        return false;
    }

    // Try to add columns if they don't exist (for existing DBs)
    if (!tableHasColumn("devices", "room"))
    {
        query.exec("ALTER TABLE devices ADD COLUMN room TEXT");
    }
    if (!tableHasColumn("devices", "device_id"))
    {
        query.exec("ALTER TABLE devices ADD COLUMN device_id TEXT");
    }

    // Create History/Log table
    success = query.exec("CREATE TABLE IF NOT EXISTS logs ("
                         "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                         "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP, "
                         "user TEXT, "
                         "device_name TEXT, "
                         "action TEXT, "
                         "result TEXT)");
    if (!success)
    {
        qDebug() << "Failed to create logs table:" << query.lastError().text();
        return false;
    }

    // Create Scene table
    success = query.exec("CREATE TABLE IF NOT EXISTS scenes ("
                         "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                         "name TEXT NOT NULL, "
                         "description TEXT, "
                         "enabled INTEGER DEFAULT 1)");
    if (!success)
    {
        qDebug() << "Failed to create scenes table:" << query.lastError().text();
        return false;
    }

    // Create Scene-Device Binding table
    success = query.exec("CREATE TABLE IF NOT EXISTS scene_bindings ("
                         "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                         "scene_id INTEGER NOT NULL, "
                         "device_id INTEGER NOT NULL, "
                         "target_state TEXT, "
                         "target_value TEXT, "
                         "delay_ms INTEGER DEFAULT 0, "
                         "FOREIGN KEY(scene_id) REFERENCES scenes(id) ON DELETE CASCADE, "
                         "FOREIGN KEY(device_id) REFERENCES devices(id) ON DELETE CASCADE)");
    if (!success)
    {
        qDebug() << "Failed to create scene_bindings table:" << query.lastError().text();
        return false;
    }

    // Create Environment Data table
    success = query.exec("CREATE TABLE IF NOT EXISTS env_data ("
                         "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                         "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP, "
                         "temperature REAL, "
                         "humidity REAL, "
                         "air_quality REAL DEFAULT 0)");
    if (!success)
    {
        qDebug() << "Failed to create env_data table:" << query.lastError().text();
        return false;
    }

    // Create Alarms table
    success = query.exec("CREATE TABLE IF NOT EXISTS alarms ("
                         "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                         "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP, "
                         "type TEXT, "
                         "content TEXT, "
                         "is_read INTEGER DEFAULT 0)");
    if (!success)
    {
        qDebug() << "Failed to create alarms table:" << query.lastError().text();
        return false;
    }

    // Create Alarm Settings table (Single row)
    success = query.exec("CREATE TABLE IF NOT EXISTS alarm_settings ("
                         "id INTEGER PRIMARY KEY, "
                         "temp_high REAL DEFAULT 30.0, "
                         "humid_high REAL DEFAULT 80.0, "
                         "sound_enabled INTEGER DEFAULT 1)");
    if (!success)
    {
        qDebug() << "Failed to create alarm_settings table:" << query.lastError().text();
        return false;
    }

    // Ensure default settings exist
    query.exec("INSERT OR IGNORE INTO alarm_settings (id, temp_high, humid_high, sound_enabled) VALUES (1, 30.0, 80.0, 1)");

    if (!ensureDefaultDevices())
    {
        qDebug() << "Failed to ensure default devices.";
        return false;
    }

    if (!ensureDefaultScenes())
    {
        qDebug() << "Failed to ensure default scenes.";
        return false;
    }

    return true;
}

bool DatabaseManager::ensureDefaultDevices()
{
    if (!m_db.isOpen())
        return false;

    QSqlQuery countQuery;
    if (!countQuery.exec("SELECT COUNT(*) FROM devices"))
    {
        qDebug() << "Failed to count devices:" << countQuery.lastError().text();
        return false;
    }

    if (countQuery.next() && countQuery.value(0).toInt() > 0)
    {
        return true;
    }

    QList<DeviceData> defaultDevices;

    auto addDefaultDevice = [&](const QString &name, const QString &type, const QString &room, const QString &deviceId, int status = 0) {
        DeviceData device;
        device.id = -1;
        device.name = name;
        device.type = type;
        device.room = room;
        device.status = status;
        device.params.clear();
        device.deviceId = deviceId;
        defaultDevices.append(device);
    };

    addDefaultDevice(zh(u8"客厅主灯"), QStringLiteral("LIGHT"), zh(u8"客厅"), QStringLiteral("light_living"));
    addDefaultDevice(zh(u8"客厅空调"), QStringLiteral("AC"), zh(u8"客厅"), QStringLiteral("ac_living"));
    addDefaultDevice(zh(u8"客厅窗帘"), QStringLiteral("CURTAIN"), zh(u8"客厅"), QStringLiteral("curtain_living"));
    addDefaultDevice(zh(u8"卧室顶灯"), QStringLiteral("LIGHT"), zh(u8"卧室"), QStringLiteral("light_bedroom"));
    addDefaultDevice(zh(u8"卧室空调"), QStringLiteral("AC"), zh(u8"卧室"), QStringLiteral("ac_bedroom"));
    addDefaultDevice(zh(u8"卧室窗帘"), QStringLiteral("CURTAIN"), zh(u8"卧室"), QStringLiteral("curtain_bedroom"));
    addDefaultDevice(zh(u8"厨房顶灯"), QStringLiteral("LIGHT"), zh(u8"厨房"), QStringLiteral("light_kitchen"));
    addDefaultDevice(zh(u8"排气扇"), QStringLiteral("FAN"), zh(u8"厨房"), QStringLiteral("fan_kitchen"));
    addDefaultDevice(zh(u8"卫生间灯"), QStringLiteral("LIGHT"), zh(u8"卫生间"), QStringLiteral("light_restroom"));
    addDefaultDevice(zh(u8"餐厅吊灯"), QStringLiteral("LIGHT"), zh(u8"餐厅"), QStringLiteral("light_dining"));

    if (!m_db.transaction())
    {
        qDebug() << "Failed to start device seed transaction:" << m_db.lastError().text();
        return false;
    }

    for (const auto &device : defaultDevices)
    {
        QSqlQuery insertQuery;
        insertQuery.prepare("INSERT INTO devices (name, type, room, device_id, status, params) VALUES (?, ?, ?, ?, ?, ?)");
        insertQuery.addBindValue(device.name);
        insertQuery.addBindValue(device.type);
        insertQuery.addBindValue(device.room);
        insertQuery.addBindValue(device.deviceId);
        insertQuery.addBindValue(device.status);
        insertQuery.addBindValue(device.params);

        if (!insertQuery.exec())
        {
            qDebug() << "Failed to seed default device:" << device.deviceId << insertQuery.lastError().text();
            m_db.rollback();
            return false;
        }
    }

    return m_db.commit();
}

bool DatabaseManager::ensureDefaultScenes()
{
    if (!m_db.isOpen())
        return false;

    struct SceneBindingSeed
    {
        QString deviceId;
        QString targetState;
        QString targetValue;
    };

    struct SceneSeed
    {
        QString name;
        QString description;
        QList<SceneBindingSeed> bindings;
    };

    const QList<SceneSeed> defaultScenes = {
        {zh(u8"睡眠模式"),
         zh(u8"关闭公共区域设备，保留卧室舒适温度与柔和灯光"),
         {{QStringLiteral("light_living"), QStringLiteral("OFF"), QString()},
          {QStringLiteral("ac_living"), QStringLiteral("OFF"), QString()},
          {QStringLiteral("curtain_living"), QStringLiteral("POSITION"), QStringLiteral("0")},
          {QStringLiteral("light_bedroom"), QStringLiteral("ON"), QString()},
          {QStringLiteral("light_bedroom"), QStringLiteral("BRI"), QStringLiteral("20")},
          {QStringLiteral("light_bedroom"), QStringLiteral("COLOR"), QStringLiteral("WARM")},
          {QStringLiteral("ac_bedroom"), QStringLiteral("ON"), QString()},
          {QStringLiteral("ac_bedroom"), QStringLiteral("TEMP"), QStringLiteral("24")},
          {QStringLiteral("ac_bedroom"), QStringLiteral("MODE"), QStringLiteral("COOL")},
          {QStringLiteral("ac_bedroom"), QStringLiteral("FAN"), QStringLiteral("LOW")},
          {QStringLiteral("curtain_bedroom"), QStringLiteral("POSITION"), QStringLiteral("0")}}},
        {zh(u8"离家模式"),
         zh(u8"关闭灯光空调并拉上窗帘，减少无人状态下的能耗"),
         {{QStringLiteral("light_living"), QStringLiteral("OFF"), QString()},
          {QStringLiteral("ac_living"), QStringLiteral("OFF"), QString()},
          {QStringLiteral("curtain_living"), QStringLiteral("POSITION"), QStringLiteral("0")},
          {QStringLiteral("light_bedroom"), QStringLiteral("OFF"), QString()},
          {QStringLiteral("ac_bedroom"), QStringLiteral("OFF"), QString()},
          {QStringLiteral("curtain_bedroom"), QStringLiteral("POSITION"), QStringLiteral("0")},
          {QStringLiteral("light_kitchen"), QStringLiteral("OFF"), QString()},
          {QStringLiteral("fan_kitchen"), QStringLiteral("OFF"), QString()},
          {QStringLiteral("light_restroom"), QStringLiteral("OFF"), QString()},
          {QStringLiteral("light_dining"), QStringLiteral("OFF"), QString()}}},
        {zh(u8"回家模式"),
         zh(u8"打开客厅灯光与空调并拉开窗帘，快速营造舒适到家环境"),
         {{QStringLiteral("light_living"), QStringLiteral("ON"), QString()},
          {QStringLiteral("light_living"), QStringLiteral("BRI"), QStringLiteral("80")},
          {QStringLiteral("light_living"), QStringLiteral("COLOR"), QStringLiteral("WARM")},
          {QStringLiteral("ac_living"), QStringLiteral("ON"), QString()},
          {QStringLiteral("ac_living"), QStringLiteral("TEMP"), QStringLiteral("26")},
          {QStringLiteral("ac_living"), QStringLiteral("MODE"), QStringLiteral("COOL")},
          {QStringLiteral("ac_living"), QStringLiteral("FAN"), QStringLiteral("AUTO")},
          {QStringLiteral("curtain_living"), QStringLiteral("POSITION"), QStringLiteral("100")},
          {QStringLiteral("light_dining"), QStringLiteral("ON"), QString()},
          {QStringLiteral("light_dining"), QStringLiteral("BRI"), QStringLiteral("70")},
          {QStringLiteral("light_dining"), QStringLiteral("COLOR"), QStringLiteral("NATURAL")}}}};

    for (const auto &sceneSeed : defaultScenes)
    {
        QSqlQuery sceneQuery;
        sceneQuery.prepare("SELECT id FROM scenes WHERE name = ? LIMIT 1");
        sceneQuery.addBindValue(sceneSeed.name);
        if (!sceneQuery.exec())
        {
            qDebug() << "Failed to query default scene:" << sceneSeed.name << sceneQuery.lastError().text();
            return false;
        }

        if (sceneQuery.next())
        {
            continue;
        }

        SceneData scene;
        scene.id = -1;
        scene.name = sceneSeed.name;
        scene.description = sceneSeed.description;
        scene.enabled = true;

        QList<SceneDeviceBinding> bindings;
        for (const auto &bindingSeed : sceneSeed.bindings)
        {
            const DeviceData device = getDeviceByDeviceId(bindingSeed.deviceId);
            if (device.id == -1)
            {
                qWarning() << "Skip default scene binding because device is missing:" << sceneSeed.name << bindingSeed.deviceId;
                continue;
            }

            SceneDeviceBinding binding;
            binding.id = -1;
            binding.sceneId = -1;
            binding.deviceId = device.id;
            binding.deviceName = device.name;
            binding.deviceType = device.type;
            binding.identifier = device.deviceId;
            binding.targetState = bindingSeed.targetState;
            binding.targetValue = bindingSeed.targetValue;
            binding.delayMs = 0;
            bindings.append(binding);
        }

        if (bindings.isEmpty())
        {
            qWarning() << "Skip seeding default scene because no bindings were created:" << sceneSeed.name;
            continue;
        }

        if (!addScene(scene, bindings))
        {
            qDebug() << "Failed to seed default scene:" << sceneSeed.name;
            return false;
        }
    }

    return true;
}

QList<DatabaseManager::SceneData> DatabaseManager::getAllScenes()
{
    QList<SceneData> list;
    if (!m_db.isOpen())
        return list;

    QSqlQuery query("SELECT id, name, description, enabled FROM scenes ORDER BY id DESC");
    while (query.next())
    {
        SceneData d;
        d.id = query.value(0).toInt();
        d.name = query.value(1).toString();
        d.description = query.value(2).toString();
        d.enabled = query.value(3).toBool();
        list.append(d);
    }
    return list;
}

QList<DatabaseManager::DeviceData> DatabaseManager::getAllDevices()
{
    QList<DeviceData> list;
    if (!m_db.isOpen())
        return list;

    QSqlQuery query("SELECT id, name, type, room, device_id, status, params FROM devices");
    while (query.next())
    {
        DeviceData d;
        d.id = query.value(0).toInt();
        d.name = query.value(1).toString();
        d.type = query.value(2).toString();
        d.room = query.value(3).toString();
        d.deviceId = query.value(4).toString();
        d.status = query.value(5).toInt();
        d.params = query.value(6).toString();
        list.append(d);
    }
    return list;
}

DatabaseManager::DeviceData DatabaseManager::getDeviceById(int id)
{
    DeviceData device = invalidDevice();
    if (!m_db.isOpen())
        return device;

    QSqlQuery query;
    query.prepare("SELECT id, name, type, room, device_id, status, params FROM devices WHERE id = ?");
    query.addBindValue(id);
    if (query.exec() && query.next())
    {
        device.id = query.value(0).toInt();
        device.name = query.value(1).toString();
        device.type = query.value(2).toString();
        device.room = query.value(3).toString();
        device.deviceId = query.value(4).toString();
        device.status = query.value(5).toInt();
        device.params = query.value(6).toString();
    }
    return device;
}

DatabaseManager::DeviceData DatabaseManager::getDeviceByDeviceId(const QString &deviceId)
{
    DeviceData device = invalidDevice();
    if (!m_db.isOpen())
        return device;

    QSqlQuery query;
    query.prepare("SELECT id, name, type, room, device_id, status, params FROM devices WHERE device_id = ?");
    query.addBindValue(deviceId);
    if (query.exec() && query.next())
    {
        device.id = query.value(0).toInt();
        device.name = query.value(1).toString();
        device.type = query.value(2).toString();
        device.room = query.value(3).toString();
        device.deviceId = query.value(4).toString();
        device.status = query.value(5).toInt();
        device.params = query.value(6).toString();
    }
    return device;
}

bool DatabaseManager::addDevice(const DeviceData &device)
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery query;
    query.prepare("INSERT INTO devices (name, type, room, device_id, params) VALUES (?, ?, ?, ?, ?)");
    query.addBindValue(device.name);
    query.addBindValue(device.type);
    query.addBindValue(device.room);
    query.addBindValue(device.deviceId);
    query.addBindValue(device.params);
    return query.exec();
}

bool DatabaseManager::updateDevice(const DeviceData &device)
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery query;
    query.prepare("UPDATE devices SET name=?, type=?, room=?, device_id=?, params=? WHERE id=?");
    query.addBindValue(device.name);
    query.addBindValue(device.type);
    query.addBindValue(device.room);
    query.addBindValue(device.deviceId);
    query.addBindValue(device.params);
    query.addBindValue(device.id);
    return query.exec();
}

bool DatabaseManager::deleteDevice(int id)
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery query;
    query.prepare("DELETE FROM devices WHERE id=?");
    query.addBindValue(id);
    return query.exec();
}

bool DatabaseManager::applyDeviceCommandState(int id, const QString &targetState, const QString &targetValue)
{
    if (!m_db.isOpen())
        return false;

    const DeviceData device = getDeviceById(id);
    if (device.id == -1)
        return false;

    QMap<QString, QString> params = parseDeviceParams(device.params);
    int status = device.status;

    if (targetState == "ON")
    {
        status = 1;
        params["power"] = "ON";
    }
    else if (targetState == "OFF")
    {
        status = 0;
        params["power"] = "OFF";
    }
    else if (targetState == "POSITION")
    {
        status = targetValue.toInt();
        params["position"] = targetValue;
    }
    else if (targetState == "OPEN" || targetState == "CLOSE")
    {
        status = (targetState == "OPEN") ? 100 : 0;
        params["position"] = QString::number(status);
    }
    else if (targetState == "TEMP")
    {
        status = 1;
        params["power"] = "ON";
        params["temp"] = targetValue;
    }
    else if (targetState == "MODE")
    {
        status = 1;
        params["power"] = "ON";
        params["mode"] = targetValue;
    }
    else if (targetState == "FAN")
    {
        status = 1;
        params["power"] = "ON";
        params["fan"] = targetValue;
    }
    else if (targetState == "BRI")
    {
        status = 1;
        params["power"] = "ON";
        params["brightness"] = targetValue;
    }
    else if (targetState == "COLOR")
    {
        status = 1;
        params["power"] = "ON";
        params["color"] = targetValue;
    }
    else
    {
        return false;
    }

    return updateRuntimeStateById(device.id, status, serializeDeviceParams(params));
}

bool DatabaseManager::applyDeviceCommandStateByDeviceId(const QString &deviceId, const QString &targetState, const QString &targetValue)
{
    if (!m_db.isOpen())
        return false;

    const DeviceData device = getDeviceByDeviceId(deviceId);
    if (device.id == -1)
        return false;

    return applyDeviceCommandState(device.id, targetState, targetValue);
}

bool DatabaseManager::backupDatabase(const QString &destPath)
{
    if (!m_db.isOpen())
        return false;
    // SQLite backup API is one way, or just copy file.
    // Since we are using QSqlDatabase, we should close it before copying to be safe, or use SQLite online backup API.
    // For simplicity in this project, we can just copy the file if it's SQLite.
    QString dbPath = m_db.databaseName();
    if (QFile::copy(dbPath, destPath))
    {
        return true;
    }
    else
    {
        // If file exists, try to remove it first
        if (QFile::exists(destPath))
        {
            QFile::remove(destPath);
            return QFile::copy(dbPath, destPath);
        }
        return false;
    }
}

bool DatabaseManager::restoreDatabase(const QString &srcPath)
{
    if (!QFile::exists(srcPath))
        return false;

    QString dbPath = m_db.databaseName();
    closeDatabase(); // Close connection first

    if (QFile::exists(dbPath))
    {
        QFile::remove(dbPath);
    }

    bool success = QFile::copy(srcPath, dbPath);

    openDatabase(); // Reopen
    return success;
}

bool DatabaseManager::addAlarm(const QString &type, const QString &content)
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery query;
    query.prepare("INSERT INTO alarms (type, content) VALUES (?, ?)");
    query.addBindValue(type);
    query.addBindValue(content);
    return query.exec();
}

QList<DatabaseManager::AlarmData> DatabaseManager::getAlarms(bool onlyUnread)
{
    QList<AlarmData> list;
    if (!m_db.isOpen())
        return list;

    QString sql = "SELECT id, timestamp, type, content, is_read FROM alarms";
    if (onlyUnread)
    {
        sql += " WHERE is_read = 0";
    }
    sql += " ORDER BY timestamp DESC";

    QSqlQuery query(sql);
    while (query.next())
    {
        AlarmData d;
        d.id = query.value(0).toInt();
        d.timestamp = query.value(1).toDateTime().toString("yyyy-MM-dd HH:mm:ss");
        d.type = query.value(2).toString();
        d.content = query.value(3).toString();
        d.isRead = query.value(4).toBool();
        list.append(d);
    }
    return list;
}

bool DatabaseManager::clearAlarms()
{
    if (!m_db.isOpen())
        return false;
    return QSqlQuery().exec("DELETE FROM alarms");
}

bool DatabaseManager::markAlarmRead(int id)
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery query;
    query.prepare("UPDATE alarms SET is_read=1 WHERE id=?");
    query.addBindValue(id);
    return query.exec();
}

void DatabaseManager::saveAlarmSettings(const AlarmSettings &settings)
{
    if (!m_db.isOpen())
        return;
    QSqlQuery query;
    query.prepare("UPDATE alarm_settings SET temp_high=?, humid_high=?, sound_enabled=? WHERE id=1");
    query.addBindValue(settings.tempHighThreshold);
    query.addBindValue(settings.humidHighThreshold);
    query.addBindValue(settings.soundEnabled ? 1 : 0);
    query.exec();
}

DatabaseManager::AlarmSettings DatabaseManager::getAlarmSettings()
{
    AlarmSettings s = {30.0, 80.0, true}; // Defaults
    if (!m_db.isOpen())
        return s;

    QSqlQuery query("SELECT temp_high, humid_high, sound_enabled FROM alarm_settings WHERE id=1");
    if (query.next())
    {
        s.tempHighThreshold = query.value(0).toDouble();
        s.humidHighThreshold = query.value(1).toDouble();
        s.soundEnabled = query.value(2).toBool();
    }
    return s;
}

bool DatabaseManager::addLog(const LogData &log)
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery query;
    query.prepare("INSERT INTO logs (user, device_name, action, result) VALUES (?, ?, ?, ?)");
    query.addBindValue(log.user);
    query.addBindValue(log.deviceName);
    query.addBindValue(log.action);
    query.addBindValue(log.result);
    return query.exec();
}

QList<DatabaseManager::LogData> DatabaseManager::getLogs(const QString &deviceType, const QString &startTime, const QString &endTime, const QString &actionType)
{
    QList<LogData> list;
    if (!m_db.isOpen())
        return list;

    QString sql = "SELECT id, timestamp, user, device_name, action, result FROM logs WHERE 1=1";

    // Note: To filter by device type, we might need a join or store type in logs.
    // For now, assuming device_name contains type or we filter by device name if deviceType provided.
    // Or let's assume deviceType is passed as empty if not filtering.

    if (!startTime.isEmpty())
        sql += QString(" AND timestamp >= '%1'").arg(startTime);
    if (!endTime.isEmpty())
        sql += QString(" AND timestamp <= '%1'").arg(endTime);
    if (!actionType.isEmpty())
        sql += QString(" AND action LIKE '%%1%'").arg(actionType);
    if (!deviceType.isEmpty())
        sql += QString(" AND device_name LIKE '%%1%'").arg(deviceType); // Assuming filtering by device name/type string

    sql += " ORDER BY timestamp DESC";

    QSqlQuery query(sql);
    while (query.next())
    {
        LogData d;
        d.id = query.value(0).toInt();
        d.timestamp = query.value(1).toDateTime().toString("yyyy-MM-dd HH:mm:ss");
        d.user = query.value(2).toString();
        d.deviceName = query.value(3).toString();
        d.action = query.value(4).toString();
        d.result = query.value(5).toString();
        list.append(d);
    }
    return list;
}

bool DatabaseManager::clearLogs()
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery query;
    return query.exec("DELETE FROM logs");
}

bool DatabaseManager::addEnvData(double temp, double humidity)
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery query;
    query.prepare("INSERT INTO env_data (temperature, humidity) VALUES (?, ?)");
    query.addBindValue(temp);
    query.addBindValue(humidity);
    return query.exec();
}

QList<DatabaseManager::EnvData> DatabaseManager::getEnvData(const QString &startTime, const QString &endTime)
{
    QList<EnvData> list;
    if (!m_db.isOpen())
        return list;

    QString sql = "SELECT id, timestamp, temperature, humidity FROM env_data WHERE 1=1";
    if (!startTime.isEmpty())
        sql += QString(" AND timestamp >= '%1'").arg(startTime);
    if (!endTime.isEmpty())
        sql += QString(" AND timestamp <= '%1'").arg(endTime);
    sql += " ORDER BY timestamp ASC"; // ASC for charting

    QSqlQuery query(sql);
    while (query.next())
    {
        EnvData d;
        d.id = query.value(0).toInt();
        d.timestamp = query.value(1).toDateTime().toString("yyyy-MM-dd HH:mm:ss");
        d.temperature = query.value(2).toDouble();
        d.humidity = query.value(3).toDouble();
        list.append(d);
    }
    return list;
}

bool DatabaseManager::clearEnvData()
{
    if (!m_db.isOpen())
        return false;
    QSqlQuery query;
    return query.exec("DELETE FROM env_data");
}

QList<DatabaseManager::SceneDeviceBinding> DatabaseManager::getSceneBindings(int sceneId)
{
    QList<SceneDeviceBinding> list;
    if (!m_db.isOpen())
        return list;

    QSqlQuery query;
    query.prepare("SELECT sb.id, sb.scene_id, sb.device_id, d.name, d.type, d.device_id, "
                  "sb.target_state, sb.target_value, sb.delay_ms "
                  "FROM scene_bindings sb "
                  "JOIN devices d ON sb.device_id = d.id "
                  "WHERE sb.scene_id = ?");
    query.addBindValue(sceneId);

    if (query.exec())
    {
        while (query.next())
        {
            SceneDeviceBinding b;
            b.id = query.value(0).toInt();
            b.sceneId = query.value(1).toInt();
            b.deviceId = query.value(2).toInt();
            b.deviceName = query.value(3).toString();
            b.deviceType = query.value(4).toString();
            // Assuming params stores identifier or just use name as identifier
            // For robust system, 'identifier' should be a column in devices table.
            // Here we just use a placeholder or parse params if needed.
            b.identifier = query.value(5).toString();

            b.targetState = query.value(6).toString();
            b.targetValue = query.value(7).toString();
            b.delayMs = query.value(8).toInt();
            list.append(b);
        }
    }
    else
    {
        qDebug() << "getSceneBindings error:" << query.lastError().text();
    }
    return list;
}

bool DatabaseManager::addScene(const SceneData &scene, const QList<SceneDeviceBinding> &bindings)
{
    if (!m_db.isOpen())
        return false;

    m_db.transaction();

    QSqlQuery query;
    query.prepare("INSERT INTO scenes (name, description, enabled) VALUES (?, ?, ?)");
    query.addBindValue(scene.name);
    query.addBindValue(scene.description);
    query.addBindValue(scene.enabled ? 1 : 0);

    if (!query.exec())
    {
        qDebug() << "Add scene failed:" << query.lastError().text();
        m_db.rollback();
        return false;
    }

    int newSceneId = query.lastInsertId().toInt();

    for (const auto &b : bindings)
    {
        QSqlQuery bindQuery;
        bindQuery.prepare("INSERT INTO scene_bindings (scene_id, device_id, target_state, target_value, delay_ms) "
                          "VALUES (?, ?, ?, ?, ?)");
        bindQuery.addBindValue(newSceneId);
        bindQuery.addBindValue(b.deviceId);
        bindQuery.addBindValue(b.targetState);
        bindQuery.addBindValue(b.targetValue);
        bindQuery.addBindValue(b.delayMs);

        if (!bindQuery.exec())
        {
            qDebug() << "Add binding failed:" << bindQuery.lastError().text();
            m_db.rollback();
            return false;
        }
    }

    return m_db.commit();
}

bool DatabaseManager::updateScene(const SceneData &scene, const QList<SceneDeviceBinding> &bindings)
{
    if (!m_db.isOpen())
        return false;

    m_db.transaction();

    // Update Scene Info
    QSqlQuery query;
    query.prepare("UPDATE scenes SET name=?, description=?, enabled=? WHERE id=?");
    query.addBindValue(scene.name);
    query.addBindValue(scene.description);
    query.addBindValue(scene.enabled ? 1 : 0);
    query.addBindValue(scene.id);

    if (!query.exec())
    {
        qDebug() << "Update scene failed:" << query.lastError().text();
        m_db.rollback();
        return false;
    }

    // Delete old bindings
    QSqlQuery delQuery;
    delQuery.prepare("DELETE FROM scene_bindings WHERE scene_id=?");
    delQuery.addBindValue(scene.id);
    if (!delQuery.exec())
    {
        qDebug() << "Delete old bindings failed:" << delQuery.lastError().text();
        m_db.rollback();
        return false;
    }

    // Insert new bindings
    for (const auto &b : bindings)
    {
        QSqlQuery bindQuery;
        bindQuery.prepare("INSERT INTO scene_bindings (scene_id, device_id, target_state, target_value, delay_ms) "
                          "VALUES (?, ?, ?, ?, ?)");
        bindQuery.addBindValue(scene.id);
        bindQuery.addBindValue(b.deviceId);
        bindQuery.addBindValue(b.targetState);
        bindQuery.addBindValue(b.targetValue);
        bindQuery.addBindValue(b.delayMs);

        if (!bindQuery.exec())
        {
            qDebug() << "Insert new binding failed:" << bindQuery.lastError().text();
            m_db.rollback();
            return false;
        }
    }

    return m_db.commit();
}

bool DatabaseManager::deleteScene(int sceneId)
{
    if (!m_db.isOpen())
        return false;

    // Bindings are deleted via CASCADE or manually
    // Since we used ON DELETE CASCADE in CREATE TABLE, deleting scene is enough.
    // However, if CASCADE isn't supported/enabled, manual delete is safer.

    QSqlQuery query;
    query.prepare("DELETE FROM scenes WHERE id = ?");
    query.addBindValue(sceneId);

    return query.exec();
}

DatabaseManager::SceneData DatabaseManager::getScene(int sceneId)
{
    SceneData d;
    d.id = -1;
    if (!m_db.isOpen())
        return d;

    QSqlQuery query;
    query.prepare("SELECT id, name, description, enabled FROM scenes WHERE id = ?");
    query.addBindValue(sceneId);

    if (query.exec() && query.next())
    {
        d.id = query.value(0).toInt();
        d.name = query.value(1).toString();
        d.description = query.value(2).toString();
        d.enabled = query.value(3).toBool();
    }
    return d;
}

bool DatabaseManager::validateUser(const QString &username, const QString &password)
{
    if (!m_db.isOpen())
        return false;

    QSqlQuery query;
    query.prepare("SELECT password FROM users WHERE username = ?");
    query.addBindValue(username);

    if (query.exec() && query.next())
    {
        QString storedPassword = query.value(0).toString();
        // 这里可以添加密码加密验证，现在暂时使用明文比较
        return storedPassword == password;
    }
    return false;
}

bool DatabaseManager::registerUser(const QString &username, const QString &password, const QString &faceImagePath)
{
    if (!m_db.isOpen())
        return false;

    // 检查用户是否已存在
    if (userExists(username))
        return false;

    if (faceImagePath.isEmpty() || !QFileInfo::exists(faceImagePath))
        return false;

    const QString faceDirPath = QCoreApplication::applicationDirPath() + "/face_data";
    QDir faceDir(faceDirPath);
    if (!faceDir.exists() && !faceDir.mkpath("."))
        return false;

    const QString suffix = QFileInfo(faceImagePath).suffix().toLower();
    const QString targetPath = faceDir.filePath(username + "." + (suffix.isEmpty() ? QStringLiteral("jpg") : suffix));

    if (QFile::exists(targetPath) && !QFile::remove(targetPath))
        return false;

    if (!QFile::copy(faceImagePath, targetPath))
        return false;

    QSqlQuery query;
    query.prepare("INSERT INTO users (username, password, face_image_path) VALUES (?, ?, ?)");
    query.addBindValue(username);
    query.addBindValue(password);
    query.addBindValue(targetPath);

    if (!query.exec())
    {
        qWarning() << "Failed to register user with face image:" << username << query.lastError().text();
        QFile::remove(targetPath);
        return false;
    }

    qDebug() << "Registered user face image saved:" << username << targetPath;

    return true;
}

bool DatabaseManager::updateUserFaceImage(const QString &username, const QString &faceImagePath)
{
    if (!m_db.isOpen())
        return false;

    const QString trimmedUsername = username.trimmed();
    if (trimmedUsername.isEmpty() || !userExists(trimmedUsername))
        return false;

    if (faceImagePath.isEmpty() || !QFileInfo::exists(faceImagePath))
        return false;

    QString storedFacePath = getUserFaceImagePath(trimmedUsername);
    const QString faceDirPath = QCoreApplication::applicationDirPath() + "/face_data";
    QDir faceDir(faceDirPath);
    if (!faceDir.exists() && !faceDir.mkpath("."))
        return false;

    if (storedFacePath.isEmpty())
    {
        QString suffix = QFileInfo(faceImagePath).suffix().toLower();
        if (suffix.isEmpty())
            suffix = QStringLiteral("jpg");
        storedFacePath = faceDir.filePath(trimmedUsername + "." + suffix);
    }

    const QFileInfo targetInfo(storedFacePath);
    QDir targetDir(targetInfo.absolutePath());
    if (!targetDir.exists() && !targetDir.mkpath("."))
        return false;

    QString tempSuffix = targetInfo.suffix().toLower();
    if (tempSuffix.isEmpty())
    {
        tempSuffix = QFileInfo(faceImagePath).suffix().toLower();
        if (tempSuffix.isEmpty())
            tempSuffix = QStringLiteral("jpg");
    }

    const QString tempPath = targetDir.filePath(QStringLiteral("%1_face_update_%2.%3")
                                                    .arg(trimmedUsername)
                                                    .arg(QDateTime::currentMSecsSinceEpoch())
                                                    .arg(tempSuffix));

    if (QFile::exists(tempPath))
        QFile::remove(tempPath);

    if (!QFile::copy(faceImagePath, tempPath))
        return false;

    if (QFile::exists(storedFacePath) && !QFile::remove(storedFacePath))
    {
        QFile::remove(tempPath);
        return false;
    }

    QFile tempFile(tempPath);
    if (!tempFile.rename(storedFacePath))
    {
        QFile::remove(tempPath);
        return false;
    }

    QSqlQuery query;
    query.prepare("UPDATE users SET face_image_path = ? WHERE username = ?");
    query.addBindValue(storedFacePath);
    query.addBindValue(trimmedUsername);

    if (!query.exec())
    {
        qWarning() << "Failed to update user face image:" << trimmedUsername << query.lastError().text();
        QFile::remove(storedFacePath);
        return false;
    }

    return true;
}

bool DatabaseManager::deleteUser(const QString &username)
{
    if (!m_db.isOpen())
        return false;

    QString faceImagePath;
    {
        QSqlQuery selectQuery;
        selectQuery.prepare("SELECT face_image_path FROM users WHERE username = ?");
        selectQuery.addBindValue(username);
        if (selectQuery.exec() && selectQuery.next())
        {
            faceImagePath = selectQuery.value(0).toString();
        }
    }

    QSqlQuery deleteQuery;
    deleteQuery.prepare("DELETE FROM users WHERE username = ?");
    deleteQuery.addBindValue(username);
    const bool deleted = deleteQuery.exec();
    if (!deleted)
    {
        qWarning() << "Failed to delete user:" << username << deleteQuery.lastError().text();
        return false;
    }

    if (!faceImagePath.isEmpty() && QFile::exists(faceImagePath))
    {
        QFile::remove(faceImagePath);
    }

    return true;
}

bool DatabaseManager::resetPassword(const QString &username, const QString &newPassword)
{
    if (!m_db.isOpen())
        return false;

    QSqlQuery query;
    query.prepare("UPDATE users SET password = ? WHERE username = ?");
    query.addBindValue(newPassword); // 这里可以添加密码加密
    query.addBindValue(username);

    return query.exec();
}

bool DatabaseManager::userExists(const QString &username)
{
    if (!m_db.isOpen())
        return false;

    QSqlQuery query;
    query.prepare("SELECT id FROM users WHERE username = ?");
    query.addBindValue(username);

    return query.exec() && query.next();
}

QString DatabaseManager::getUserFaceImagePath(const QString &username)
{
    if (!m_db.isOpen())
        return QString();

    QSqlQuery query;
    query.prepare("SELECT face_image_path FROM users WHERE username = ?");
    query.addBindValue(username);

    if (query.exec() && query.next())
        return query.value(0).toString();

    return QString();
}

QList<DatabaseManager::UserFaceProfile> DatabaseManager::getAllUserFaceProfiles()
{
    QList<UserFaceProfile> profiles;
    if (!m_db.isOpen())
        return profiles;

    QSqlQuery query("SELECT username, face_image_path FROM users WHERE face_image_path IS NOT NULL AND face_image_path != ''");
    while (query.next())
    {
        UserFaceProfile profile;
        profile.username = query.value(0).toString();
        profile.faceImagePath = query.value(1).toString();
        if (profile.username.isEmpty() || profile.faceImagePath.isEmpty())
        {
            continue;
        }
        if (!QFileInfo::exists(profile.faceImagePath))
        {
            qWarning() << "Skip missing face image profile:" << profile.username << profile.faceImagePath;
            continue;
        }
        profiles.append(profile);
    }

    qDebug() << "Loaded face profiles:" << profiles.size();
    return profiles;
}
