#include "sceneexecutor.h"

#include "tcpmanager.h"

#include <QDateTime>
#include <QStringList>

SceneExecutor::SceneExecutor(QObject *parent) : QObject(parent)
{
}

SceneExecutor::ExecutionResult SceneExecutor::execute(int sceneId)
{
    ExecutionResult result = {true, 0, 0, 0, {}, {}};

    const auto scene = DatabaseManager::instance().getScene(sceneId);
    if (scene.id == -1)
    {
        result.success = false;
        result.errorMessages.append("场景不存在");
        return result;
    }

    if (!scene.enabled)
    {
        result.success = false;
        result.errorMessages.append("场景未启用");
        return result;
    }

    const auto bindings = DatabaseManager::instance().getSceneBindings(sceneId);
    if (bindings.isEmpty())
    {
        result.success = false;
        result.errorMessages.append("该场景未绑定任何设备");
        return result;
    }

    result.totalCommands = bindings.size();

    for (const auto &binding : bindings)
    {
        const QString cmd = generateCommand(binding);
        if (cmd.isEmpty())
        {
            result.failCount++;
            result.failedDevices.append(binding.deviceName);
            result.errorMessages.append("无法生成指令: " + binding.deviceName);
            continue;
        }

        TcpManager::instance().sendCommand(cmd);
        syncDeviceState(binding);
        result.successCount++;
    }

    if (result.failCount > 0)
    {
        result.success = false;
    }

    DatabaseManager::LogData log;
    log.timestamp = QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss");
    log.user = DatabaseManager::instance().currentUser();
    if (log.user.isEmpty())
    {
        log.user = "用户";
    }
    log.deviceName = "场景: " + scene.name;
    log.action = "执行场景";
    log.result = result.success
                     ? QString("成功 (执行%1条指令)").arg(result.successCount)
                     : QString("失败 (成功%1/%2): %3").arg(result.successCount).arg(result.totalCommands).arg(result.errorMessages.join("; "));
    DatabaseManager::instance().addLog(log);

    return result;
}

QString SceneExecutor::generateCommand(const DatabaseManager::SceneDeviceBinding &binding)
{
    const QString identifier = resolveIdentifier(binding);
    if (identifier.isEmpty())
    {
        return QString();
    }

    if (binding.targetState == "ON" || binding.targetState == "OFF")
    {
        return QString("%1_%2").arg(identifier.toUpper(), binding.targetState);
    }

    if (binding.targetState == "TEMP" || binding.targetState == "MODE" || binding.targetState == "FAN" ||
        binding.targetState == "BRI" || binding.targetState == "COLOR")
    {
        return QString("%1_%2_%3").arg(identifier.toUpper(), binding.targetState, binding.targetValue);
    }

    if (binding.targetState == "POSITION")
    {
        return QString("%1_%2").arg(identifier.toUpper(), binding.targetValue);
    }

    if (binding.targetState == "OPEN")
    {
        return QString("%1_100").arg(identifier.toUpper());
    }

    if (binding.targetState == "CLOSE")
    {
        return QString("%1_0").arg(identifier.toUpper());
    }

    return QString();
}

QString SceneExecutor::resolveIdentifier(const DatabaseManager::SceneDeviceBinding &binding) const
{
    const QString candidate = binding.identifier.trimmed();
    if (!candidate.isEmpty() && candidate != binding.deviceType && !candidate.contains('=') && !candidate.contains(';'))
    {
        return candidate;
    }

    return DatabaseManager::instance().getDeviceById(binding.deviceId).deviceId.trimmed();
}

void SceneExecutor::syncDeviceState(const DatabaseManager::SceneDeviceBinding &binding) const
{
    DatabaseManager::instance().applyDeviceCommandState(binding.deviceId, binding.targetState, binding.targetValue);
}
