#!/home/mappy/sparkenv/bin/python
import qwiic_button
import qwiic_twist
import time, sys, random

# BUTTON
# install:
#   # didn't add anything
#   sparkenv/bin/pip install sparkfun-qwiic-button
# docs:
#   https://www.sparkfun.com/sparkfun-qwiic-button-green-led.html
#   -> https://github.com/sparkfun/Qwiic_Button_Py
# initially all connected buttons returned 111, 'iteration' (below) listed several numbers but only 111 responded.
# you can change the i2c see 'reprogramming' but once you've done that i have no idea how to get it to respond again, even with no ctor value it fails

# TWIST
# install:
#   # did need this
#   sparkenv/bin/pip install sparkfun-qwiic-twist
# docs:
#   https://www.sparkfun.com/sparkfun-qwiic-twist-rgb-rotary-encoder-breakout.html
#   -> https://github.com/sparkfun/Qwiic_Twist_Py

# iteration
if False:
	dummy = qwiic_button.QwiicButton(112)
	if dummy.begin() == False:
		sys.exit(0)
	print(dummy.available_addresses)
	for i in dummy.available_addresses:
		button = qwiic_button.QwiicButton(i)
		if button.begin() == True:
			print(str(i) + " valid")
		else:
			print(str(i) + " fail")
			
	sys.exit(0)

# reprogramming
if False:
	dummy = qwiic_button.QwiicButton()
	if dummy.begin() == False:
		sys.exit(0)
	print(dummy.get_I2C_address())
	#dummy.set_I2C_address(112)
	sys.exit(0)

# twist
if False:
	twist = qwiic_twist.QwiicTwist()
	if twist.begin() == False:
		sys.exit(0)

	while True:
		press = twist.pressed
		count = twist.count

		# twist range is 0..65535, just clamp
		lum = min(count, 15) * 16

		# set_blue(self,blue) or set_color(self,r,g,b)
		twist.set_color(lum, lum, lum)
		#twist.set_color(random.randint(0,255), random.randint(0,255),random.randint(0,255))

		#print(str(red.get_I2C_address()) + " " + str(r))
		print("pressed:" + str(press) + " count:" + str(count))

# two buttons
if True:
	red = qwiic_button.QwiicButton(111)
	if red.begin() == False:
		sys.exit(0)

	green = qwiic_button.QwiicButton(112)
	if green.begin() == False:
		sys.exit(0)

	print("yay\n")

	while False:
		g = green.is_button_pressed()
		r = red.is_button_pressed()
		print(str(green.get_I2C_address()) + " " + str(g) + " / " + str(red.get_I2C_address()) + " " + str(r))
		
		red.LED_on(100 if r else 0)
		green.LED_on(100 if g else 0)

	while False:
		if red.is_pressed_queue_empty() == False:
			t = red.pop_pressed_queue()
			print("pressed event " + str(t))
		if red.is_clicked_queue_empty() == False:
			t = red.pop_clicked_queue()
			print("clicked event " + str(t))
		time.sleep(0.1)

	while False:
		events = []

		while red.is_pressed_queue_empty() == False:
			time.sleep(0.01)
			t = red.pop_pressed_queue()
			time.sleep(0.01)
			events.append("pressed " + str(t))

		while red.is_clicked_queue_empty() == False:
			time.sleep(0.01)
			t = red.pop_clicked_queue()
			time.sleep(0.01)
			events.append("clicked " + str(t))

		for event in events:
			print(event)

		time.sleep(0.1)

	last = 0
	while False:
		t = red.pop_clicked_queue()
		if True:#t > last:
			print("click " + str(t))
			last = t

		time.sleep(0.1)

	while True:
		if red.available():
			print("event")
			if red.has_button_been_clicked():#red.has_been_clicked:
				print(" clicked")
			if red.is_button_pressed():
				print(" pressed")
			else:
				print(" released")

			red.clear_event_bits()
			#red.pop_clicked_queue()
		time.sleep(0.1)
