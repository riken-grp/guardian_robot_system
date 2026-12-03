#!/bin/bash

# マイクの PulseAudio の source 名（~/indy.env の MIC_SOURCE。未設定の場合は下の値）
SOURCE=${MIC_SOURCE:-alsa_input.usb-SiF_RASP-ZX__16ch__3339_v10b-00.multichannel-input}

pacmd set-default-source "$SOURCE"
pactl set-source-volume "$SOURCE" $1
