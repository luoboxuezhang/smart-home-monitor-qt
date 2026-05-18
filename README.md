# Smart Home Monitor

吉林大学计算机科学与技术学院企业实训 Qt 开发实践项目，选题为“项目三：智能家居监控平台”。项目基于 Qt Widgets 构建桌面端家居监控系统，围绕设备控制、场景联动、历史数据、异常报警、系统设置等功能展开，并融合 Coze 工作流智能体、百度智能云人脸识别与阿里云 OSS 语音文件上传能力。

![首页总览](docs/images/03-dashboard-overview.png)

## 项目亮点

| 能力 | 说明 |
| --- | --- |
| 智能家居监控 | 支持灯光、空调、窗帘等设备的状态展示、分类筛选和远程控制 |
| 场景模式联动 | 支持回家、离家、睡眠、观影等场景的新增、编辑、删除和一键执行 |
| 数据可视化 | 使用 QCustomPlot 展示温湿度历史曲线，支持操作日志与环境数据查询 |
| 人脸认证 | 接入百度智能云人脸库，实现注册、登录阶段的人脸采集与匹配 |
| 智能体能力 | 接入 Coze 工作流进行天气查询、家居建议和语音指令处理 |
| 设备联调 | 提供 Python TCP 设备模拟器，便于本地模拟设备状态上报与控制响应 |

## 功能截图

| 登录入口 | 人脸注册 |
| --- | --- |
| ![登录入口](docs/images/01-login-mode.png) | ![人脸注册](docs/images/02-face-register.png) |

| 设备控制 | 场景管理 |
| --- | --- |
| ![设备控制](docs/images/04-device-control.png) | ![场景管理](docs/images/05-scene-management.png) |

| 场景编辑 | 环境曲线 |
| --- | --- |
| ![场景编辑](docs/images/06-scene-editor.png) | ![环境曲线](docs/images/07-environment-chart.png) |

| AI 助手 | 操作日志 |
| --- | --- |
| ![AI 助手](docs/images/08-ai-assistant.png) | ![操作日志](docs/images/09-operation-log.png) |

![系统设置](docs/images/10-settings.png)

## 功能模块

| 模块 | 主要文件 | 功能说明 |
| --- | --- | --- |
| 登录与人脸认证 | `src/loginwidget.cpp`, `src/facecomparisonservice.cpp` | 用户登录、注册、人脸采集、百度人脸库入库与检索 |
| 首页总览 | `src/homeoverviewwidget.cpp` | 展示设备统计、系统提醒、快捷入口和当前用户信息 |
| 设备控制 | `src/devicecontrolwidget.cpp`, `src/tcpmanager.cpp` | TCP 连接设备模拟器，发送灯光、空调、窗帘等控制指令 |
| 场景管理 | `src/scenewidget.cpp`, `src/sceneeditdialog.cpp`, `src/sceneexecutor.cpp` | 管理智能场景及其设备绑定关系，支持一键激活 |
| 历史数据 | `src/historywidget.cpp` | 查询操作日志、环境数据，展示温湿度曲线并导出数据 |
| 报警设置 | `src/alarmwidget.cpp` | 配置温湿度阈值，记录异常报警信息 |
| AI 助手 | `src/aiassistantwidget.cpp`, `src/weathermanager.cpp`, `src/voicecontrol.cpp` | 天气查询、家居建议、语音录制、OSS 上传与 Coze 调用 |
| 系统设置 | `src/settingswidget.cpp` | 数据刷新频率配置、数据库备份与恢复 |

## 技术栈

| 分类 | 技术 |
| --- | --- |
| 桌面框架 | Qt 6, Qt Widgets |
| 编程语言 | C++17, Python 3 |
| Qt 模块 | Core, GUI, Widgets, Network, SQL, Multimedia, MultimediaWidgets, PrintSupport |
| 数据存储 | SQLite |
| 数据可视化 | QCustomPlot |
| 网络通信 | TCP Socket, HTTP JSON API |
| 云服务 | Coze 工作流, 百度智能云人脸识别, 阿里云 OSS, SiliconFlow Chat Completions |

## 目录结构

```text
.
├── forms/                  # Qt Designer UI 文件
├── include/                # 项目头文件
├── resources/              # QSS 样式与 Qt 资源文件
├── src/                    # C++ 业务源码
├── third_party/qcustomplot # QCustomPlot 第三方绘图库
├── tools/                  # 本地联调脚本
├── docs/images/            # README 展示图片
└── homeProject.pro         # qmake 工程文件
```

## 环境要求

| 环境 | 建议版本 |
| --- | --- |
| Qt | Qt 6.7.x 或兼容 Qt 6 版本 |
| 编译器 | MinGW 64-bit 或 Qt Creator 配套编译器 |
| Python | Python 3.8+ |
| 操作系统 | Windows 10/11 |

## 快速运行

1. 克隆仓库。

```bash
git clone https://github.com/luoboxuezhang/smart-home-monitor-qt.git
cd smart-home-monitor-qt
```

2. 使用 Qt Creator 打开 `homeProject.pro`。

3. 选择 Qt 6 Kit，执行 qmake 后构建运行。

4. 如需联调设备控制模块，先启动设备模拟器。

```bash
python tools/device_simulator.py
```

5. 在应用的设备控制页面连接默认地址。

| 参数 | 默认值 |
| --- | --- |
| IP | `127.0.0.1` |
| Port | `12345` |

## 第三方服务配置

项目不会在源码中保存任何密钥。需要使用人脸识别、Coze 工作流、语音控制和 AI 建议时，请在本机配置环境变量。

### 百度智能云人脸识别

| 环境变量 | 说明 |
| --- | --- |
| `BAIDU_FACE_API_KEY` | 百度智能云应用 API Key |
| `BAIDU_FACE_SECRET_KEY` | 百度智能云应用 Secret Key |
| `BAIDU_FACE_GROUP_ID` | 人脸库用户组 ID，默认可使用 `qiyeshixun` |
| `BAIDU_FACE_MATCH_THRESHOLD` | 人脸匹配阈值，默认 `80` |

### Coze 天气工作流

| 环境变量 | 说明 |
| --- | --- |
| `COZE_WORKFLOW_TOKEN` | Coze 工作流访问 Token |
| `COZE_WEATHER_WORKFLOW_ID` | 天气查询工作流 ID |

工作流建议返回字段：

| 字段 | 含义 |
| --- | --- |
| `condition` | 天气状况 |
| `temperature` | 温度 |
| `humidity` | 湿度 |
| `wind` | 风力 |
| `clothing` | 穿衣建议 |
| `homeSettings` | 家居设置建议 |
| `advice` | 综合建议 |

### Coze 语音控制与阿里云 OSS

| 环境变量 | 说明 |
| --- | --- |
| `COZE_VOICE_API_TOKEN` | Coze 语音工作流调用 Token |
| `COZE_VOICE_ENDPOINT` | Coze 语音工作流 HTTP Endpoint |
| `ALIYUN_OSS_ACCESS_KEY_ID` | 阿里云 OSS AccessKey ID |
| `ALIYUN_OSS_ACCESS_KEY_SECRET` | 阿里云 OSS AccessKey Secret |
| `ALIYUN_OSS_BUCKET` | OSS Bucket 名称 |
| `ALIYUN_OSS_ENDPOINT` | OSS Endpoint，默认 `oss-cn-beijing.aliyuncs.com` |

### SiliconFlow AI 建议

| 环境变量 | 说明 |
| --- | --- |
| `SILICONFLOW_API_KEY` | SiliconFlow Chat Completions API Key，用于智能家居建议 |

### Windows PowerShell 示例

```powershell
[Environment]::SetEnvironmentVariable("BAIDU_FACE_API_KEY", "your_api_key", "User")
[Environment]::SetEnvironmentVariable("BAIDU_FACE_SECRET_KEY", "your_secret_key", "User")
[Environment]::SetEnvironmentVariable("BAIDU_FACE_GROUP_ID", "qiyeshixun", "User")
[Environment]::SetEnvironmentVariable("BAIDU_FACE_MATCH_THRESHOLD", "80", "User")

[Environment]::SetEnvironmentVariable("COZE_WORKFLOW_TOKEN", "your_coze_token", "User")
[Environment]::SetEnvironmentVariable("COZE_WEATHER_WORKFLOW_ID", "your_workflow_id", "User")
[Environment]::SetEnvironmentVariable("COZE_VOICE_API_TOKEN", "your_voice_token", "User")
[Environment]::SetEnvironmentVariable("COZE_VOICE_ENDPOINT", "your_voice_endpoint", "User")

[Environment]::SetEnvironmentVariable("ALIYUN_OSS_ACCESS_KEY_ID", "your_access_key_id", "User")
[Environment]::SetEnvironmentVariable("ALIYUN_OSS_ACCESS_KEY_SECRET", "your_access_key_secret", "User")
[Environment]::SetEnvironmentVariable("ALIYUN_OSS_BUCKET", "your_bucket", "User")
[Environment]::SetEnvironmentVariable("ALIYUN_OSS_ENDPOINT", "oss-cn-beijing.aliyuncs.com", "User")

[Environment]::SetEnvironmentVariable("SILICONFLOW_API_KEY", "your_siliconflow_key", "User")
```

设置后请重新打开 Qt Creator 或终端，使环境变量生效。

## 设备模拟器协议

`tools/device_simulator.py` 会启动本地 TCP 服务，并周期性上报温湿度数据。

| 指令示例 | 说明 |
| --- | --- |
| `LIGHT_LIVING_ON` | 打开客厅灯 |
| `LIGHT_LIVING_BRI_80` | 设置客厅灯亮度 |
| `AC_LIVING_TEMP_26` | 设置客厅空调温度 |
| `CURTAIN_BEDROOM_50` | 设置卧室窗帘开合度 |
| `GET_ALL_STATUS` | 获取当前设备状态 |
| `GET_HISTORY_ENV_DATA` | 获取模拟历史温湿度数据 |

模拟器上报示例：

```text
ENV_DATA:TEMP=24.8,HUMID=58.3
```

## 构建说明

项目使用 qmake 管理工程，核心配置位于 `homeProject.pro`：

| 配置项 | 内容 |
| --- | --- |
| C++ 标准 | `CONFIG += c++17` |
| Qt 模块 | `core gui sql printsupport network multimedia multimediawidgets widgets` |
| 第三方库 | `third_party/qcustomplot` |
| 样式资源 | `resources/resources.qrc` |

命令行构建示例：

```powershell
mkdir build
cd build
qmake ..\homeProject.pro -spec win32-g++ CONFIG+=release
mingw32-make -j2
```

## 安全说明

- 仓库不包含真实 API Key、Token、Secret、数据库文件和本地人脸数据。
- `.gitignore` 已忽略 `.env`、SQLite 数据库、构建目录、可执行文件和 Qt Creator 本地配置。
- 人脸识别、OSS 上传和 Coze 调用均依赖本机环境变量，请不要把个人密钥写入源码或提交到仓库。

## 项目定位

本项目用于吉林大学企业实训嵌入式学习 Qt 班课程实践，重点展示 Qt 桌面应用开发、TCP 设备联调、数据库管理、图表可视化以及智能体和人脸识别能力的综合集成。
