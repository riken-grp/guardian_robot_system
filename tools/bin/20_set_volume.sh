#!/bin/bash

SCRIPT_DIR=$(cd "$(dirname "$0")" && pwd)
PLAY_WAV=${2:-on}
# スピーカーの PulseAudio の sink 名（~/indy.env の SPEAKER_SINK。未設定の場合は下の値）
SINK=${SPEAKER_SINK:-alsa_output.usb-0c76_USB_PnP_Audio_Device-00.analog-stereo}

echo "default_device (before):"
pactl get-default-sink

echo ""
echo "available devices:"
pactl list short sinks | awk '{print $2}'

pacmd set-default-sink "$SINK"
pactl set-sink-volume "$SINK" $1

echo ""
echo "set_device:"
pactl get-default-sink

if [ "$PLAY_WAV" = "on" ]; then
	paplay "$SCRIPT_DIR/tools/volume_check.wav"
fi
