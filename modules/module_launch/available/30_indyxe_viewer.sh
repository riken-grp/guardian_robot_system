#!/bin/bash
# ロボットの状態表示・操作画面(indyxe_viewer)を、サーバマシンのコンテナ(apptainer)内で起動する。
# ロボット名・MongoDB(ロボットDB)の接続先・ROSドメインは ~/indy.env の値を使う。
# 画面は http://<このマシン>:<INDYXE_VIEWER_PORT>/ で開く(認証なし。信頼できるネットワーク内でのみ使用すること)。
# viewer は ~/indy.env(サーバマシンのアカウント)ごとに1つ起動する。1台のサーバマシンの複数のアカウントで起動する場合は、
# アカウントごとに INDYXE_VIEWER_PORT を別の値にする。
# 依存パッケージ(.venv)は、コンテナ内で uv sync して作っておく(docs/手順書/サーバマシン構築.md 参照)。

SLEEP_SEC=5

filename=$(basename "$0" .sh)
tmux_sessions=$(tmux ls 2>/dev/null | cut -d':' -f1)

# MongoDBの接続先は引数、無ければ環境変数から取得する
MONGO_URI=${1:-$MONGO_URI}
MONGO_PORT=${2:-$MONGO_PORT}

: "${GUARDIAN_ROBOT_PATH:?GUARDIAN_ROBOT_PATH is not set. e.g. export GUARDIAN_ROBOT_PATH=<guardian_robot_system path>}"
: "${ROBOT_NAME:?ROBOT_NAME is not set. e.g. export ROBOT_NAME=<robot name>}"
: "${MONGO_URI:?MONGO_URI is not set. e.g. export MONGO_URI=<hostname>}"
: "${MONGO_PORT:?MONGO_PORT is not set. e.g. export MONGO_PORT=9110}"

# Webページのポート番号(未設定の場合は8000)と、main.py に追加で渡すオプション(任意。e.g. "--battery-qos sensor_data")
INDYXE_VIEWER_PORT=${INDYXE_VIEWER_PORT:-8000}
INDYXE_VIEWER_OPTS=${INDYXE_VIEWER_OPTS:-}

CONTAINER_IMAGE=$GUARDIAN_ROBOT_PATH/setup/container_image/ros2_12-6-3_on_server.sif
VIEWER_DIR=$GUARDIAN_ROBOT_PATH/modules/indy_modules/indyxe_viewer

if echo "$tmux_sessions" | grep -q "^$filename$"; then
    echo "$filename" already exists
    exit 0
fi

command -v apptainer >/dev/null || { echo "apptainer is not installed. see docs/手順書/サーバマシン構築.md" >&2; exit 1; }
[ -f "$CONTAINER_IMAGE" ] || { echo "container image not found: $CONTAINER_IMAGE" >&2; exit 1; }
# コンテナには uv が入っていないため、ホストの uv を絶対パスで渡す($HOME はコンテナにマウントされる)
UV_BIN=$(command -v uv) || { echo "uv is not installed. see docs/手順書/サーバマシン構築.md" >&2; exit 1; }
[ -d "$VIEWER_DIR/.venv" ] || { echo "$VIEWER_DIR/.venv not found. run 'uv sync' in the container first (see docs/手順書/サーバマシン構築.md)" >&2; exit 1; }

# 同じマシンの別のアカウントの viewer などが同じポートを使っている場合は起動しない
if ss -Hltn "sport = :$INDYXE_VIEWER_PORT" 2>/dev/null | grep -q .; then
    echo "port $INDYXE_VIEWER_PORT is already in use. set another INDYXE_VIEWER_PORT in ~/indy.env" >&2
    exit 1
fi

echo "$filename" is launching... "(port: $INDYXE_VIEWER_PORT)"
tmux new -d -s $filename apptainer exec $CONTAINER_IMAGE \
                                    bash -c "\
                                    source ~/indy.env;
                                    source /opt/ros/humble/setup.bash;
                                    source $GUARDIAN_ROBOT_PATH/ros2_ws/install/setup.bash;
                                    cd $VIEWER_DIR;
                                    $UV_BIN run --frozen main.py --robot $ROBOT_NAME --web-port $INDYXE_VIEWER_PORT --db-host $MONGO_URI --db-port $MONGO_PORT $INDYXE_VIEWER_OPTS"
echo "sleep: $SLEEP_SEC [s]"
sleep $SLEEP_SEC
if tmux has-session -t "$filename" 2>/dev/null; then
    echo "$filename" started
else
    echo "$filename" stopped right after launch. run the command in the script in a terminal to see the error >&2
    exit 1
fi
