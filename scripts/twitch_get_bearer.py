#!/usr/bin/env python3
# see https://dev.twitch.tv/docs/api/get-started/
import configparser
import requests
import sys

# get secret
config = configparser.ConfigParser(strict = False)
config.read('data/secrets.ini')
section = config['twitch']
secret = section['secret']
client_id = 'fyfewqh2l95zvwnsmesnmjjjynfvpb' # possibly this should come from the ini

# request bearer
url = 'https://id.twitch.tv/oauth2/token'
headers = {
    'Content-Type' : 'application/x-www-form-urlencoded',
}
data = 'client_id=' + client_id + '&client_secret=' + secret + '&grant_type=client_credentials'
#print(data)
r = requests.post(url, headers = headers, data=data)
#print(r)
jsondata = r.json()
#print(jsondata)
if 'access_token' in jsondata:
	# 'expires_in': 5629765 (note 3600=1h) = 1564d = 4.2y
	# possibly we should write this to transients.ini
	print(jsondata['access_token'])
else:
	sys.stderr.write("no token returned\n")
	exit(1)
