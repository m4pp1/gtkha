#!/home/mappy/sparkenv/bin/python3
# see https://github.com/sparkfun/qwiic_serlcd_py/tree/main/examples
import qwiic_serlcd
import sys
from collections import OrderedDict
from configparser import ConfigParser
from pathlib import Path

CONFIG_FILENAME = str(Path.home()) + '/mappy-sparkfun.ini'
CONFIG_SECTION = 'lcd-bri'
config = ConfigParser()
config.read(CONFIG_FILENAME)

def configWrite(id, val):
	if not config.has_section(CONFIG_SECTION):
		config.add_section(CONFIG_SECTION)
	config.set(CONFIG_SECTION, id, str(val))
	with open(CONFIG_FILENAME, 'w+') as configfile:
		config.write(configfile)

def log(text):
	sys.stderr.write(text + "\n")

def list():
	# output format (annoyingly we MUST specify an id and a name or Script breaks)
	# note also that it will match by name (and not id, confusingly)
	print("#id:string,name:string,bri:float,text:string")

	# get ids
	print("reading ids")
	duped_ids = qwiic_serlcd.QwiicSerlcd.available_addresses
	ids = OrderedDict((x, True) for x in duped_ids).keys()

	# output devices and states
	for id in ids:
		device = qwiic_serlcd.QwiicSerlcd(id)
		if device.connected:
			if True:#device.begin(): # calling begin() is slow, and for some reason, unnecessary
				# we can't read this, so have to get it from ini
				bri = config.getfloat(CONFIG_SECTION, str(id), fallback=0.1)
				# we can't read this either, but meh
				text = ""
				print(str(id) + "," + str(id) + "," + str(bri) + "," + text)

def set(id, key, value):
	device = qwiic_serlcd.QwiicSerlcd(int(id))
	if device.connected:
		if True:#device.begin():
			device.disableSystemMessages()
			if key == "bri":
				fval = float(value)
				ilum = int( fval * 255.0 )
				device.setBacklight(ilum, ilum, ilum)
				configWrite(id, fval)
			elif key == "text":
				# beware: sending long strings is slow (i'm assuming the general intent is you do partial updates)
				device.setCursor(0,0) #device.clearScreen()
				device.print(value)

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
	value = args[3] # use quotes if you want long text
	print("set " + id + " " + key + " to " + value)
	set(id, key, value)
