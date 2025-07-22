#!/home/mappy/sparkenv/bin/python3
# see https://github.com/sparkfun/qwiic_button_py/tree/main/examples
import qwiic_button
import sys
from collections import OrderedDict

def log(text):
	sys.stderr.write(text + "\n")

def list():
	# output format (annoyingly we MUST specify an id and a name or Script breaks)
	# note also that it will match by name (and not id, confusingly)
	print("#id:string,name:string,flag:bool,events:string")

	# get ids (note: a lot of these will fail)
	duped_ids = qwiic_button.QwiicButton.available_addresses
	ids = OrderedDict((x, True) for x in duped_ids).keys()

	# output devices and states
	for id in ids:
		button = qwiic_button.QwiicButton(id)
		if button.begin():
			# we can't read this
			led_on = False
			# is_button_pressed() also exists, but i don't need it
			# any clicks which haven't been popped sit in the queue until they are
			# pop_clicked_queue() returns some kind of timestamp
			events = ""
			# unless you service the pressed queue, you don't seem to reliably get clicks
			# tbh even then you won't get multiple clicks (though you will get multiple pressed events)
			# i suspect 'click' implies a certain amount of time passed while 'pressed'
			while button.is_pressed_queue_empty() == False:
				clickTime = button.pop_pressed_queue()
				#print(clickTime)
				#if len(events):
				#	events += "|"
				#events += "pressed"
			while button.is_clicked_queue_empty() == False:
				clickTime = button.pop_clicked_queue()
				#print(clickTime)
				if len(events):
					events += "|"
				events += "clicked"
			# strtok() doesn't like getting empty data
			if events == "":
				events = "none"
			print(str(id) + "," + str(id) + "," + str(led_on) + "," + events)

def setLed(id, value):
	button = qwiic_button.QwiicButton(int(id))
	if button.begin():
		if value == "1":
			button.LED_on(100)
		else:
			button.LED_off()

def set(id, key, value):
	if key == "flag":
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
	#print("set " + id + " " + key + " to " + value)
	set(id, key, value)
