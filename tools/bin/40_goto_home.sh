#!/bin/bash
# ホーム（~/indy.env の STATION_POSE から、向きの方向へ 0.5m 進んだ位置）へ移動する

source "$(dirname "$(readlink -f "$0")")/tools/pose.sh"
load_home_pose || exit 1

ros2 topic pub --once /$ROBOT_NAME/rover/goal_pose geometry_msgs/msg/PoseStamped "
header:
  frame_id: 'map'
pose:
  position:
    x: ${POSE_X}
    y: ${POSE_Y}
    z: 0.0
  orientation:
    x: 0.0
    y: 0.0
    z: ${POSE_QZ}
    w: ${POSE_QW}
"
