# 智能家居监控系统

根据 `10.APP` 项目资料落地的可运行项目，包含 Linux C++ 服务端、MySQL 表结构和 Windows Qt 客户端。

## 技术栈

- C++11
- Qt 5.14.2
- CMake
- MySQL
- TCP Socket
- TLV 自定义协议
- FFmpeg / ffplay
- Windows Qt 客户端
- Linux 服务端

## 功能

- 用户注册、登录和 token 会话
- 密码加盐加密存储，不保存明文密码
- 用户名输入框失焦自动检测用户名是否存在
- 摄像头列表查询
- RTSP/RTMP 实时监控播放
- 外部播放器调试实时流
- 云台 8 方向控制和停止控制
- 录像列表、录像启动和录像停止
- 智慧厨房传感器状态展示
- 操作日志查询
- TLV 协议命令行测试脚本

## 目录结构

- `server/`：C++11 TCP/TLV 服务端，包含配置、日志、MySQL、HTTP 转发、录像调用、智慧厨房和操作日志。
- `client/`：Qt 5.14.2 桌面客户端，包含注册登录、用户名检测、摄像头列表、实时流播放、云台、录像、厨房和日志。
- `docs/protocol.md`：TLV 协议说明。
- `docs/phase1_phase3_code_walkthrough.md`：一到三期对照源码讲解稿。
- `tools/`：辅助脚本，例如云台循环控制脚本。

## 重要注意点与后果

这 3 点是一到三期最容易出问题、也最值得讲清楚的地方。

### 1. TLV 协议两端必须完全一致

客户端和服务器的 `MessageType` 编号、`Type/Length/Value` 编码方式、网络字节序都必须一致。

后果：

- 消息编号不一致时，客户端以为自己在登录，服务器可能按别的业务处理。
- `Length` 错误时，服务器会读不完整或多读数据。
- 字节序不一致时，长度可能被解析成巨大数字，连接会失败或被断开。

### 2. 密码不能明文存储

注册时服务器保存 `setting` 和 `encrypt`，不保存明文密码；登录时用数据库中的 `setting` 重新加密用户输入密码，再和 `encrypt` 比较。

后果：

- 明文存密码会导致数据库泄露后用户密码直接暴露。
- 登录时如果不用原来的 `setting`，同一个密码也会因为盐值不同而校验失败。
- 密码校验如果放在客户端，安全逻辑容易被绕过。

### 3. 网络请求不要阻塞 Qt 主线程

登录、用户名检测、云台控制、摄像头 HTTP 请求都可能超时，应使用后台线程或异步网络接口。

后果：

- UI 线程同步等待网络响应会导致窗口卡死。
- 摄像头 HTTP 地址不可达时，云台按钮可能每次卡几秒。
- 连续点击按钮会堆积请求，影响交互体验。

## 服务端

编译：

```bash
cd /home/user_stars/SmartHomeMonitorApp_codex/server
cmake -S . -B build
cmake --build build -j2
```

初始化数据库：

```bash
MYSQL_USER=root MYSQL_PASSWORD='你的 root 密码' APP_DB_PASSWORD='应用数据库密码' ./scripts/init_db.sh
cp conf/server.conf.example conf/server.conf
# 然后编辑 conf/server.conf，把 db_password 和 camera_secret 改成自己的值
```

启动：

```bash
./build/SmartHomeMonitorServer ./conf/server.conf
```

服务器地址示例：

```text
你的服务器IP:18000  正式服务
你的服务器IP:18001  用户名检测测试服务
```

## 客户端

本机使用 Qt 5.14.2 + MinGW 64 编译：

```powershell
cd client
mkdir build
cd build
$env:Path='D:\qt\Tools\mingw730_64\bin;D:\qt\5.14.2\mingw73_64\bin;' + $env:Path
D:\qt\5.14.2\mingw73_64\bin\qmake.exe ..\SmartHomeMonitorClient.pro
D:\qt\Tools\mingw730_64\bin\mingw32-make.exe -j2
D:\qt\5.14.2\mingw73_64\bin\windeployqt.exe .\release\SmartHomeMonitorClient.exe
```

生成文件：

```text
client\build\release\SmartHomeMonitorClient.exe
```

运行：

```powershell
cd client\build\release
.\SmartHomeMonitorClient.exe
```

客户端如果需要直连摄像头云台接口，请在启动前设置签名密钥：

```powershell
$env:SMART_HOME_CAMERA_SECRET="你的摄像头签名密钥"
```

## 测试

服务端提供命令行 TLV 测试脚本：

```bash
python3 scripts/tlv_client.py register --username demo --password demo123
python3 scripts/tlv_client.py login --username demo --password demo123
python3 scripts/tlv_client.py cameras --token <登录返回 token>
```

## 截图

可以在项目完善后补充：

- 登录窗口
- 监控主界面
- 摄像头列表
- 云台控制区域
- 智慧厨房状态页
- 操作日志页

## 已知限制

- 客户端直连云台需要客户端能访问摄像头局域网地址。
- 公网服务器通常无法直接访问局域网摄像头，需要根据部署环境选择直连或转发。
- RTSP/RTMP 播放效果依赖摄像头流、网络质量和 Qt 多媒体后端。

## Roadmap

- 增加截图和演示视频
- 增加自动化测试或集成测试
- 增加更完整的权限管理
- 增加跨平台客户端构建说明
