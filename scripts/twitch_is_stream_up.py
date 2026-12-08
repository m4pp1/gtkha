#!/usr/bin/env python3
# thanks: https://stackoverflow.com/a/60075629
# - the endpoint has changed and user_login needs specifying
#   see https://dev.twitch.tv/docs/api/reference/
#   specifically https://dev.twitch.tv/docs/api/reference/#get-streams
# - it requires oauth now so we need to supply an Authorization/Bearer.
#   there is a button to generate a secret where you create your app.
#   then follow 'Get an OAuth token' here: https://dev.twitch.tv/docs/api/get-started/
# - the way we count streams has also changed
import configparser
import sys
import requests

TWITCH_STREAM_API_ENDPOINT_V5 = "https://api.twitch.tv/helix/streams?user_login={}"

TRANSIENTS_FILENAME = 'data/transient_twitch.ini'
TRANSIENTS_SECTION = 'twitch'
TRANSIENTS_KEY = 'bearer'

SECRETS_FILENAME = 'data/secrets.ini'
SECRETS_SECTION = 'twitch'
SECRETS_KEY = 'secret'
CLIENT_ID = 'fyfewqh2l95zvwnsmesnmjjjynfvpb' # possibly this should come from the ini

# https://stackoverflow.com/a/14981125
def log(*args, **kwargs):
    print(*args, file=sys.stderr, **kwargs)

def getCachedBearer():
    config = configparser.ConfigParser(strict = False)
    config.read(TRANSIENTS_FILENAME)
    try:
        section = config[TRANSIENTS_SECTION]
        return section[TRANSIENTS_KEY]
    except Exception as e:
        return None

def writeCachedBearer(token):
    config = configparser.ConfigParser()
    config.read(TRANSIENTS_FILENAME)

    if not config.has_section(TRANSIENTS_SECTION):
        config.add_section(TRANSIENTS_SECTION)
    config.set(TRANSIENTS_SECTION, TRANSIENTS_KEY, token)

    with open(TRANSIENTS_FILENAME, 'w+') as configfile:
        config.write(configfile)

# see https://dev.twitch.tv/docs/api/get-started/
def updateBearer():
    log("refreshing bearer token")

    # get secret
    config = configparser.ConfigParser(strict = False)
    config.read(SECRETS_FILENAME)
    section = config[SECRETS_SECTION]
    secret = section[SECRETS_KEY] # missing error handling

    # request bearer
    url = 'https://id.twitch.tv/oauth2/token'
    headers = {
        'Content-Type' : 'application/x-www-form-urlencoded',
    }
    data = 'client_id=' + CLIENT_ID + '&client_secret=' + secret + '&grant_type=client_credentials'
    #log(data)

    r = requests.post(url, headers = headers, data=data)
    #log(r)

    jsondata = r.json()
    #log(jsondata)

    if 'access_token' not in jsondata:
        log("no token returned\n")
        return None

    # 'expires_in': 5629765 (note 3600=1h) = 1564d = 4.2y
    # possibly we should write this to transients.ini
    token = jsondata['access_token']
    log("token: " + token)

    writeCachedBearer(token)
    return token

def login(url, bearer):
    reqSession = requests.Session()

    API_HEADERS = {
        'Client-ID' : 'fyfewqh2l95zvwnsmesnmjjjynfvpb',
        'Accept' : 'application/vnd.twitchtv.v5+json',
        'Authorization' : 'Bearer ' + bearer
    }

    req = reqSession.get(url, headers=API_HEADERS)
    return req.json()

def checkUser(userID, bearer): #returns true if online, false if not
    url = TWITCH_STREAM_API_ENDPOINT_V5.format(userID)
    #log(url)

    try:
        # first attempt
        json = login(url, bearer)
        if 'error' in json:
            errorText = json['error']
            status = json['status']
            if status == 401:
                # need to refresh
                bearer = updateBearer()
                if bearer == None:
                    return False

                log("retry login")
                json = login(url, bearer)
            else:
                log("unknown error: " + errorText)
                return False

        #log(json)
        #log(len(json['data']))
        if 'data' in json:
            if len(json['data']): #stream is online
                return True
            else:
                return False

    except Exception as e:
        log("Error checking user: ", e)
        return False

args = sys.argv[1:]
if len(args) == 0:
    log("no stream name supplied\n")
    exit(1)

bearer = getCachedBearer()
if bearer == None:
    bearer = updateBearer()

streamName = args[0]
if bearer != None and checkUser(streamName, bearer):
    sys.exit(0) # ok
else:
    sys.exit(1) # fail
