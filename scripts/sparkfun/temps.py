#!/home/mappy/sparkenv/bin/python3
# see https://github.com/sparkfun/qwiic_bme280_py/tree/main/examples
import qwiic_bme280
import sys
from collections import OrderedDict

def log(text):
	sys.stderr.write(text + "\n")

def list():
	# output format
	print("#id:string,name:string,temp:string")

	# get ids
	duped_ids = qwiic_bme280.QwiicBme280.available_addresses
	ids = OrderedDict((x, True) for x in duped_ids).keys()

	# output devices and states
	for id in ids:
		device = qwiic_bme280.QwiicBme280(id)
		if device.connected:
			if device.begin():
				temp = device.temperature_celsius
				print(str(id) + "," + str(id) + "," + str(temp))

# generic code
args = sys.argv[1:]
if len(args) == 0:
	log("example params:")
	log("\tlist")
	exit(1)
elif args[0] == "list":
	list()
