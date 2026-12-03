#!/bin/bash
# 地図上の姿勢を表す環境変数（"x y yaw"。x, y は map 座標 [m]、yaw は向き [rad]）を読み込む関数。
# 使い方: source このファイル; load_pose STATION_POSE || exit 1
# 成功すると POSE_X、POSE_Y、POSE_YAW と、yaw の quaternion の成分 POSE_QZ、POSE_QW を設定する。
# load_home_pose は、ホーム（STATION_POSE から向きの方向へ HOME_OFFSET [m] 進んだ位置。向きは同じ）を同じ変数に設定する。

HOME_OFFSET=0.5

load_pose() {
    local name=$1
    local value=${!1}
    local extra
    if [ -z "$value" ]; then
        echo "error: $name is not set. set \"x y yaw\" (map x[m] y[m] yaw[rad]) in ~/indy.env" >&2
        return 1
    fi
    read -r POSE_X POSE_Y POSE_YAW extra <<< "$value"
    local num='^-?[0-9]+([.][0-9]+)?$'
    if [[ ! $POSE_X =~ $num || ! $POSE_Y =~ $num || ! $POSE_YAW =~ $num || -n $extra ]]; then
        echo "error: $name must be \"x y yaw\" (map x[m] y[m] yaw[rad]). got: \"$value\"" >&2
        return 1
    fi
    read -r POSE_QZ POSE_QW <<< "$(awk -v yaw="$POSE_YAW" 'BEGIN { printf "%.4f %.4f", sin(yaw / 2), cos(yaw / 2) }')"
}

load_home_pose() {
    load_pose STATION_POSE || return 1
    read -r POSE_X POSE_Y <<< "$(awk -v x="$POSE_X" -v y="$POSE_Y" -v yaw="$POSE_YAW" -v d="$HOME_OFFSET" \
        'BEGIN { printf "%.3f %.3f", x + d * cos(yaw), y + d * sin(yaw) }')"
}
