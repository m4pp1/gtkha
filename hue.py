#!/usr/bin/env python3
import sys
#sys.stderr.write("importing configparser\n")
import configparser
#sys.stderr.write("importing requests\n")
# apt-get install python3-requests
import requests # requests is a fairly slow import, consider https://docs.python.org/3/library/urllib.request.html#module-urllib.request
#sys.stderr.write("finished imports\n")

GROUP_TYPE = 'group'
LIGHT_TYPE = 'light'

ENABLE_CMD = 'enabled'
VALUE_CMD = 'value'

FAST = False

# helper

def log(text):
    sys.stderr.write(text + "\n")

#

class LumRange:
    def BriStrToFloat(bri): # will be passed a string
        return bri / 255.0
    def FloatToBriStr(f): # return a string
        scaled = float(f)*255
        i = int(scaled)
        return str(i)

# 

json_headers = {"Content-Type": "application/json"}

def command(type, handle, key, value):
    if key == ENABLE_CMD:
        if type == GROUP_TYPE:
            url = 'http://' + server + '/api/' + secret + '/groups/' + handle + '/action'
        elif type == LIGHT_TYPE:
            url = 'http://' + server + '/api/' + secret + '/lights/' + handle + '/state'
        data = '{"on": ' + value.lower() + '}'
        requests.put(url, data = data, headers = json_headers)
        return
    elif key == VALUE_CMD:
        if type == LIGHT_TYPE:
            url = 'http://' + server + '/api/' + secret + '/lights/' + handle + '/state'
            data = '{"bri": ' + LumRange.FloatToBriStr(value) + '}'
            requests.put(url, data = data, headers = json_headers)
        return
    else:
        log("unknown key: " + key)

class device:
    def __init__(self, type, handle, name):
        self.type = type
        self.handle = handle
        self.id = type + '_' + handle
        self.name = name
        self.on = False
        self.bri = None

    def set(self, key, value):
        command(self.type, self.handle, key, value)
        return

    def output_format():
        print('#id:string,name:string,' + ENABLE_CMD + ':bool,' + VALUE_CMD + ':float')
    def output(self):
        print(self.id, self.name, self.on, "{:.2f}".format(self.bri) if self.bri else None, sep=',')
        return

def add_groups(devices):
    r = requests.get('http://' + server + '/api/' + secret + '/groups')
    json = r.json()
    for id, light in json.items():
        name = light['name']
        type = light['type']
        if type == 'Room' or type =='LightGroup':
            d = device(GROUP_TYPE, id, name)

            state = light['state']
            if state['any_on']:
                d.on = True

            if 'action' in light:
                action = light['action']
                d.bri = LumRange.BriStrToFloat(action['bri'])

            devices.append(d)
    
    return devices

def add_lights(devices):
    r = requests.get('http://' + server + '/api/' + secret + '/lights')
    json = r.json()
    for id, light in json.items():
        name = light['name']

        d = device(LIGHT_TYPE, id, name)
        state = light['state']

        if state['on']:
            d.on = True

        if 'bri' in state:
            d.bri = LumRange.BriStrToFloat(state['bri'])

        devices.append(d)
    
    return devices

def read_devices():
    devices = []
    devices = add_groups(devices)
    devices = add_lights(devices)

    return devices

# main

#log("loading config")
config = configparser.ConfigParser(strict = False)
config.read('gtkha_data/secrets.ini')
section = config['hue']
server = section['server'] # dictionary test: if 'server' in section:
secret = section['key']

args = sys.argv[1:]
if len(args) == 0:
    log("example params:")
    log("\tlist")
    log("\tset id key value")
    exit(1)

if args[0] == "list" or not FAST:
    #log("reading devices")
    devices = read_devices()
    #log("done")

if args[0] == "list":
    device.output_format()
    for d in devices:
        d.output()
elif args[0] == "set":
    if len(args) < 4:
        log("missing [id, key, value] params")
        exit(1)
    id = args[1]
    key = args[2]
    value = args[3]
    print("set " + id + " " + key + " to " + value)

    if FAST:
        (type, handle) = id.split('_', 1)
        command(type, handle, key, value)
    else:
        for d in devices:
            if d.id == id:
                d.set(key, value)
else:
    log("unknown command")
    exit(1)
