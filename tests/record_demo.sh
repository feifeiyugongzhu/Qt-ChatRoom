#!/bin/bash
# 实验四：一键录屏脚本
#
# 干的事：用 ffmpeg 抓桌面 → 拉起服务器和三个客户端（自动摆成两行两列）→
# 按剧本聊天、私聊、主动退出、强杀进程 → 关服务器 → 到点停止录像。
# 全程约 30 秒，视频输出到 demo/chatroom-demo.mp4。
#
# 双击 tests/record_demo.bat 即可，不用手动开窗口。
# 也可以用命令行：bash tests/record_demo.sh

set -u

ROOT="$(cd "$(dirname "$0")/.." && pwd -W)"
PORT=8988
DURATION=30                      # 录像总时长（秒）

DEMO="$ROOT/demo"
RAW="$DEMO/chatroom-demo.raw.mp4"
FINAL="$DEMO/chatroom-demo.mp4"
SRVLOG="$DEMO/demo_server.log"

export PATH="/d/qt/6.11.2/mingw_64/bin:/d/qt/Tools/mingw1310_64/bin:$PATH"

S="$ROOT/build/server/release/chatserver.exe"
C="$ROOT/build/client/release/chatclient.exe"

# 四个窗口的位置和尺寸（逻辑像素，按 1280x720 的可用桌面算的，屏幕 1920x1080 + 150% 缩放）
SRV_POS="0,0";     SRV_SIZE="640x310"
A_POS="650,0";     A_SIZE="616x310"
B_POS="0,345";     B_SIZE="640x310"
C_POS="650,345";   C_SIZE="616x310"

mkdir -p "$DEMO"
fail() { echo "[错误] $*"; exit 1; }

# ---------- 一、前置检查 ----------
[ -x "$S" ] || fail "没找到服务器程序：$S（先在 build 目录 qmake && mingw32-make）"
[ -x "$C" ] || fail "没找到客户端程序：$C"

FF="${FFMPEG:-}"
if [ -z "$FF" ]; then
    for p in "/d/FormatFactory_143659/格式工厂FormatFactory-5.17.0-x64-Modified/FormatFactory/ffmpeg.exe" \
             "/c/Program Files/ffmpeg/bin/ffmpeg.exe" \
             "/d/proteus 8.17软件安装汉化/Proteus 8 Professional/BIN/ffmpeg.exe"; do
        if [ -x "$p" ]; then FF="$p"; break; fi
    done
fi
[ -n "$FF" ] && [ -x "$FF" ] || fail "没找到 ffmpeg，请在脚本开头把 FF 改成 ffmpeg.exe 的实际路径"

# 清掉上一次没退干净的进程，免得端口被占
taskkill //F //IM chatserver.exe >/dev/null 2>&1 || true
taskkill //F //IM chatclient.exe >/dev/null 2>&1 || true
rm -f "$RAW" "$FINAL" "$SRVLOG"

echo "工程目录：$ROOT"
echo "录屏工具：$FF"

# 抓一帧看看桌面分辨率，尺寸对不上就提前说一声
"$FF" -hide_banner -loglevel error -f gdigrab -i desktop -frames:v 1 -y "$DEMO/_probe.png" >/dev/null 2>&1
SIZE=$("$FF" -hide_banner -i "$DEMO/_probe.png" 2>&1 | grep -oE "[0-9]{3,4}x[0-9]{3,4}" | head -1)
rm -f "$DEMO/_probe.png"
echo "桌面分辨率：${SIZE:-未知}"
if [ "$SIZE" != "1920x1080" ]; then
    echo "[注意] 窗口位置是按 1920x1080 写的，别的分辨率可能超出屏幕，"
    echo "       要改的话动脚本开头的四个 POS/SIZE 变量。"
fi

# ---------- 二、开始录像 ----------
echo ">>> 开始录像，${DURATION} 秒后自动结束。这期间别动鼠标键盘。"
"$FF" -hide_banner -loglevel warning -f gdigrab -framerate 25 -i desktop \
      -c:v libx264 -preset veryfast -crf 20 -pix_fmt yuv420p \
      -t "$DURATION" -movflags +faststart -y "$RAW" > "$DEMO/ffmpeg.log" 2>&1 &
FFPID=$!

START=$(date +%s)
wait_until() {                   # 等到录制开始后的第 N 秒（N 可以带小数）
    local target=$1 now
    while :; do
        now=$(( $(date +%s) - START ))
        awk -v n="$now" -v t="$target" 'BEGIN { exit !(n >= t) }' && break
        sleep 0.3
    done
}

# ---------- 三、按剧本演 ----------
#   1 秒   开服务器（27 秒时它自己停止监听，窗口留着）
#   2 秒   张三 进来
#   3 秒   李四 进来
#   4 秒   王五 进来
#   6 秒起 三个人依次说话，王五和 张三 之间走一轮私聊
#  17 秒   李四 主动点断开（窗口留着，能看到聊天记录还在）
#  22 秒   王五 被强制结束，模拟异常断开
#  23 秒   王五 重新起一个客户端连回来
#  27 秒   服务器停止监听，剩下的人看到连接断开
wait_until 1
"$S" --auto --port "$PORT" --log "$SRVLOG" \
     --pos "$SRV_POS" --size "$SRV_SIZE" --stop-at 26000 &
SRVPID=$!

wait_until 2
"$C" --name 张三 --auto --port "$PORT" --pos "$A_POS" --size "$A_SIZE" \
     --send-at "4000:大家好，我是张三，看看能收到不" \
     --send-at "7000:再发一条，验证广播是实时转发的" \
     --private-at "12000:王五:王五，这条只有你能看到" &
P_ZHANG=$!

wait_until 3
"$C" --name 李四 --auto --port "$PORT" --pos "$B_POS" --size "$B_SIZE" \
     --send-at "3500:我是李四，已经进来了" \
     --logout-at 15000 &
P_LI=$!

wait_until 4
"$C" --name 王五 --auto --port "$PORT" --pos "$C_POS" --size "$C_SIZE" \
     --send-at "4000:王五报到，三个人都到齐了" \
     --private-at "7500:张三:收到，我单独回你一句" &
P_WANG=$!

wait_until 17
echo ">>> 李四已经自己点断开退了（客户端 --logout-at 15000）"

wait_until 22
echo ">>> 强制结束 王五 的进程，模拟异常断开"
kill -9 $P_WANG 2>/dev/null || true

wait_until 23.5
echo ">>> 王五 重新起一个客户端，验证掉线后能重新连回来"
"$C" --name 王五 --auto --port "$PORT" --pos "$C_POS" --size "$C_SIZE" \
     --send-at "2000:刚才进程被杀了，我重新连回来了" &
P_WANG2=$!

wait_until 27
echo ">>> 服务器到点自动停止监听，客户端应当提示连接已断开"

# ---------- 四、收尾 ----------
wait $FFPID                    # 录像按 -t 30 自己停，等它写完文件
kill -9 $P_ZHANG $P_LI $P_WANG2 $SRVPID 2>/dev/null || true
wait 2>/dev/null

if [ -f "$RAW" ]; then
    mv -f "$RAW" "$FINAL"
    echo "=== 录像完成 ==="
    ls -lh "$FINAL"
else
    echo "[失败] 没生成视频，看 demo/ffmpeg.log"
fi

echo "服务器日志：$SRVLOG"
[ -f "$SRVLOG" ] && tail -n 12 "$SRVLOG"
