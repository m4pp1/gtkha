#!/home/mappy/sparkenv/bin/python3
# see https://github.com/sparkfun/qwiic_button_py/tree/main/examples
import qwiic_twist
import sys

def log(text):
	sys.stderr.write(text + "\n")

def list():
	# output format (annoyingly we MUST specify an id and a name or Script breaks)
	# note also that it will match by name (and not id, confusingly)
	print("#id:string,name:string,led:bool,events:string")

	# output devices and states
	device = qwiic_twist.QwiicTwist()
	if device.begin():
		# we don't support multiple devices yet
		id="any"
		# led
		led_on = device.get_red() > 0
		# build events
		events = ""
		# click
		if device.was_clicked():
			events += "clicked"
			# clear event
			device.since_last_press(0)
		# twist
		if device.has_moved():
			delta = device.get_diff(True)
			if delta > 32767:
				delta = -(65536 - delta)
			if events != "":
				events += "|"
			events += "scroll:"+str(delta)
		# strtok() doesn't like getting empty data
		if events == "":
			events = "none"
		print(str(id) + "," + str(id) + "," + str(led_on) + "," + events)

def setLed(id, value):
	device = qwiic_twist.QwiicTwist() # ignore id
	if device.begin():
		lum = 0
		if value == "1":
			lum = 100

		device.set_red(lum)
		device.set_green(lum)
		device.set_blue(lum)
	else:
		print("fail")

def set(id, key, value):
	if key == "led":
		setLed(id, value)

# generic code
args = sys.argv[1:]
if len(args) == 0:
	log("example params:")
	log("\tlist")
	log("\tset id key value")
	exit(1)
elif args[0] == "list":
	list()
elif args[0] == "set":
	if len(args) < 4:
		log("missing [id, key, value] params")
		exit(1)
	id = args[1]
	key = args[2]
	value = args[3]
	print("set " + id + " " + key + " to " + value)
	set(id, key, value)
