#!/bin/bash
# bluetooth-specific, more brute-force version of audio_output.py set
#set -x
PACTL_DEVICE=$1
if [ -z "$PACTL_DEVICE" ]; then
	echo "no device parameter given, use one of the following:"
	./scripts/audio_output.py list | awk 'match($0, /(.*),.*/, arr) {print arr[1]}'
else
	# check for bluetooth
	REGEX="^bluez_sink\.([0-9A-F_]+)\.a2dp_sink"
	if [[ $PACTL_DEVICE =~ $REGEX ]]; then
		# we need to do fancy stuff

		echo "reset bluetooth service"
		sudo systemctl restart bluetooth.service

		echo "wait"
		sleep 5

		BT_DEVICE=$(echo ${BASH_REMATCH[1]} | sed -r 's/_/:/g')
		echo "connect: ${BT_DEVICE}"
		bluetoothctl connect ${BT_DEVICE}

		echo "wait again"
		sleep 5
	fi

	echo "set default: ${PACTL_DEVICE}"
	pactl set-default-sink ${PACTL_DEVICE} 2> /dev/null
fi
