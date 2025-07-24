#!/home/mappy/sparkenv/bin/python
import qwiic_serlcd # obviously these things should be optional
import qwiic_bme280 # me too
import qwiic_button
import qwiic_twist
import sys
import time
import socket
from collections import OrderedDict

noisy = False
port = 60242
lum = 0.1 # there is no api for getitng the current luminance, so this will have to do

def setLum(lcd, flum):
    ilum = int( flum * 255.0 )
    lcd.setBacklight(ilum, ilum, ilum)

def formatEvents(events):
    text = ""
    for event in events:
        if len(text):
            text += "|"
        text += event
    if len(text) == 0:
        text = "none"
    return text

# see https://github.com/sparkfun/qwiic_button_py/tree/main/examples
class Buttons:
    def __init__(self):
        devices = []
        
        duped_ids = qwiic_button.QwiicButton.available_addresses
        ids = OrderedDict((x, True) for x in duped_ids).keys()

        for id in ids:
            device = qwiic_button.QwiicButton(id)
            if device.begin():
                devices.append(device)
                # default debounce is 10 (ms)
                print("debounce: " + str(device.get_debounce_time()))
                # hack
                device.set_debounce_time(10)

        self.devices = devices
    
    def getEvents(self, device):
        text = str(device.address) + "," + str(device.address) + "," + "False" + ","
        events = []

        if True:
            # available() checks if bit 0 (0x01) is set
            # pressed()   checks    bit 2 (0x04)        - indicating the event is a press, or a release
            # clicked()   checks    bit 1 (0x02)
            # clear_event_bits clears all 3 bits (0x07)
            # although clicked() isn't true 100% of the time, !pressed() does reliably indicate a release
            if device.available():
                #print("available")
                if device.is_button_pressed() == False:
                    #print("release")
                    events.append("clicked")
                #else:
                #    print("press")
                device.clear_event_bits()
            time.sleep(0.1)
        else:
            # seems less reliable

            #print("checking pressed")
            while device.is_pressed_queue_empty() == False:
                time.sleep(0.001)
                device.pop_pressed_queue()
                events.append("pressed")

            #print("checking clicked")
            while device.is_clicked_queue_empty() == False:
                time.sleep(0.001)
                device.pop_clicked_queue()
                events.append("clicked")

        #print("returning [" + events + "]")
        return text + formatEvents(events) + "\n"

    def list(self):
        events = "#id:string,name:string,flag:bool,events:string\n"
        for device in self.devices:
            events += self.getEvents(device)
        return events

# see https://github.com/sparkfun/qwiic_twist_py/tree/main/examples
class Twists:
    def __init__(self):
        devices = []
        
        duped_ids = qwiic_twist.QwiicTwist.available_addresses
        ids = OrderedDict((x, True) for x in duped_ids).keys()

        for id in ids:
            device = qwiic_twist.QwiicTwist(id)
            if device.begin():
                devices.append(device)

        self.devices = devices

    def getEvents(self, device):
        ledOn = device.get_red() > 0
        text = str(device.address) + "," + str(device.address) + "," + str(ledOn) + ","
        events = []

        if device.was_clicked():
            events.append("clicked")
            # clear event
            device.since_last_press(0)

        if device.has_moved():
            delta = device.get_diff(True)
            if delta > 32767:
                delta = -(65536 - delta)
            events.append("scroll:"+str(delta))

        return text + formatEvents(events) + "\n"

    def list(self):
        events = "#id:string,name:string,flag:bool,events:string\n"
        for device in self.devices:
            events += self.getEvents(device)
        return events

def run(lcd, sensor, command, params):
    global lum
    if noisy:
        print("command", command)
        print("params", params)
        print("executing command=", str(command), "params=", str(params))
    match command:
        case "set_lum":
            try:
                lum = float(params)
                if noisy:
                    print("lum now", lum)
                setLum(lcd, lum)
            except:
                print(lum, ": not an int")
            return
        case "get_lum":
            return str(lum)
        case "text":
            lcd.setCursor(0,0) #lcd.clearScreen()
            lcd.print(params)
            return
        case "get_temp":
            # boo hiss: mySensor.temperature_fahrenheit
            return str(sensor.temperature_celsius)
        case "list":
            events = ""

            if params == "buttons":
                events += buttons.list()
            elif params == "twists":
                events += twists.list()

            # returning zero length strings confuses the server
            if len(events) == 0:
                events = "none"
            return events
        case _:
            print("unrecognised")
            if command.startswith("get_"):
                return "error"
            return
        

myLCD = qwiic_serlcd.QwiicSerlcd()
if myLCD.connected == False:
    print("The Qwiic SerLCD device isn't connected to the system. Please check your connection", file=sys.stderr)
    exit(1)

# by default when we set the backlight it'll tediously display r,g,b it's setting, we don't want that
myLCD.disableSystemMessages()

# hack for cursor issues elsewhere
myLCD.clearScreen()

# apply the default
setLum(myLCD, lum)

# temp sensor
mySensor = qwiic_bme280.QwiicBme280()
if mySensor.connected == False:
    print("The Qwiic BME280 device isn't connected to the system. Please check your connection", \
        file=sys.stderr)
    exit(1)
mySensor.begin()    

# buttons
buttons = Buttons()
twists = Twists()
        
# https://stackoverflow.com/questions/7749341/basic-python-client-socket-example
serversocket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
try:
    serversocket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    serversocket.bind(('localhost', port))
    serversocket.listen(5) # become a server socket, maximum 5 connections
except socket.error as msg:
    print("Socket binding error: " + str(msg))
    exit(1)

while True:
    connection, address = serversocket.accept()
    bytes = connection.recv(256)
    text = bytes.decode('utf8')
    if len(text) > 0:
        if noisy:
            print("received", text)
        try:
            all = text.split(' ', 1)
            if len(all) > 1:
                (command,params) = all
            else:
                command = text
                params = []
            reply = run(myLCD, mySensor, command, params)
            if reply:
                connection.send(reply.encode('utf8'))
        except Exception as error:
            print("error: ", error)
