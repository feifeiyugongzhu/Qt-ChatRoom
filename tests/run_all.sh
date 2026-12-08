#!/usr/bin/env bash
# 五个测试用例，对应实验报告“测试结果”一节。
# 用法：先编译好工程（build/server/release/chatserver.exe 与 build/client/release/chatclient.exe），
# 再执行 bash tests/run_all.sh ，截图和日志会输出到 shots/ 目录。
# 脚本里的命令行参数等价于手动开窗口、点按钮、敲回车。

ROOT=$(cd "$(dirname "$0")/.." && pwd)
SERVER="$ROOT/build/server/release/chatserver.exe"
CLIENT="$ROOT/build/client/release/chatclient.exe"
SHOTS="$ROOT/shots"
mkdir -p "$SHOTS"

# 用例一：3 个客户端同时在线，群广播 + 私聊中转
case1() {
    local port=8921
    rm -f "$SHOTS/case1.log"
    "$SERVER" --auto --port $port --log "$SHOTS/case1.log" \
              --shot "$SHOTS/server_3clients.png" --shot-at 13500 &
    sleep 1.2
    "$CLIENT" --name 张三 --auto --port $port \
              --send-at 3000:大家好，我是张三 \
              --send-at 7000:今晚八点一起过一遍实验四 \
              --shot "$SHOTS/client_zhangsan.png" --shot-at 10000 --quit-at 15000 &
    sleep 0.8
    "$CLIENT" --name 李四 --auto --port $port \
              --send-at 4500:收到，我这边已经连上了 \
              --private-at 8000:张三:这条是私聊，只有你能看到 --quit-at 15000 &
    sleep 0.8
    "$CLIENT" --name 王五 --auto --port $port \
              --send-at 6000:我是第三个客户端，广播能收到 \
              --shot "$SHOTS/client_wangwu.png" --shot-at 11000 --quit-at 15000 &
    wait
    echo "=== 用例一日志 ==="
    cat "$SHOTS/case1.log"
}

# 用例二：主动退出 + 进程被强制结束（异常断开），看用户列表怎么变
case2() {
    local port=8922
    rm -f "$SHOTS/case2.log"
    "$SERVER" --auto --port $port --log "$SHOTS/case2.log" \
              --shot "$SHOTS/server_exit.png" --shot-at 14000 &
    sleep 1.2
    "$CLIENT" --name 张三 --auto --port $port --send-at 3000:我在，等你们 \
              --shot "$SHOTS/client_exit.png" --shot-at 12000 --quit-at 15000 &
    sleep 0.8
    "$CLIENT" --name 李四 --auto --port $port --send-at 3500:我先退一下，等下再进来 --quit-at 5000 &
    sleep 0.6
    "$CLIENT" --name 王五 --auto --port $port --send-at 4000:我这边也在 &
    local pid=$!
    sleep 4.5
    kill -9 $pid 2>/dev/null          # 直接杀掉进程，不走 logout，模拟异常断开
    wait
    echo "=== 用例二日志 ==="
    cat "$SHOTS/case2.log"
}

# 用例三：服务器运行中被关闭，客户端要给出提示
case3() {
    local port=8923
    rm -f "$SHOTS/case3.log"
    "$SERVER" --auto --port $port --log "$SHOTS/case3.log" \
              --shot "$SHOTS/server_close.png" --shot-at 5000 &
    sleep 1.2
    "$CLIENT" --name 赵六 --auto --port $port \
              --send-at 2000:我先发一条，然后把服务器关掉 \
              --shot "$SHOTS/client_disconnect.png" --shot-at 7000 &
    wait
    echo "=== 用例三日志 ==="
    cat "$SHOTS/case3.log"
}

# 用例四：连不上服务器时的提示
case4() {
    rm -f "$SHOTS/client_fail.png"
    "$CLIENT" --name 孙七 --auto --port 9999 \
              --shot "$SHOTS/client_fail.png" --shot-at 4000
    echo "=== 用例四：连接被拒绝的提示已截图 ==="
}

# 用例五：三个客户端连续快速各发 10 条，检查广播有没有重复或遗漏
case5() {
    local port=8924
    rm -f "$SHOTS/case5.log"
    "$SERVER" --auto --port $port --log "$SHOTS/case5.log" \
              --shot "$SHOTS/server_burst.png" --shot-at 15000 &
    sleep 1.2
    local name specs i
    for name in 张三 李四 王五; do
        specs=""
        for i in 1 2 3 4 5 6 7 8 9 10; do
            specs="$specs --send-at $((3000 + i * 120)):$name-第${i}条"
        done
        "$CLIENT" --name $name --auto --port $port $specs --quit-at 14000 &
        sleep 0.5
    done
    wait

    echo "=== 用例五统计 ==="
    echo -n "服务器记录的广播条数："
    grep -c "广播" "$SHOTS/case5.log"
    echo -n "去掉重复后剩下的不同消息数："
    grep -o "广播 .*" "$SHOTS/case5.log" | sed 's/^广播 //' | sort -u | wc -l
    echo -n "重复出现的行（应为 0）："
    grep -o "广播 .*" "$SHOTS/case5.log" | sort | uniq -d | wc -l
}

case1
case2
case3
case4
case5
echo "全部用例执行完毕，截图与日志在 $SHOTS"
