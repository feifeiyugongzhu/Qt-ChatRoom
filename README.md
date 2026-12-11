# Qt 多线程聊天室

实验四的工程：一个基于 Qt TCP 通信的多用户聊天室，分服务器和客户端两个子工程，
用 qmake 的 subdirs 模板组织。服务器为每个客户端连接开一条工作线程，
客户端只用一个异步 socket，界面全程不阻塞。

## 目录结构

```
QtChatRoom.pro          subdirs 总工程
common/protocol.h       两端共用的消息格式（长度前缀 + JSON）与消息构造函数
common/uitheme.h        固定浅色配色，保证不同机器上界面一致
common/screenshot.h     调试用：把窗口存成 PNG
server/clientsession.*  一个连接 = 一个工作线程，负责收字节、拆包、回包
server/chatserver.*     业务线程：登录校验、广播、私聊中转、用户列表维护
server/serverwindow.*   服务器界面
server/main.cpp         入口，含 --port/--auto/--log/--shot 命令行参数
client/chatclient.*     客户端通信封装（QTcpSocket + 拆包 + 按类型分发）
client/clientwindow.*   客户端界面
client/main.cpp         入口，含定时发消息、定时退出等自动化参数
```

## 编译

装了 Qt（含 qmake）之后，在工程目录下：

```
mkdir build && cd build
qmake ../QtChatRoom.pro
mingw32-make -j4
```

生成的程序在 `build/server/release/chatserver.exe` 和 `build/client/release/chatclient.exe`。
工程只用了 QTcpServer、QTcpSocket、QThread、QSemaphore 这些从 Qt4 起就有的接口，
Qt 5.12 和 Qt 6 都能编译；本机使用 Qt 6.11.2 + MinGW 13.1 完成。

## 运行

先开服务器，端口默认 8888，点“启动监听”。再开若干个客户端，填昵称、服务器地址
（本机填 127.0.0.1）、端口，点“连接”。双击在线用户列表里的某个名字切到私聊模式，
双击自己的名字回到群聊。

自动化测试用命令行参数，等价于手动操作：

```
chatserver.exe --auto --port 8921 --log server.log --shot server.png --shot-at 13000
chatclient.exe --name 张三 --auto --port 8921 --send-at 3000:大家好 --shot c1.png --shot-at 10000
```

## 消息格式

一条消息是 4 字节大端长度前缀加一段紧凑 JSON，避免 TCP 粘包、半包导致解析错位。
JSON 里的 type 取 login、login_ok、login_fail、chat、private、userlist、system、logout 之一，
群聊消息带 from、text、time，私聊消息多一个 to，用户列表消息带 count 和 users 数组。

## 线程模型

服务器主线程只跑业务，不碰 socket。`ChatServer::incomingConnection` 拿到连接描述符后
交给 `ClientSession`，后者把自己移进新建的 QThread，socket 也在那个线程里创建
（QTcpSocket 用过之后不能再跨线程移动，所以必须在工作线程里建）。

工作线程收满一条消息就发 `packetReceived` 信号，跨线程的队列连接把它送回主线程处理；
要往某个客户端发数据时，主线程调用 `ClientSession::post`，用 `Qt::QueuedConnection`
把写操作排到对方线程，绝不在别的线程直接写 socket。

用户表只在主线程里改，所以不需要锁；唯一需要同步的是在线人数额度，用 `QSemaphore` 计数，
登录时 tryAcquire、断开时 release，满了就回 login_fail。

## 录屏演示

`tests/record_demo.bat` 双击就能录一段 30 秒的运行视频：先调 ffmpeg 抓桌面，再按剧本拉起
服务器和三个客户端，窗口自动摆成两行两列（用 `--pos`、`--size` 指定位置和尺寸）。

时间线大致是：1 秒开服务器，2 到 4 秒三个客户端依次连进来，6 到 14 秒互相发群消息并走一轮
私聊，18 秒李四主动点断开，22 秒王五的进程被强杀（模拟异常断开），23 秒王五重开客户端连回来，
27 秒服务器停止监听，客户端提示连接已断开。录像输出到 `demo/chatroom-demo.mp4`。

脚本里的窗口坐标是按 1920×1080、150% 缩放算的；换分辨率的话改脚本开头的四个 POS/SIZE 变量。
找不到 ffmpeg 时，把路径填到脚本里的 `FF` 变量，或者先 `export FFMPEG=<路径>`。

