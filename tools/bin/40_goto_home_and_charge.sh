#!/bin/bash
# ホーム（~/indy.env の STATION_POSE から、向きの方向へ 0.5m 進んだ位置）へ移動してから、
# 充電ステーションへの自動ドッキングを行う。
# ホームへは、ホームから向きの方向へ APPROACH_DIST [m] 進んだ点を経由して移動する。

source "$(dirname "$(readlink -f "$0")")/tools/pose.sh"
load_home_pose || exit 1

APPROACH_DIST=0.9
read -r AX AY <<< "$(awk -v x="$POSE_X" -v y="$POSE_Y" -v yaw="$POSE_YAW" -v d="$APPROACH_DIST" \
    'BEGIN { printf "%.3f %.3f", x + d * cos(yaw), y + d * sin(yaw) }')"

echo "Sending navigation goal..."

# 注意: orientation の z、w には quaternion の成分（z = sin(yaw/2)、w = cos(yaw/2)）を指定する。
#       yaw [rad] の値を z、w にそのまま入れてはいけない（向きが不正になり、正しく移動しない）。
#       POSE_QZ、POSE_QW は tools/pose.sh の load_pose が STATION_POSE の yaw から計算する。
ros2 action send_goal \
  /$ROBOT_NAME/navigate_to_pose \
  nav2_msgs/action/NavigateToPose \
  "{
    pose: {
      header: {frame_id: 'map'},
      pose: {
        position: {x: ${AX}, y: ${AY}, z: 0.0},
        orientation: { z: ${POSE_QZ}, w: ${POSE_QW} }
      }
    }
  }" \
  --feedback

# 注意: orientation の z、w には quaternion の成分を指定する（yaw [rad] をそのまま入れない）。
RESULT=$(ros2 action send_goal \
  /$ROBOT_NAME/navigate_to_pose \
  nav2_msgs/action/NavigateToPose \
  "{
    pose: {
      header: {frame_id: 'map'},
      pose: {
        position: {x: ${POSE_X}, y: ${POSE_Y}, z: 0.0},
        orientation: { z: ${POSE_QZ}, w: ${POSE_QW} }
      }
    }
  }" \
  --feedback)

echo "$RESULT"


RESULT=$(ros2 action send_goal \
  /$ROBOT_NAME/navigate_to_charge \
  nav2_msgs/action/NavigateToPose \
  "{}" \
  --feedback)

echo "$RESULT"

# ros2 action send_goal は、ゴールが中断(ABORTED)されても終了コード 0 で終わるため、表示された結果で判定する
if grep -q "Goal finished with status: SUCCEEDED" <<< "$RESULT"; then
	python3 ${GUARDIAN_ROBOT_PATH}/tools/bin/41_say_something.py バッテリー充電開始
else
	python3 ${GUARDIAN_ROBOT_PATH}/tools/bin/41_say_something.py バッテリー充電失敗
fi

