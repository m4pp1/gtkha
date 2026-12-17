#!/bin/bash
# setup, see: src/Modules/VoiceInput/README.md
cd "$(dirname "$0")"

# check device specified (mandatory)
if [ -n "$1" ]; then
	DEVICE=$1
else
	# card ids: pactl list short sources | awk '{ print $2 }'
	echo "no device specified, eg. alsa-input...yada..."
	exit 1
fi

# check for server
SERVER_ARG=
if [ -n "$2" ]; then
	SERVER_ARG="--server $2"
fi

OUT_WAV=/tmp/output.wav
OUT_TXT=/tmp/output.txt

# empty output, so last line this script outputs will either be valid output or a blank line
rm ${OUT_TXT} ${OUT_WAV} 2> /dev/null

echo "recording"
# https://digitalcardboard.com/blog/2009/08/25/the-sox-of-silence/comment-page-2/
# silence [-l] above-periods [duration threshold[d|%] [below-periods duration threshold[d|%]]
#sox -t alsa ${DEVICE} ${OUT_WAV} silence 0 1 2.0 1% 2>&1
# forcing output through PULSE_SOURCE works here
# or 'sudo apt install libsox-fmt-pulse' then use sox with -t pulseaudio ${DEVICE}
PULSE_SOURCE=${DEVICE} sox -t alsa default ${OUT_WAV} trim 0 5 2>&1
RET=$?

if [ -f ${OUT_WAV} ]; then
	echo "transcribing"
	# create a venv: python3 -m venv /home/mappy/vosk
	# populate it: ~/vosk/bin/pip3 install vosk
	~/vosk/bin/vosk-transcriber ${SERVER_ARG} -i ${OUT_WAV} -o ${OUT_TXT}
	RET=$?
fi

echo "output"
if [ -f ${OUT_TXT} ] && [ -s ${OUT_TXT} ]; then
	# file exists and is not empty
	cat ${OUT_TXT}
else
	# write a blank line
	echo
fi

# exit with preserved return value
exit ${RET}
