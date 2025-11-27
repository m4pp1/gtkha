#!/usr/bin/env python3
import sys
import subprocess
import time
import re

# i think my code is dodgy, plus
# - all my other mixer stuff is alsa
# - pipewire is generally sounding glitchy for me
# - so bin this and use raspi-config to switch back to pulse
USE_PIPEWIRE = False

# helper

def log(text):
    sys.stderr.write(text + "\n")

def run_command(params):
    result = subprocess.run(params, capture_output = True)
    if result.returncode:
        text = result.stderr.decode('utf-8')
        log("run_command(" + str(params) + ") error: " + text)
        exit(result.returncode)

    text = result.stdout.decode('utf-8')
    lines = text.splitlines();

    return lines

def run_command_and_log(params):
    NOISY = False
    DEBUG = False

    if NOISY:
        log("executing: " + ' '.join(params))

    if DEBUG:
        return

    result = subprocess.run(params, capture_output = True)
    if result.returncode:
        text  = result.stdout.decode('utf-8')
        text += result.stderr.decode('utf-8')
        log("run_command_and_log() error: " + text)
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

        # pipewire selection seems unreliable even if we set both, using pactl still works so we'll stick with that
        #if USE_PIPEWIRE:
        #    run_command_and_log(["pw-metadata", "0", "default.configured.audio.sink", "'{ \"name\": \"" + self.id + "\" }'"])
        #    run_command_and_log(["pw-metadata", "0", "default.audio.sink", "'{ \"name\": \"" + self.id + "\" }'"])
        #else:
        run_command_and_log(["pactl", "set-default-sink", self.id])

# pulse

def add_pulse_sinks(sinks):
    class pulse_state:
        index = -1
        is_selected = False
        id = None
        name = None

    lines = run_command(['pacmd', 'list-sinks'])

    state = pulse_state()

    for line in lines:
        line = line.strip()

        is_selected = False
        if line.startswith('* '):
            is_selected = True
            line = line[2:]

        if line.find(':') != -1:
            pair = line.split(':', 1)
        elif line.find('=') != -1: # properties use equals delimiter
            pair = line.split('=', 1)
        else:
            continue
        
        key = pair[0].strip()
        value = pair[1].strip()

        if key == 'index':
            state = pulse_state()
            state.index = value
            state.is_selected = is_selected
        elif key == 'name':
            state.id = value.lstrip('<').rstrip('>')
        elif key == 'alsa.card_name': # may not be unique, but it's nice and short
            # favour the alsa name, if present
            state.name = value
        elif key == 'device.description':
            # but we'll always get a description, so fallback to that
            if not state.name:
                state.name = value
            s = sink(state.id, state.name.lstrip('"').rstrip('"'))
            if state.is_selected:
                s.is_selected = True
            sinks.append(s)
            
    return sinks

# pipewire
# mad love: https://gitlab.freedesktop.org/pipewire/pipewire/-/wikis/Migrate-PulseAudio

def add_pipewire_sinks(sinks):
    # get the selected device first
    selected_bt_name = None
    lines = run_command(['pw-metadata'])
    for line in lines:
        # 1: id (0), 2:name (bluez_output.AC_80_0A_1F_54_85.1)
        x = re.search('update: id:(.*) key:\'default.configured.audio.sink\' value:\'{ "name": "(.*)" }\' type:\'Spa:String:JSON\'', line)
        if x != None:
            selected_bt_name = x.group(2)
        # idk why this happens
        x = re.search('update: id:(.*) key:\'default.configured.audio.sink\' value:\'\'{ "name": "(.*)" }\'\' type:\'Spa:String:JSON\'', line)
        if x != None:
            selected_bt_name = x.group(2)

    # now iterate devices
    class pw_state:
        pw_id = None # numeric identifier used by pipewire, useless for us for anything other than identifying we are in a section
        id = None # identifiable name we can match against
        name = None # all of the rest of the code uses the variable name 'name', it's really the (human readable) description
        is_sink = False
        is_selected = False

    lines = run_command(['pw-cli', 'ls', 'Node'])

    state = pw_state()

    for line in lines:
        #line = line.strip()

        # x.group(1) will be the id, x.group(2) the type
        x = re.search(r'^\tid ([0-9]+), type (.*)', line)
        if x != None:
            state = pw_state()
            state.pw_id = x.group(1)

        x = re.search(r'\t\tmedia.class = "(.*)"', line)
        if x != None:
            if x.group(1) == "Audio/Sink":
                state.is_sink = True

        x = re.search(r'\t\tnode.name = "(.*)"', line)
        if x != None:
            state.id = x.group(1)

        x = re.search(r'\t\tnode.description = "(.*)"', line)
        if x != None:
            state.name = x.group(1)

        if state.pw_id and state.is_sink and state.id and state.name:
            s = sink(state.id, state.name)
            if state.id == selected_bt_name:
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

        if line == "Icon: audio-card" or line == "Icon: audio-headset":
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
    # version check, thanks: https://superuser.com/questions/1500383/bluetoothctl-list-connected-devices
    lines = run_command(['bluetoothctl', '--version'])
    version = 0
    for line in lines:
        result = line.split(' ', 1)
        if len(result) == 2:
            version = float(result[1])

    if version >= 5.65:
        lines = run_command(['bluetoothctl', 'devices', 'Paired'])
    else:
        lines = run_command(['bluetoothctl', 'paired-devices'])

    for line in lines:
        result = line.split(' ', 2) # max 2 splits, ie. 3 results
        if len(result) == 3:
            (device,id,name) = result
            if device == 'Device':
                s = create_bluetooth_sink(id, name)
                if s:
                    sinks.append(s)
    
    return sinks

# helper

def read_sinks():
    sinks = []
    if USE_PIPEWIRE:
        sinks = add_pipewire_sinks(sinks)
    else:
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
elif args[0] == "isSelected":
    if len(args) < 2:
        log("no parameter to compare against")
        exit(1)
    # follow standard exit code rules: 0=yes, 1=no (an error)
    found_selected = None
    for s in sinks:
        if (s.is_selected):
            found_selected = s.id
    if found_selected == args[1]:
        exit(0)
    exit(1)
else:
    log("unknown command")
    exit(1)
