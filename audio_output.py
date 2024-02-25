#!/usr/bin/env python 
import sys
import subprocess
import time

# helper

def log(text):
    sys.stderr.write(text + "\n")

def run_command(params):
    result = subprocess.run(params, capture_output = True)
    if result.returncode:
        exit(result.returncode)

    text = result.stdout.decode('utf-8')
    lines = text.splitlines();

    return lines

def run_command_and_log(params):
    NOISY = False
    DEBUG = False

    if NOISY:
        print("executing: ", params)

    if DEBUG:
        return

    result = subprocess.run(params, capture_output = True)
    if result.returncode:
        text = result.stderr.decode('utf-8')
        log("error: " + text)
        exit(result.returncode)
    
    text = result.stdout.decode('utf-8')

    # eg. Failed to connect: org.bluez.Error.NotReady
    # which clearly has an error, but didn't produce an error code
    if "Failed" in text:
        log("error: " + text)
        exit(1)

    if NOISY:
        log("success " + text)

# sinks
# irritatingly a bluetooth device could be 
# - in the alsa list (indicating its connected)
# - in the bluetooth list (indicating it isn't)
# so we can't really use class hierarchies

BLUEZ_PREFIX = 'bluez_sink.'
BLUEZ_SUFFIX = '.a2dp_sink'
DELIMIT_PULSE = '_'
DELIMIT_BLUEZ = ':'

class sink:
    def __init__(self, id, name):
        self.id = id
        self.name = name
        self.is_selected = False
        if self.id.startswith(BLUEZ_PREFIX):
            self.bt_id = self.id.lstrip(BLUEZ_PREFIX).rstrip(BLUEZ_SUFFIX).replace(DELIMIT_PULSE, DELIMIT_BLUEZ)
        else:
            self.bt_id = None

    def output(self):
        #suffix = "*" if self.is_selected else ""
        #print(self.id, self.name, suffix, sep=',')

        name = self.name
        if self.is_selected:
            name += "*"
        print(self.id, name, sep=',')

    def set_inactive(self):
        if self.bt_id: # strictly, only need this if "is_selected"
            run_command_and_log(["bluetoothctl", "disconnect", self.bt_id])
        return

    def set_active(self):
        if self.bt_id:
            run_command_and_log(["bluetoothctl", "--timeout", "5", "connect", self.bt_id])

        run_command_and_log(["pactl", "set-default-sink", self.id])

# pulse

def add_pulse_sinks(sinks):
    SELECTED_PREFIX = '* '
    INDEX = 'index: '
    ID = "name: " # the unique id we need
    DEVICE_DESCRIPTION = 'device.description = '
    ALSA_NAME = 'alsa.name = ' # may not be unique, but it's a reasonable length ;P

    lines = run_command(['pacmd', 'list-sinks'])

    current_index = -1
    current_selected = False
    current_id = None
    current_name = None

    for line in lines:
        clean_line = line.strip()

        is_selected = False
        if (clean_line.startswith(SELECTED_PREFIX)):
            is_selected = True
            clean_line = clean_line[len(SELECTED_PREFIX):]

        if (clean_line.startswith(INDEX)):
            # reset state
            current_index = clean_line[len(INDEX):]
            current_selected = is_selected
            current_id = None
            current_name = None
        elif (clean_line.startswith(ID)):
            current_id = clean_line[len(ID):]
            current_id = current_id.lstrip('<')
            current_id = current_id.rstrip('>')
        elif (clean_line.startswith(ALSA_NAME)):
            # favour the alsa name, if present
            name = clean_line[len(ALSA_NAME):]
            name = name.lstrip('"')
            name = name.rstrip('"')
            current_name = name
        elif (clean_line.startswith(DEVICE_DESCRIPTION)):
            # but we'll always get a description, so fallback to that
            name = current_name
            if not name:
                name = clean_line[len(DEVICE_DESCRIPTION):]
                name = name.lstrip('"')
                name = name.rstrip('"')
            s = sink(current_id, name)
            if current_selected:
                s.is_selected = True
            sinks.append(s)
            
    return sinks

# bluetooth

def create_bluetooth_sink(id, name):
    #print("checking device", id)
    lines = run_command(['bluetoothctl', 'info', id])

    is_audio = False
    is_paired = False
    is_connected = False

    for line in lines:
        line = line.strip()

        if line == "Icon: audio-card":
            is_audio = True;
        elif line == "Paired: yes":
            is_paired = True
        elif line == "Connected: yes":
            is_connected = True

    #print("bt status", id, name, is_audio, is_paired, is_connected)
    if is_audio and is_paired and is_connected == False:
        return sink(BLUEZ_PREFIX + id.replace(DELIMIT_BLUEZ, DELIMIT_PULSE) + BLUEZ_SUFFIX, name)
    
    return None

def add_bluetooth_sinks(sinks):
    DEVICE = "Device "

    lines = run_command(['bluetoothctl', 'paired-devices'])

    for line in lines:
        if (line.startswith(DEVICE)):
            line = line[len(DEVICE):]
            space = line.index(" ")
            if space != -1:
                id = line[:space]
                name = line[space+1:]

                s = create_bluetooth_sink(id, name)
                if s:
                    sinks.append(s)
    
    return sinks

# helper

def read_sinks():
    sinks = []
    sinks = add_pulse_sinks(sinks)
    sinks = add_bluetooth_sinks(sinks)
    return sinks

def output(sinks):
    for s in sinks:
        s.output()

# main

args = sys.argv[1:]
if len(args) == 0:
    print("example params:")
    print("\tlist")
    print("\tset ID")
    exit(1)

sinks = read_sinks()

if args[0] == "list":
    output(sinks)
elif args[0] == "set":
    if len(args) < 2:
        log("no parameter to set")
        exit(1)
    param = args[1]

    found_sink = None
    for s in sinks:
        if (s.id == param):
            found_sink = s

    # error
    if found_sink == None:
        log(param + ": sink not found")
        exit(1)

    # already active
    if found_sink.is_selected:
        log(param + ": sink already active")
        exit(0)

    for s in sinks:
        if (s.id != param):
            s.set_inactive()

    time.sleep(1)

    found_sink.set_active()
else:
    log("unknown command")
    exit(1)
