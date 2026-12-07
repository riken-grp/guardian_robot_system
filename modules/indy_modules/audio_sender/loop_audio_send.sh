#!/bin/bash

PROGRAM="./bin/pa_send_audio"
# 送り先は環境変数 AUDIO_SEND_HOST（必須）と AUDIO_SEND_PORT（既定 5660）で指定する
REMOTE="${AUDIO_SEND_HOST:?AUDIO_SEND_HOST is not set. e.g. export AUDIO_SEND_HOST=<receiver address>}"
PORT="${AUDIO_SEND_PORT:-5660}"
DEVICE="alsa_output.usb-MosArt_MosArt_USB_Audio_Device-00.analog-stereo.monitor"

# Check if the program exists and is executable
if [ ! -x "$PROGRAM" ]; then
    echo "Error: Program '$PROGRAM' does not exist or is not executable." >&2
    echo "If not compiled, compile with 'gcc -o bin/pa_send_audio src/pa_send_audio.c -lpulse-simple -lpulse'"
    exit 1
fi

# Infinite loop and waits for 5 secs
while true; do
    "$PROGRAM" "$REMOTE" "$PORT" "$DEVICE"
    echo "Audio send exited/failed. Restarting in 5 seconds..."
    sleep 5
done

