#!/bin/bash
# マイクアレイの音声と人認識用LiDARから、話者ごとの発話区間を切り出すノード群(ssl_system)を起動する。
# 音源定位(localizer_node)、人追跡(tracker_node)、カメラの人物との統合(camera_person_adapter_node)、
# 音源分離(separator_node)、話者ID付与(speaker_id_node)、話者の顔の対応付け(speaker_face_node)を起動し、
# recog/ssl/identified_speech_segments をサーバの音声認識(50_grsrv_ros_asr)へ渡す。
# サーバの音声認識の結果(recog/ssl/asr/analyzed)を asr/meta_data の形式に変換して配信する(asr_relay_node)。
# マイクの音声は 05_indyXe_microphone_array が配信する audio/multichannel を使う
# (10_indyXe_mic2sock_16ch を使う構成では使用しない)。

SLEEP_SEC=1

filename=$(basename "$0" .sh)
tmux_sessions=$(tmux ls 2>/dev/null | cut -d':' -f1)

: "${ROBOT_NAME:?ROBOT_NAME is not set. e.g. export ROBOT_NAME=<robot name>}"

if echo "$tmux_sessions" | grep -q "^$filename$"; then
    echo "$filename" already exists
else
    echo "$filename" is launching...
    tmux new -d -s $filename bash -c "source $GUARDIAN_ROBOT_PATH/ros2_ws/install/setup.bash;
                                        ros2 launch ssl_bringup ssl_system.launch.py"
    echo "sleep: $SLEEP_SEC [s]"
    sleep $SLEEP_SEC
    echo "$filename" started
fi
