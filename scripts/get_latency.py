#!/usr/bin/env python 
# portions from audio_input.py's def add_pulse_sinks(sinks):
import sys
import subprocess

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

# get filter
filter = None
args = sys.argv[1:]
if len(args) == 1:
	filter = args[0];
#print("filter:" + filter)

# class to store current state in
class pulse_state:
	index = -1
	is_selected = False
	name = None
	latency = None

	def flush(self):
		if self.name != None:
			if filter == None or filter == self.name:
				#print(self.name, self.latency)
				print(self.latency)
			#else:
			#	print("filter fail:" + filter + " vs:" + self.name)
		return

# request sink-inputs
lines = run_command(['pacmd', 'list-sink-inputs'])
state = None

# visit lines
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
		if state != None:
			state.flush()
		state = pulse_state()
		state.index = value
		state.is_selected = is_selected
	elif key == 'media.name':
		state.name = value.lstrip('"').rstrip('"')
	elif key == 'current latency':
		state.latency = value

if state != None:
	state.flush()
