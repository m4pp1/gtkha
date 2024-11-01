#!/bin/bash
if [ -z ${CLIENT_ID} ]; then
	# set variables with: export CLIENTID=blah
	echo "CLIENT_ID var unset"
	exit 1
fi

# both of the following strings have been through urlencode
# this can be done in bash: https://stackoverflow.com/questions/296536/how-to-urlencode-data-for-curl-command
# or just via: https://www.urlencoder.org/

# https://redirectmeto.com/http://localhost/dumpcode.php
REDIRECT_URI=https%3A%2F%2Fredirectmeto.com%2Fhttp%3A%2F%2Flocalhost%2Fdumpcode.php
# https://www.googleapis.com/auth/calendar
SCOPE=https%3A%2F%2Fwww.googleapis.com%2Fauth%2Fcalendar

echo "Enter the following URL into a browser and accept everything"
echo "https://accounts.google.com/o/oauth2/v2/auth?redirect_uri=${REDIRECT_URI}&prompt=consent&response_type=code&client_id=${CLIENT_ID}&scope=${SCOPE}&access_type=offline"
