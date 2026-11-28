#!/bin/bash
cd "$(dirname "$0")"

OUT_WAV=/tmp/output.wav
OUT_TXT=/tmp/output.txt

# empty output, so last line this script outputs will either be valid output or a blank line
rm ${OUT_TXT}

echo "recording"
# TODO: read card id from modules.ini and pass into this script
# card ids: aplay -L
DEVICE=plughw:CARD=S3,DEV=0
# https://digitalcardboard.com/blog/2009/08/25/the-sox-of-silence/comment-page-2/
# silence [-l] above-periods [duration threshold[d|%] [below-periods duration threshold[d|%]]
sox -t alsa ${DEVICE} ${OUT_WAV} silence 0 1 2.0 1% 2>&1

echo "transcribing"
# create a venv: python3 -m venv /home/mappy/vosk
# popupate it: ~/vosk/bin/pip3 install vosk
~/vosk/bin/vosk-transcriber -i ${OUT_WAV} -o ${OUT_TXT}
RET=$?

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
