#!/usr/bin/env python3
# thanks: https://stackoverflow.com/a/60075629
# - the endpoint has changed and user_login needs specifying
#   see https://dev.twitch.tv/docs/api/reference/
#   specifically https://dev.twitch.tv/docs/api/reference/#get-streams
# - it requires oauth now so we need to supply an Authorization/Bearer.
#   there is a button to generate a secret where you create your app.
#   then follow 'Get an OAuth token' here: https://dev.twitch.tv/docs/api/get-started/
# - the way we count streams has also changed
import sys
import requests

TWITCH_STREAM_API_ENDPOINT_V5 = "https://api.twitch.tv/helix/streams?user_login={}"

API_HEADERS = {
    'Client-ID' : 'fyfewqh2l95zvwnsmesnmjjjynfvpb',
    'Accept' : 'application/vnd.twitchtv.v5+json',
    'Authorization' : 'Bearer 5hfv4haqumar9flq0aqokg7wa6g0nj', # see twitch_get_bearer.py
}

reqSession = requests.Session()

def checkUser(userID): #returns true if online, false if not
    url = TWITCH_STREAM_API_ENDPOINT_V5.format(userID)
    #print(url)

    try:
        # annoyingly it doesn't tell you if the auth expired, you just also get no 'data'
        req = reqSession.get(url, headers=API_HEADERS)
        jsondata = req.json()
        #print(jsondata)
        #print(len(jsondata['data']))
        if 'data' in jsondata:
            if len(jsondata['data']): #stream is online
                return True
            else:
                return False
    except Exception as e:
        print("Error checking user: ", e)
        return False

args = sys.argv[1:]
if len(args) == 0:
    sys.stderr.write("no stream name supplied\n")
    exit(1)

streamName = args[0]
if checkUser(streamName):
    print("1")
else:
    print("0")
