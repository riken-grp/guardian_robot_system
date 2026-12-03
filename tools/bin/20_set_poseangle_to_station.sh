#!/usr/bin/bash
# ロボットの現在位置を、充電ステーションの位置（~/indy.env の STATION_POSE）に設定する

source "$(dirname "$(readlink -f "$0")")/tools/pose.sh"
load_pose STATION_POSE || exit 1

ros2 topic pub /$ROBOT_NAME/rover/set_initialpose common_msgs/msg/PoseAngle "header:
    stamp:
        sec: 0
        nanosec: 0
    frame_id: ''
position:
    x: ${POSE_X}
    y: ${POSE_Y}
    z: 0.0
angle: ${POSE_YAW}" -1
