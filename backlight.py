#!/usr/bin/env python 
import sys
import subprocess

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

# display

class display:
    def __init__(self, id):
        self.id = id
        self.brightness = None
    def output(self):
        print(self.id, self.brightness, sep=',')

def read_displays():
    displays = []

    lines = run_command(['xrandr','--verbose'])
    currentDisplay = None
    for line in lines:
        if not line.startswith(" ") and line.find('(') != -1 and line.find(')') != -1:
            words = line.split(' ')
            id = words[0]
            connected = words[1]
            currentDisplay = display(id)
        elif currentDisplay and line.find(':') != -1:
            (key,value) = line.split(':', 1)
            key = key.strip()
            value = value.strip()
            if key == 'Brightness':
                currentDisplay.brightness = value
                displays.append(currentDisplay)

    return displays

# main

args = sys.argv[1:]
if len(args) == 0:
    print("example params:")
    print("\tlist")
    print("\tset ID VALUE")
    exit(1)

displays = read_displays()

if args[0] == "list":
    print("#id,value")
    for d in displays:
        d.output()
elif args[0] == "set":
    if len(args) < 3:
        log("missing params")
        exit(1)
    param = args[1]
    value = args[2]

    found_display = None
    for d in displays:
        if (d.id == param):
            found_display = d
        
    # error
    if found_display == None:
        log(param + ": display not found")
        exit(1)

    run_command(['xrandr', '--output', param, '--brightness', value])
# temp hack
elif args[0] == "get":
    if len(args) < 2:
        log("missing params")
        exit(1)

    param = args[1]
    found_display = None
    for d in displays:
        if (d.id == param):
            found_display = d

    if found_display == None:
        log(param + ": display not found")
        exit(1)

    print(found_display.brightness)
