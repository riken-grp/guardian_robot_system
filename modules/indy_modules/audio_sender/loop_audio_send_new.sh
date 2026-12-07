#!/bin/bash

# 送り先は環境変数 AUDIO_SEND_HOST（必須）と AUDIO_SEND_PORT（既定 5660）で指定する
REMOTE="${AUDIO_SEND_HOST:?AUDIO_SEND_HOST is not set. e.g. export AUDIO_SEND_HOST=<receiver address>}"
PORT="${AUDIO_SEND_PORT:-5660}"

# Infinite loop and waits for 5 secs
while true; do
    parec --format=s16le --channels=1 --rate=16000 --raw --latency=1 --process-time=320 --device=alsa_output.usb-MosArt_MosArt_USB_Audio_Device-00.analog-stereo.monitor | dd bs=320 | nc "$REMOTE" "$PORT"
    echo "Audio send exited/failed. Restarting in 5 seconds..."
    sleep 5
done

