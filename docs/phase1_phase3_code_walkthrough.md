# 智能家居监控系统前三期代码讲解稿

这份文档用于对着代码讲解项目的前三期内容。建议打开源码时按本文顺序走：先讲服务器底座，再讲 TLV 协议，然后讲 MySQL、注册、登录、密码加密、用户名自动检测，最后讲实时视频、Qt 界面布局和云台控制。

## 一期：服务器基础框架

一期目标：先不急着做视频、云台、录像，而是把服务器底座搭起来。

可以这样开场：

> 第一期主要完成服务器基础能力：读取配置文件、写日志、启动 TCP 服务、接收客户端连接，并定义 TLV 消息格式。后面的登录、摄像头列表、云台控制，本质上都是在这个框架上增加新的消息类型。

本期要讲清楚三件事：

```text
1. 服务端启动时做了哪些初始化。
2. 客户端连接进来后，服务器如何接收并处理消息。
3. 为什么要自己定义 TLV 协议，而不是每个功能单独写一套收发格式。
```

你可以先给老师一个整体图：

```text
main.cpp
  ├── Config      读取配置
  ├── Logger      写运行日志
  ├── Database    连接 MySQL
  ├── Services    处理业务逻辑
  └── TcpServer   监听端口、收发 TLV 消息
```

这一期的重点不是“业务功能多”，而是“框架能跑起来”。只要框架稳定，后面加登录、摄像头、录像、云台，本质都是新增消息类型和业务处理函数。

### 1. 程序入口

代码位置：

- `server/src/main.cpp:20`

主流程：

```text
读取配置文件
创建录像目录
打开日志文件
连接 MySQL
创建 Services 业务对象
启动 TcpServer
等待退出信号
```

对着代码讲：

- `Config config; config.load(configPath);` 负责读取配置。
- `Logger::instance().open(...)` 打开日志文件。
- `Database db; db.connect(...)` 连接数据库。
- `Services services(db, config.values());` 创建业务处理对象。
- `TcpServer server(config.values(), services); server.start();` 启动 TCP 服务器。

这段代码体现了项目分层：

```text
main.cpp 只负责组装模块
Config 负责配置
Logger 负责日志
Database 负责数据库
Services 负责业务
TcpServer 负责网络
```

更详细的讲法：

```text
第 21 行先确定配置文件路径：
如果启动命令带了参数，就用参数里的配置文件；
如果没带，就默认使用 ./conf/server.conf。

第 22 到 26 行读取配置。
如果配置文件读取失败，服务器直接退出，因为后续端口、数据库、日志路径都依赖配置。

第 28 到 30 行创建录像目录并打开日志。
日志打开后，后面的启动、连接、请求处理都会记录下来。

第 32 到 36 行连接数据库。
如果数据库连接失败，也直接退出，因为二期以后的注册登录都需要数据库。

第 38 到 42 行把 Services 和 TcpServer 组装起来。
TcpServer 负责网络，Services 负责业务，这样网络层和业务层不会混在一起。

第 44 到 52 行处理退出信号。
收到 Ctrl+C 或 kill 信号后，停止服务器并写日志。
```

可以补一句设计思路：

> 入口函数不要写太多业务细节，它应该像总控台一样，把各个模块初始化好，然后启动服务。

### 2. 配置文件读取

代码位置：

- `server/conf/server.conf`
- `server/src/Config.cpp:7`

配置文件里放的是服务器 IP、端口、数据库账号、日志路径、录像路径等。

`Config::load()` 的逻辑：

```text
逐行读取配置
去掉 # 后面的注释
去掉空格
按 key value 拆分
根据 key 写入 ServerConfig
```

可以这样讲：

> 配置文件的意义是把部署环境从代码里抽离出来。比如本地可以跑 8000，服务器可以跑 18000，只需要改配置，不需要重新改 C++ 源码。

对着代码可以这样拆：

```text
第 9 行打开配置文件。
第 15 行开始逐行读取。
第 16 到 19 行去掉 # 后面的注释。
第 20 到 23 行去掉空白行。
第 24 到 29 行把一行拆成 key 和 value。
第 31 到 45 行根据 key 写入 config_。
```

配置文件示例可以这样讲：

```text
ip 0.0.0.0
port 18000
db_host 127.0.0.1
db_user smarthome_app
db_name smarthome_app
```

含义：

```text
ip 0.0.0.0 表示监听所有网卡。
port 决定客户端连接哪个端口。
db_* 决定服务器连接哪个数据库。
```

老师如果问“为什么不直接写死在代码里”，可以回答：

> 写死在代码里每次换端口、换数据库都要重新编译；放在配置文件里，部署时只改配置即可。

### 3. 日志记录

代码位置：

- `server/src/Logger.cpp:12`
- `server/src/Logger.cpp:22`

`Logger::open()` 打开日志文件，`Logger::log()` 写日志。

日志格式类似：

```text
[2026-06-01 15:12:37] [INFO] server listening on 0.0.0.0:18000
```

可以这样讲：

> 服务端通常在后台运行，不能靠弹窗排查问题，所以必须有日志。客户端连接、登录请求、数据库错误都会写入日志，后面定位问题就靠它。

对着代码可以这样讲：

```text
Logger 使用单例模式，Logger::instance() 返回全局唯一日志对象。
open() 负责打开日志文件。
log() 负责拼接时间、级别、消息，并同时输出到控制台和文件。
```

日志级别：

```text
DEBUG 调试信息
INFO  正常运行信息
WARN  警告
ERROR 错误
```

项目中日志的实际作用：

```text
服务器启动成功会写日志。
客户端连接和断开会写日志。
收到 LOGIN_REQ、PTZ_CONTROL_REQ 等请求会写日志。
数据库执行失败会写日志。
```

可以补一个真实例子：

```text
[INFO] request LOGIN_REQ from 111.172.125.102
```

这表示服务器收到了某个客户端发来的登录请求。

### 4. TCP 服务器框架

代码位置：

- `server/src/Server.cpp:20`
- `server/src/Server.cpp:73`
- `server/src/Server.cpp:92`

核心函数：

```text
TcpServer::start()
创建 socket，绑定 IP 和端口，listen，启动 accept 线程。

TcpServer::acceptLoop()
循环 accept 客户端连接，每个连接创建一个线程处理。

TcpServer::handleClient()
读取 TLV 消息，交给 Services 处理，再把响应写回客户端。
```

可以这样讲：

> TcpServer 不关心具体业务，它只负责网络收发。收到消息后，它把 type 和 body 交给 Services，由 Services 判断这是登录、注册还是其他请求。

逐段讲法：

```text
TcpServer::start()
第 21 行创建 TCP socket。
第 27 行设置 SO_REUSEADDR，避免重启时端口短时间被占用。
第 31 到 33 行设置监听 IP 和端口。
第 34 到 39 行 bind。
第 40 到 45 行 listen。
第 48 行启动 accept 线程。
```

```text
TcpServer::acceptLoop()
第 77 行 accept 等待客户端连接。
第 84 到 87 行取出客户端 IP 并写日志。
第 88 行为每个客户端创建一个线程处理。
```

```text
TcpServer::handleClient()
第 94 到 96 行先读 8 字节 TLV 头。
第 100 行解析 type 和 length。
第 107 到 110 行按 length 读取消息体。
第 112 行调用 services_.handle() 处理业务。
第 113 行把业务响应编码后写回客户端。
```

老师如果问“为什么每个连接一个线程”，可以回答：

> 这样一个客户端阻塞时，不会影响其他客户端连接。这个实现比较直观，适合课程项目；后续如果并发很高，可以升级为线程池或 Reactor 模型。

## 一期：TLV 消息格式

代码位置：

- `server/src/Protocol.cpp:20`
- `server/src/Protocol.cpp:33`
- `server/src/Protocol.cpp:84`
- `client/src/ApiClient.cpp:41`

TLV 是项目的通信协议：

```text
Type   4 字节：消息类型
Length 4 字节：消息体长度
Value  N 字节：消息内容
```

例如：

```text
登录请求：
Type = 3
Value = username=admin&password=123456

登录响应：
Type = 4
Value = code=0&message=登录成功&token=...
```

### 服务端编码和解码

`Protocol::encode()`：

```text
把 type 转成网络字节序
把 length 转成网络字节序
拼接 header + body
```

`Protocol::decodeHeader()`：

```text
读取前 8 字节
解析 type 和 length
检查 length 是否超过 16MB
```

`encodeFields()`：

```text
把 map<string,string> 编码成 key=value&key=value
```

### 客户端发送请求

代码位置：

- `client/src/ApiClient.cpp:17`

流程：

```text
连接服务器
把字段 encodeFields
把消息 encodePacket
发送到服务器
读取 8 字节响应头
按 length 读取响应体
decodeFields 得到 code/message/token
```

可以这样讲：

> 客户端和服务器都遵守同一套 TLV 协议，所以不管请求是登录、注册还是云台控制，网络层写法都是一样的，只是 Type 和 Value 不同。

## 二期：MySQLClient 封装

二期目标：在一期通信框架上接入数据库，实现用户注册和登录。

老师资料里的 `MySQLClient` 在本项目中对应 `Database` 类。

代码位置：

- `server/src/Database.cpp:12`
- `server/src/Database.cpp:29`
- `server/src/Database.cpp:38`
- `server/src/Database.cpp:65`

核心函数：

```text
connect()
连接 MySQL，设置字符集 utf8mb4。

execute()
执行 INSERT、UPDATE、DELETE。

query()
执行 SELECT，并把结果转成 vector<Row>。

escape()
转义用户输入，避免 SQL 注入。
```

可以这样讲：

> 老师参考代码里叫 MySQLClient，我这里叫 Database，本质一样，都是把 mysql_real_connect、mysql_query、mysql_store_result 这些 C API 封装起来，让业务层不用直接操作 MYSQL 指针。

## 二期：用户表设计

代码位置：

- `server/sql/schema.sql:4`
- `server/sql/schema.sql:71`

用户相关表：

```sql
users
user_sessions
```

`users` 表核心字段：

```text
id       用户 ID
name     用户名
setting  加密设置，包含算法前缀和盐值
encrypt  加密后的密码
status   账号状态
```

`user_sessions` 表核心字段：

```text
token       登录成功后生成的 token
user_id     用户 ID
username    用户名
expires_at  过期时间
```

可以这样讲：

> 数据库不保存明文密码，而是保存 setting 和 encrypt。登录时用用户输入的密码加上数据库里的 setting 重新加密，再和 encrypt 比较。

## 二期：注册流程

代码位置：

- `server/src/Services.cpp:78`

注册流程：

```text
1. 从请求字段中取 username/password
2. 判断用户名和密码是否为空
3. 判断用户名长度
4. 查询 users 表，看用户名是否已存在
5. 生成 setting
6. 使用 cryptPassword 加密密码
7. 插入 users 表
8. 写操作日志
9. 返回注册成功
```

关键代码：

```cpp
std::string setting = "$1$" + randomSalt(8) + "$";
std::string encrypted = cryptPassword(password, setting);
```

可以这样讲：

> 注册时不是直接保存 password，而是生成随机盐值，组成 setting，再用 crypt() 算出 encrypt。数据库里保存 setting 和 encrypt。

## 二期：登录流程

代码位置：

- `server/src/Services.cpp:109`

登录流程：

```text
1. 从请求字段中取 username/password
2. 查询 users 表
3. 如果用户不存在，返回“用户不存在”
4. 如果账号禁用，返回“账号已禁用”
5. 用数据库中的 setting 对输入密码重新加密
6. 和数据库 encrypt 比较
7. 成功后生成 token
8. 写入 user_sessions
9. 返回 token 给客户端
```

关键代码：

```cpp
std::string encrypted = cryptPassword(password, user["setting"]);
if (encrypted != user["encrypt"]) {
    return response(MSG_LOGIN_RESP, {{"code", "4"}, {"message", "密码错误"}});
}
```

可以这样讲：

> 登录不是明文比对，而是重复注册时的加密过程。只要用户输入的密码正确，用同一个 setting 加密后就会得到同一个 encrypt。

## 密码加密逻辑

代码位置：

- `server/src/Utils.cpp:50`
- `server/src/Utils.cpp:75`
- `server/src/Utils.cpp:80`

相关函数：

```text
randomSalt()
生成随机盐值。

cryptPassword()
调用 Linux crypt() 完成密码加密。

makeToken()
登录成功后生成会话 token。
```

`setting` 示例：

```text
$1$AbCd1234$
```

含义：

```text
$1$       使用 MD5 crypt 算法
AbCd1234  8 位随机盐
$         分隔符
```

可以这样讲：

> 老师资料里讲到 Linux crypt() 的第二个参数叫 setting，它由算法前缀和 salt 组成。我们这里用 `$1$` 表示 MD5 crypt，再拼接 8 位随机 salt。

## 客户端登录窗口

代码位置：

- `client/src/main.cpp:7`
- `client/src/LoginDialog.cpp:56`
- `client/src/LoginDialog.cpp:160`

客户端启动流程：

```text
main.cpp 创建 QApplication
创建 ApiClient
弹出 LoginDialog
登录成功后打开 MainWindow
```

登录按钮：

```text
LoginDialog::login()
调用 submit(MSG_LOGIN_REQ)
```

注册按钮：

```text
LoginDialog::registerUser()
调用 submit(MSG_REGISTER_REQ)
```

`submit()` 做的事：

```text
读取服务器、端口、用户名、密码
调用 api_->request()
解析响应 code/message/token
登录成功 accept()
注册成功提示用户
```

可以这样讲：

> 客户端不直接访问数据库，只负责把用户名和密码发给服务器。真正的注册、登录、密码加密都在服务器端完成。

## 新增功能：用户名失焦自动检测

需求：用户在登录界面输入用户名后，鼠标或焦点离开用户名输入框，如果用户名不存在，就显示红字“用户名不存在”。

### 服务端接口

代码位置：

- `server/include/Protocol.h:14`
- `server/src/Services.cpp:50`
- `server/src/Services.cpp:141`

新增消息：

```cpp
MSG_USER_EXISTS_REQ = 5
MSG_USER_EXISTS_RESP = 6
```

服务端处理流程：

```text
收到 USER_EXISTS_REQ
取 username
查询 users 表
存在则返回 exists=1
不存在则返回 exists=0
```

响应示例：

```text
code=0&exists=1&message=用户名存在
code=0&exists=0&message=用户名不存在
```

可以这样讲：

> 这个接口只做轻量查询，不做登录，不需要密码。它用于提高登录界面的交互体验。

### 客户端失焦检测

代码位置：

- `client/src/LoginDialog.h:27`
- `client/src/LoginDialog.cpp:66`
- `client/src/LoginDialog.cpp:102`

实现方式：

```text
usernameEdit_->installEventFilter(this)
eventFilter 捕获 QEvent::FocusOut
调用 checkUsernameExists()
后台线程发送 USER_EXISTS_REQ
返回后更新用户名提示文字
```

为什么不用鼠标位置判断：

```text
鼠标离开控件不一定表示用户输入完成。
焦点离开用户名输入框更准确，比如用户按 Tab 或点击密码框。
```

为什么放后台线程：

```text
网络请求可能慢。
如果放在 UI 线程，登录窗口会短暂卡住。
用 QtConcurrent::run 可以避免界面卡顿。
```

可以这样讲：

> 这里用事件过滤器监听用户名输入框的 FocusOut 事件。用户输完用户名切换到密码框时，客户端异步请求服务器检查用户名是否存在，然后用红字或绿字提示。

## 前两期总流程

可以用这段总结：

```text
客户端 LoginDialog
    ↓
ApiClient 编码 TLV 请求
    ↓
TcpServer 接收请求
    ↓
Protocol 解析 Type/Length/Value
    ↓
Services 根据 Type 分发业务
    ↓
Database 访问 MySQL
    ↓
Services 生成响应
    ↓
TcpServer 返回 TLV 响应
    ↓
客户端解析响应并更新界面
```

## 讲解顺序建议

实际答辩或讲项目时建议按这个顺序：

```text
1. 先讲项目分层
2. 再讲服务器启动流程
3. 讲 TLV 协议
4. 讲 MySQL 封装
5. 讲用户表设计
6. 讲注册流程
7. 讲登录和密码加密
8. 最后讲用户名自动检测这个交互优化
```

一句话总结：

> 前两期完成的是系统的基础通信和用户体系。第一期搭建 TCP + TLV 的服务器框架，第二期在这个框架上接入 MySQL，实现用户注册、密码加密登录和 token 会话管理，并额外增加了用户名失焦自动检测来优化登录体验。

## 三期：实时视频、界面布局和云台控制

三期目标：在前两期“能登录、能通信、能查数据库”的基础上，进入监控系统最核心的客户端功能：显示实时视频、完成监控界面布局、实现云台 8 方向控制。

项目步骤里三期写的是：

```text
FFmpeg 解码流程
Qt 显示 RTSP 实时流
Qt 界面布局
云台控制 8 个方向
```

可以这样开场：

> 第三期开始从后台通信进入监控业务本身。客户端登录成功后进入主窗口，主窗口左侧显示摄像头列表和录像列表，右侧显示实时视频和云台控制按钮。实时视频使用 Qt 多媒体组件播放 RTSP/RTMP 流，云台控制通过摄像头 HTTP API 或服务器转发来发送方向命令。

### 1. 主窗口入口

代码位置：

- `client/src/main.cpp:7`
- `client/src/MainWindow.cpp:24`
- `client/src/MainWindow.h:19`

客户端启动流程：

```text
main.cpp 创建 QApplication
弹出 LoginDialog
登录成功后创建 MainWindow
MainWindow 加载摄像头列表、厨房状态、日志
```

`MainWindow` 构造函数里完成了几件事：

```text
设置窗口标题
创建 QMediaPlayer
创建 QVideoWidget
把播放器输出绑定到视频控件
创建三个 Tab：监控、智慧厨房、日志
刷新摄像头、厨房、日志数据
```

关键代码：

```cpp
player_ = new QMediaPlayer(this);
videoWidget_ = new QVideoWidget(this);
player_->setVideoOutput(videoWidget_);
```

可以这样讲：

> 登录成功后才进入主窗口。主窗口的核心是 QMediaPlayer 和 QVideoWidget：前者负责播放，后者负责显示画面。

### 2. Qt 界面布局

代码位置：

- `client/src/MainWindow.cpp:47`
- `client/src/MainWindow.cpp:106`
- `client/src/MainWindow.cpp:121`

监控页由 `buildMonitorPage()` 创建。

整体布局：

```text
左侧：
摄像头操作按钮
摄像头表格
录像表格
录像操作按钮
控制台输出

右侧：
视频显示区域
云台控制按钮
```

布局代码大致是：

```text
QHBoxLayout root
    left  占 3 份
    right 占 2 份
```

左侧主要控件：

```text
cameraTable_   摄像头列表
recordTable_   录像列表
console_       操作日志输出
streamEdit_    当前播放地址
```

右侧主要控件：

```text
videoWidget_   实时视频画面
ptzBox         云台控制区域
```

可以这样讲：

> 监控页不是简单堆控件，而是按业务分区。左边负责选择资源和查看列表，右边负责视频画面和控制摄像头。这样用户先选摄像头，再播放，再控制云台，流程比较自然。

### 3. 摄像头列表数据

代码位置：

- `client/src/MainWindow.cpp:192`
- `server/src/Services.cpp:153`

客户端 `refreshCameras()` 会请求服务器：

```text
MSG_CAMERA_LIST_REQ
```

服务器查询数据库中的 `cameras` 表，返回摄像头信息：

```text
id
type
serial_no
name
channels
ip
rtsp
rtmp
http_base
```

客户端把返回的文本按行拆分，再填入 `cameraTable_`。

可以这样讲：

> 摄像头信息不是写死在界面里，而是从服务器数据库读取。这样以后增加摄像头，只需要更新数据库，客户端刷新后就能看到。

### 4. FFmpeg 解码流程

当前客户端主要使用 Qt 的 `QMediaPlayer` 播放实时流，底层在 Windows 上由 Qt 多媒体后端完成解码和渲染。项目里还提供了“外部播放器”按钮，可以调用 `ffplay`，这就直接使用 FFmpeg 播放链路。

代码位置：

- `client/src/MainWindow.cpp:279`
- `client/src/MainWindow.cpp:295`
- `client/src/MainWindow.cpp:304`

典型 FFmpeg 播放流程可以这样讲：

```text
avformat_open_input      打开 RTSP/RTMP 输入流
avformat_find_stream_info 读取媒体流信息
avcodec_find_decoder     找到视频解码器
avcodec_open2            打开解码器
av_read_frame            不断读取压缩包
avcodec_send_packet      送入解码器
avcodec_receive_frame    得到解码后的视频帧
sws_scale                像素格式转换
显示到窗口
```

本项目里对应关系：

```text
Qt 内置播放：
QMediaPlayer 封装了打开流、解码、同步、渲染。

外部播放：
ffplay -fflags nobuffer -rtsp_transport tcp <url>
直接使用 FFmpeg 工具链播放 RTSP。
```

可以这样讲：

> 理论上 FFmpeg 解码要经历打开流、找解码器、读包、解码、像素转换和显示几个步骤。当前项目客户端为了稳定和开发效率，使用 QMediaPlayer 封装这条流程；同时保留 ffplay 外部播放，便于测试 RTSP 流是否可用。

### 5. Qt 显示 RTSP 实时流

代码位置：

- `client/src/MainWindow.cpp:279`
- `client/src/MainWindow.cpp:289`

播放按钮和摄像头双击都会进入 `playSelectedCamera()`。

播放流程：

```text
从摄像头表格当前行取 RTSP 地址
如果 RTSP 为空则取 RTMP 地址
把地址显示到 streamEdit_
player_->setMedia(QUrl(url))
player_->play()
```

关键代码：

```cpp
streamEdit_->setText(url);
player_->setMedia(QUrl(url));
player_->play();
```

可以这样讲：

> 客户端播放实时流时，不需要先把视频下载到本地，而是直接把 RTSP/RTMP URL 交给播放器。播放器边接收网络数据边解码显示，这就是实时监控的基本方式。

### 6. 外部 ffplay 播放

代码位置：

- `client/src/MainWindow.cpp:295`
- `client/src/MainWindow.cpp:304`

外部播放逻辑：

```text
读取当前播放地址
优先启动 ffplay
如果 ffplay 启动失败，再尝试用系统默认方式打开 URL
```

关键命令：

```text
ffplay -fflags nobuffer -rtsp_transport tcp <url>
```

参数含义：

```text
-fflags nobuffer     降低缓冲，减少延迟
-rtsp_transport tcp  使用 TCP 传输 RTSP，稳定性更好
```

可以这样讲：

> 外部播放按钮主要用于调试。如果内置播放器播放失败，可以用 ffplay 判断是播放器问题，还是摄像头流本身不可用。

### 7. 云台 8 方向按钮布局

代码位置：

- `client/src/MainWindow.cpp:68`
- `client/src/MainWindow.cpp:70`
- `client/src/MainWindow.cpp:75`

云台按钮定义：

```cpp
const QList<QPair<QString, QString>> dirs = {
    {"lu", "左上"}, {"u", "上"}, {"ru", "右上"},
    {"l", "左"},  {"s", "停"}, {"r", "右"},
    {"ld", "左下"}, {"d", "下"}, {"rd", "右下"}
};
```

布局方式：

```text
3 x 3 网格
左上  上  右上
左    停  右
左下  下  右下
```

每个按钮都绑定：

```cpp
connect(button, &QPushButton::clicked, this, &MainWindow::sendPtz);
```

可以这样讲：

> 云台控制区域用 3x3 网格模拟方向盘。每个按钮都保存一个 direction 属性，点击时统一进入 sendPtz()，再根据 direction 发送不同命令。

### 8. 云台控制请求生成

代码位置：

- `client/src/MainWindow.cpp:247`
- `client/src/MainWindow.cpp:309`
- `client/src/MainWindow.cpp:333`
- `client/src/MainWindow.cpp:365`

云台控制有两条路径：

```text
路径一：客户端直连摄像头 HTTP API
适用于摄像头是 192.168.x.x 这类局域网地址。

路径二：请求服务器转发
适用于服务器能访问摄像头 HTTP 地址的部署环境。
```

为什么要区分：

```text
本项目摄像头在本地局域网。
Windows 客户端能访问 192.168.6.100。
公网服务器通常访问不到 192.168.6.100。
所以局域网摄像头优先由客户端直连控制。
```

### 9. 云台 HTTP 签名

代码位置：

- `client/src/MainWindow.cpp:247`

迅思维云台接口路径：

```text
/xsw/api/ptz/control
```

请求参数：

```text
channelId=1
speed=69
t=当前秒级时间戳
value=方向
token=签名结果
```

签名过程：

```text
1. 把 channelId、secret、speed、t、value 按 key 排序
2. 拼成 key=value&key=value
3. 对拼接字符串求 MD5
4. 得到 token
5. 最终 URL 不携带 secret，只携带 token
```

可以这样讲：

> 摄像头 HTTP API 不是简单拼 URL，还要按照厂家规则生成 token。secret 只参与签名，不直接放到最终 URL 里。

### 10. 云台点击后不阻塞界面

代码位置：

- `client/src/MainWindow.cpp:333`
- `client/src/MainWindow.cpp:365`
- `client/src/MainWindow.cpp:396`

客户端直连摄像头使用 `QNetworkAccessManager` 异步请求。

服务器转发使用 `QtConcurrent::run()` 放到后台线程。

按钮状态控制：

```text
发送中禁用云台按钮
请求结束后恢复按钮
```

可以这样讲：

> 网络请求可能超时。如果直接放在 UI 线程里，点击云台按钮时窗口会卡死。所以这里把请求改成异步执行，并且发送期间暂时禁用按钮，避免连续点击堆积请求。

## 三期总流程

可以用这段总结三期：

```text
用户登录成功
    ↓
进入 MainWindow
    ↓
客户端请求摄像头列表
    ↓
用户选择摄像头
    ↓
QMediaPlayer 播放 RTSP/RTMP 实时流
    ↓
视频显示到 QVideoWidget
    ↓
用户点击云台方向按钮
    ↓
客户端生成 HTTP 签名 URL
    ↓
直连摄像头或请求服务器转发
    ↓
摄像头执行云台动作
```

## 三期讲解顺序建议

实际讲三期时建议按这个顺序：

```text
1. 先讲登录后进入 MainWindow
2. 讲监控页左右布局
3. 讲摄像头列表从数据库加载
4. 讲 RTSP/RTMP 实时流播放
5. 讲 FFmpeg 解码的一般流程
6. 讲 QMediaPlayer 如何封装播放流程
7. 讲云台 3x3 按钮布局
8. 讲云台 HTTP API 和 token 签名
9. 讲为什么局域网摄像头要客户端直连
10. 讲异步请求避免界面卡死
```

三期一句话总结：

> 第三期完成的是监控系统的核心客户端体验：登录后加载摄像头列表，使用 Qt 多媒体组件播放 RTSP/RTMP 实时流，构建监控页布局，并通过 3x3 云台按钮发送带签名的 HTTP 控制命令，实现摄像头方向控制。

## 一到三期醒目注意点与后果

下面 3 点建议你讲项目时重点强调。它们不是额外知识点，而是这个项目能不能稳定运行、能不能在答辩时讲清楚的关键点。每一点都按“为什么重要、代码在哪里、出错会怎样、怎么排查、老师问时怎么答”来准备。

<div style="border-left: 6px solid #d93025; background: #fff1f0; padding: 12px 16px; margin: 14px 0;">
<strong style="color:#d93025; font-size: 18px;">注意点 1：TLV 协议两端必须完全一致</strong>

<p><strong>为什么这个点很重要：</strong></p>
<p>一期的 TCP 服务器只是负责收发字节流。TCP 本身不知道一条“登录请求”从哪里开始、到哪里结束，也不知道这条消息是登录、注册还是云台控制。所以项目自己规定了一套 TLV 协议：前 4 字节是 <code>Type</code>，表示消息类型；中间 4 字节是 <code>Length</code>，表示正文长度；后面才是 <code>Value</code>，也就是实际字段内容。</p>
<p>因此客户端和服务器必须像说同一种语言一样，完全使用同一套 <code>MessageType</code> 编号、同一种字节序、同一种字段编码方式。只要其中一个地方不一致，服务器就可能收到了数据但不知道该按哪个业务处理。</p>

<p><strong>需要重点注意：</strong></p>
<ul>
<li>客户端 <code>client/src/Protocol.h</code> 和服务器 <code>server/include/Protocol.h</code> 里的 <code>MessageType</code> 编号必须一致。例如登录请求都是 <code>MSG_LOGIN_REQ = 3</code>，登录响应都是 <code>MSG_LOGIN_RESP = 4</code>。</li>
<li><code>Type</code> 和 <code>Length</code> 都是 4 字节整数，发送前必须转成网络字节序，接收后必须转回主机字节序。</li>
<li><code>Length</code> 必须等于 <code>Value</code> 的真实字节数，不是字符个数，也不是字段数量。</li>
<li><code>Value</code> 里的字段使用 <code>key=value&amp;key=value</code> 格式，并且通过 <code>urlEncode</code> / <code>urlDecode</code> 处理特殊字符。</li>
<li>新增业务时不能只改客户端或者只改服务器，必须同时补齐消息编号、发送字段、服务端分发、响应解析。</li>
</ul>

<p><strong>对着代码怎么看：</strong></p>
<ul>
<li><code>server/include/Protocol.h</code>：服务器端消息编号定义。这里能看到注册、登录、用户名检测、摄像头列表、云台控制等消息类型。</li>
<li><code>client/src/Protocol.h</code>：客户端消息编号定义。它必须和服务器端保持一致。</li>
<li><code>server/src/Protocol.cpp:20</code> 和 <code>client/src/Protocol.cpp</code>：<code>encode</code> / <code>encodePacket</code> 负责把 <code>type + length + value</code> 拼成真正发送的二进制数据。</li>
<li><code>server/src/Protocol.cpp:33</code> 和 <code>client/src/ApiClient.cpp:64</code>：接收端读取 8 字节头部后，把网络字节序转回本机字节序。</li>
<li><code>server/src/Server.cpp:94</code>：服务器先读 8 字节 TLV 头，再按 <code>Length</code> 读取正文。</li>
<li><code>server/src/Services.cpp:40</code>：服务器根据 <code>type</code> 进入不同业务函数，比如注册、登录、用户名检测、云台控制。</li>
</ul>

<p><strong style="color:#d93025;">出错后的直接后果：</strong></p>
<ul>
<li>如果消息编号不一致，客户端可能发送的是登录请求，但服务器按别的类型处理，最后返回未知消息或业务错误。</li>
<li>如果 <code>Length</code> 算错，服务器会少读或多读数据。少读会导致字段不完整，多读会把下一条消息的一部分也读走。</li>
<li>如果字节序不一致，长度可能被解析成一个非常大的数，服务器为了防止异常数据会断开连接或返回失败。</li>
<li>如果字段没有做 URL 编码，密码或地址里包含 <code>&amp;</code>、<code>=</code>、空格、中文时，服务端解析出来的字段就会错。</li>
<li>如果请求类型和响应类型没有对应好，客户端可能收到了响应但解析不到期望字段，看起来就像“服务器没反应”。</li>
</ul>

<p><strong>排查时按这个顺序：</strong></p>
<ol>
<li>先看客户端和服务器的 <code>Protocol.h</code>，确认同一个消息名的数字完全一致。</li>
<li>再看服务器日志里是否出现 <code>request LOGIN_REQ</code>、<code>request USER_EXISTS_REQ</code>、<code>request PTZ_CONTROL_REQ</code> 这类记录。如果日志里是 <code>UNKNOWN</code>，优先怀疑消息编号或 TLV 头解析。</li>
<li>如果连接成功但响应异常，检查 <code>encodeFields</code> 和 <code>decodeFields</code> 的字段名是否一致，比如客户端发 <code>username</code>，服务器也必须取 <code>username</code>。</li>
<li>如果偶发卡住或断开，检查 <code>Length</code> 是否和正文长度一致，尤其是正文里有中文、URL、token 等内容时。</li>
</ol>

<p><strong>老师可能追问：</strong>为什么不直接发字符串，比如 <code>login admin 123456</code>？</p>
<p><strong>可以回答：</strong>直接发字符串简单，但扩展性差，也不好判断边界。TLV 的好处是每条消息都有明确类型和长度，服务器先读头部就知道该按什么业务处理、还要继续读多少字节。后面加摄像头列表、录像、云台控制时，只需要新增消息类型，不用重新设计整套通信方式。</p>

<p><strong>你可以这样总结：</strong> TLV 是整个系统通信的地基。第一期搭好的 TCP 服务只能传输字节，真正让客户端和服务器互相理解的是 TLV 协议。协议错了，后面的 MySQL、登录、视频列表、云台控制都没有机会正常执行。</p>
</div>

<div style="border-left: 6px solid #d93025; background: #fff1f0; padding: 12px 16px; margin: 14px 0;">
<strong style="color:#d93025; font-size: 18px;">注意点 2：密码不能明文存储，也不能直接明文比对</strong>

<p><strong>为什么这个点很重要：</strong></p>
<p>二期开始加入用户注册和登录。这里最容易被问到安全问题：数据库里到底保存了什么？登录时是怎么判断密码正确的？本项目没有把用户输入的明文密码直接写入数据库，而是保存 <code>setting</code> 和 <code>encrypt</code>。其中 <code>setting</code> 包含算法标记和随机盐值，<code>encrypt</code> 是调用 <code>crypt()</code> 后得到的加密结果。</p>
<p>这意味着注册和登录不是“保存密码、比较密码”，而是“保存加密结果、重新计算后比较加密结果”。这是二期最值得强调的设计。</p>

<p><strong>需要重点注意：</strong></p>
<ul>
<li>注册时用户输入的是明文密码，但服务器不会把它直接插入数据库。</li>
<li>注册时先生成随机盐值，再拼成类似 <code>$1$AbCd1234$</code> 的 <code>setting</code>。</li>
<li><code>$1$</code> 表示使用 MD5 crypt 算法，中间的随机字符串是 salt，最后的 <code>$</code> 是格式分隔。</li>
<li>同一个密码配不同 salt，会得到不同的加密结果，所以两个用户即使密码一样，数据库里的 <code>encrypt</code> 也通常不一样。</li>
<li>登录时必须使用数据库里原来的 <code>setting</code> 重新加密输入密码，不能重新生成 salt。</li>
<li>密码校验必须放在服务器端，不能放在客户端。客户端只负责提交用户名和密码，不能直接访问数据库。</li>
</ul>

<p><strong>对着代码怎么看：</strong></p>
<ul>
<li><code>server/sql/schema.sql:4</code>：<code>users</code> 表里有 <code>name</code>、<code>setting</code>、<code>encrypt</code>、<code>status</code> 等字段，没有保存明文 <code>password</code> 字段。</li>
<li><code>server/src/Services.cpp:78</code>：<code>registerUser</code> 是注册入口，负责校验用户名和密码、检查用户名是否已存在。</li>
<li><code>server/src/Services.cpp:93</code>：注册时生成 <code>setting = "$1$" + randomSalt(8) + "$"</code>。</li>
<li><code>server/src/Services.cpp:94</code>：注册时调用 <code>cryptPassword(password, setting)</code> 得到加密结果。</li>
<li><code>server/src/Services.cpp:100</code>：插入数据库的是 <code>name</code>、<code>setting</code>、<code>encrypt</code>。</li>
<li><code>server/src/Services.cpp:109</code>：<code>login</code> 是登录入口，会先通过用户名查询用户记录。</li>
<li><code>server/src/Services.cpp:124</code>：登录时使用数据库中的 <code>user["setting"]</code> 对用户输入密码重新加密。</li>
<li><code>server/src/Services.cpp:125</code>：把重新加密后的结果和数据库中的 <code>user["encrypt"]</code> 比较。</li>
<li><code>server/src/Utils.cpp:50</code>：<code>randomSalt()</code> 负责生成随机盐值。</li>
<li><code>server/src/Utils.cpp:75</code>：<code>cryptPassword()</code> 封装 Linux 的 <code>crypt()</code> 调用。</li>
</ul>

<p><strong style="color:#d93025;">出错后的直接后果：</strong></p>
<ul>
<li>如果数据库保存明文密码，一旦数据库被看到，所有用户密码都会直接暴露。</li>
<li>如果登录时重新生成 salt，而不是使用数据库里的 <code>setting</code>，同一个正确密码也会算出不同结果，用户会一直登录失败。</li>
<li>如果客户端直接校验密码，别人可以反编译或绕过客户端逻辑，安全边界就失效了。</li>
<li>如果注册时没有检查用户名重复，数据库可能出现重名用户，登录时 <code>LIMIT 1</code> 查到哪一个就不稳定。</li>
<li>如果没有对 SQL 字符串做转义，用户名或密码里带特殊字符时可能导致 SQL 错误，严重时会有 SQL 注入风险。本项目通过 <code>Database::escape()</code> 和 <code>sqlValue()</code> 处理输入。</li>
</ul>

<p><strong>排查时按这个顺序：</strong></p>
<ol>
<li>注册失败时，先看返回码和提示：空用户名、用户名过长、用户名已存在、密码加密失败、数据库插入失败分别会返回不同 code。</li>
<li>登录失败但确认密码正确时，查数据库 <code>users</code> 表，看该用户的 <code>setting</code> 和 <code>encrypt</code> 是否为空。</li>
<li>确认登录代码里用的是 <code>user["setting"]</code>，不是重新调用 <code>randomSalt()</code>。</li>
<li>看服务器日志中的 <code>login_fail</code>、<code>login</code> 操作记录，判断是密码错误、账号禁用，还是 token 写入失败。</li>
<li>如果用户名检测提示不存在，但数据库里有用户，检查客户端发的字段名是不是 <code>username</code>，以及服务端 <code>userExists()</code> 查询的是不是同一个数据库。</li>
</ol>

<p><strong>老师可能追问：</strong>为什么数据库里要同时存 <code>setting</code> 和 <code>encrypt</code>？</p>
<p><strong>可以回答：</strong><code>setting</code> 里有算法和盐值，登录时必须用同一个 <code>setting</code> 对输入密码再加密，才能得到和注册时一样的结果。<code>encrypt</code> 是真正用于比较的加密结果。只存 <code>encrypt</code> 不存 <code>setting</code>，登录时就不知道该用哪个盐值重新计算；只存 <code>setting</code> 没有 <code>encrypt</code>，也没法判断密码是否正确。</p>

<p><strong>老师可能追问：</strong>用户名失焦检测是不是也检查密码？</p>
<p><strong>可以回答：</strong>不是。用户名失焦检测只发 <code>MSG_USER_EXISTS_REQ</code>，服务器只查用户名是否存在，不需要密码，也不产生登录状态。真正登录仍然要走 <code>MSG_LOGIN_REQ</code>，并在服务器端完成密码加密比对和 token 生成。</p>

<p><strong>你可以这样总结：</strong> 二期的重点不是简单做一个登录窗口，而是把用户体系放在服务器端完成。客户端提交信息，服务器查库、加密、比对、生成 token，数据库只保存 <code>setting</code> 和 <code>encrypt</code>，不保存明文密码。</p>
</div>

<div style="border-left: 6px solid #d93025; background: #fff1f0; padding: 12px 16px; margin: 14px 0;">
<strong style="color:#d93025; font-size: 18px;">注意点 3：网络请求不要阻塞 Qt 主线程</strong>

<p><strong>为什么这个点很重要：</strong></p>
<p>三期加入实时视频和云台控制以后，客户端不再只是点一下登录按钮，而是要持续播放视频、响应按钮、刷新列表、发送云台命令。Qt 程序的主线程负责界面事件循环，如果把网络请求、摄像头 HTTP 请求、服务器等待响应这些耗时操作放到主线程里执行，界面就会没有机会刷新，看起来就是“卡死”。</p>
<p>你前面遇到的云台控制卡死，本质上就是这个问题：摄像头地址不可达、网络慢或请求超时时，如果同步等待放在 UI 主线程，窗口就会停止响应。现在改成异步请求后，界面可以继续处理事件，按钮也能在请求结束后恢复。</p>

<p><strong>需要重点注意：</strong></p>
<ul>
<li>Qt 主线程主要负责显示界面和处理点击、输入、焦点变化等事件。</li>
<li>网络请求可能因为服务器端口、防火墙、摄像头地址、RTSP 流、HTTP 接口等原因变慢或超时。</li>
<li>用户名失焦检测、服务器云台转发这类请求可以放到 <code>QtConcurrent::run</code> 后台执行。</li>
<li>客户端直连摄像头 HTTP API 可以使用 <code>QNetworkAccessManager</code> 的异步请求。</li>
<li>后台线程里不能直接乱改 UI，应该通过 Qt 的事件机制回到主线程更新提示、按钮状态和控制台输出。</li>
<li>发送云台命令时要临时禁用按钮，请求结束后再恢复，避免用户连续点击造成请求堆积。</li>
</ul>

<p><strong>对着代码怎么看：</strong></p>
<ul>
<li><code>client/src/LoginDialog.cpp:27</code>：给用户名输入框安装事件过滤器，用于监听焦点离开。</li>
<li><code>client/src/LoginDialog.cpp:68</code>：捕获 <code>QEvent::FocusOut</code>，说明用户离开用户名输入框。</li>
<li><code>client/src/LoginDialog.cpp:124</code>：用户名检测通过 <code>QtConcurrent::run</code> 放到后台线程发送请求。</li>
<li><code>client/src/LoginDialog.cpp:131</code>：后台请求发送 <code>MSG_USER_EXISTS_REQ</code>，超时时间设置为 1500 毫秒，避免长时间等待。</li>
<li><code>client/src/MainWindow.cpp:33</code>：创建 <code>QNetworkAccessManager</code>，用于客户端直连摄像头 HTTP API。</li>
<li><code>client/src/MainWindow.cpp:309</code>：<code>sendPtz()</code> 统一处理云台按钮点击。</li>
<li><code>client/src/MainWindow.cpp:333</code>：<code>sendPtzViaCamera()</code> 走摄像头 HTTP 异步请求。</li>
<li><code>client/src/MainWindow.cpp:365</code>：<code>sendPtzViaServer()</code> 走服务器转发，并用 <code>QtConcurrent::run</code> 放到后台线程。</li>
<li><code>client/src/MainWindow.cpp:402</code>：<code>setPtzButtonsEnabled()</code> 控制云台按钮启用和禁用。</li>
<li><code>server/src/Services.cpp:186</code>：服务器端 <code>ptzControl()</code> 调用摄像头 HTTP 接口时也设置了超时时间，避免服务器长期阻塞。</li>
</ul>

<p><strong style="color:#d93025;">出错后的直接后果：</strong></p>
<ul>
<li>如果在 UI 线程里同步等待服务器响应，登录窗口或主窗口会短时间无响应。</li>
<li>如果摄像头 HTTP 地址不可达，同步云台请求会让按钮点击后卡几秒，甚至像程序死了一样。</li>
<li>如果连续点击云台按钮但没有禁用按钮，请求会排队堆积，最后方向控制可能延迟执行或乱序执行。</li>
<li>如果后台线程直接更新 UI，可能出现偶发崩溃、界面不刷新、提示文字错乱等问题。</li>
<li>如果没有设置超时，请求可能一直等待，服务器线程或客户端线程都会被拖住。</li>
</ul>

<p><strong>排查时按这个顺序：</strong></p>
<ol>
<li>先判断是“界面卡死”还是“功能失败”。界面还能动但云台无效，多半是接口或地址问题；界面完全不动，优先怀疑主线程被阻塞。</li>
<li>看点击云台后控制台输出的 URL、direction、HTTP 状态码，确认到底是直连摄像头还是走服务器转发。</li>
<li>如果是直连摄像头，检查客户端 Windows 是否能访问摄像头的 <code>http_base</code> 地址。</li>
<li>如果是服务器转发，检查服务器是否能访问摄像头地址。公网服务器通常访问不到家里或实验室的 <code>192.168.x.x</code> 局域网摄像头。</li>
<li>如果按钮一直灰着，检查请求完成回调有没有执行，是否在失败分支里也调用了恢复按钮状态的逻辑。</li>
<li>如果用户名失焦检测慢，检查服务器端口是否通、<code>MSG_USER_EXISTS_REQ</code> 是否被服务器收到、1500 毫秒超时是否太短。</li>
</ol>

<p><strong>老师可能追问：</strong>为什么云台控制要区分客户端直连和服务器转发？</p>
<p><strong>可以回答：</strong>因为摄像头通常在局域网，比如 <code>192.168.6.100</code>。Windows 客户端和摄像头在同一个局域网时，可以直接访问摄像头 HTTP API；但云服务器一般访问不到这个内网地址，所以服务器转发不一定能成功。项目里保留两条路径，是为了适配不同部署环境。</p>

<p><strong>老师可能追问：</strong>为什么按钮点击后要先禁用再恢复？</p>
<p><strong>可以回答：</strong>云台请求是网络操作，可能需要几百毫秒甚至几秒。发送期间禁用按钮可以避免用户连续点击产生大量重复请求，也能让界面明确表示“命令正在发送”。请求结束后再恢复按钮，用户体验更稳定。</p>

<p><strong>你可以这样总结：</strong> Qt 客户端的核心原则是：界面主线程只管交互和刷新，耗时网络请求放到异步或后台线程。这样登录检测、摄像头列表、云台控制、HTTP 转发即使遇到网络延迟，也不会把整个窗口卡住。</p>
</div>
