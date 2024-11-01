#!/bin/bash
if [ -z ${CLIENT_ID} ]; then
	echo "CLIENT_ID var unset"
	exit 1
fi

if [ -z ${CLIENT_SECRET} ]; then
	echo "CLIENT_SECRET var unset"
	exit 1
fi

if [ -z ${CODE} ]; then
	echo "CODE var unset (should be produced in browser by browsing to page produced by previous script)"
	exit 1
fi

# see previous script
REDIRECT_URI=https%3A%2F%2Fredirectmeto.com%2Fhttp%3A%2F%2Flocalhost%2Fdumpcode.php

curl -H "Content-type: application/x-www-form-urlencoded" \
 -d "code=${CODE}" \
 -d "redirect_uri=${REDIRECT_URI}" \
 -d "client_id=${CLIENT_ID}" \
 -d "client_secret=${CLIENT_SECRET}" \
 -d "scope=" \
 -d "grant_type=authorization_code" \
 -X POST https://oauth2.googleapis.com/token

