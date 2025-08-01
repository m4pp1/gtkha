#!/home/mappy/sparkenv/bin/python
import qwiic_serlcd # obviously these things should be optional
import qwiic_bme280 # me too
import qwiic_button
import qwiic_twist
import sys
import time
import socket
from collections import OrderedDict
import traceback
from configparser import ConfigParser
from pathlib import Path
import getopt

from typing import Protocol
from abc import abstractmethod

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

# led (not too bright please!)
LED_BRIGHT = 100

# config
CONFIG_FILENAME = str(Path.home()) + '/mappy-sparkfun.ini'
BRI_CONFIG_SECTION = 'lcd-bri'
config = ConfigParser()
config.read(CONFIG_FILENAME)

def configWrite(section, id, val):
    if not config.has_section(section):
        config.add_section(section)
    config.set(section, id, str(val))
    with open(CONFIG_FILENAME, 'w+') as configfile:
        config.write(configfile)

# define our interface
class Module(Protocol):
    @abstractmethod
    def list(self) -> str:
        raise NotImplementedError
		
    @abstractmethod
    def set(self, id, param, value):
        raise NotImplementedError

# see https://github.com/sparkfun/qwiic_button_py/tree/main/examples
class Buttons(Module):
    def __init__(self):
        print("iterating Buttons devices")
        self.ledState = {}
        self.lum = {}

        devices = []
        
        duped_ids = qwiic_button.QwiicButton.available_addresses
        ids = OrderedDict((x, True) for x in duped_ids).keys()

        for id in ids:
            device = qwiic_button.QwiicButton(id)
            if device.begin():
                devices.append(device)
                # we can't read this, to be unambiguous: just force it off
                self.ledState[device] = False
                self.lum[device] = LED_BRIGHT
                device.LED_off()
                if False:
                    # default debounce is 10 (ms)
                    print("debounce: " + str(device.get_debounce_time()))
                    # hack
                    device.set_debounce_time(10)

        self.devices = devices
    
    def list(self):
        events = "#id:string,name:string,flag:bool,bri:float,events:string\n"
        for device in self.devices:
            events += self.__getEvents(device)
        time.sleep(0.01)
        return events
    
    def __getEvents(self, device):
        text = str(device.address) + "," + str(device.address) + "," + str(self.ledState[device]) + "," + str(self.lum[device]) + ","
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
            #time.sleep(0.1) # moved to the end of list()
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

    def set(self, id, param, value):
        for device in self.devices:
            if str(device.address) == id:
                if param == "flag":
                    enable = (value == "1")
                    if enable:
                        bri = self.lum[device]
                        device.LED_on(bri)
                    else:
                        device.LED_off()
                    self.ledState[device] = enable
                elif param == "bri":
                    bri = int(float(value) * 255.0)
                    self.lum[device] = bri
                    if self.ledState[device]:
                        device.LED_on(bri)
                else:
                    print("invalid param: " + param)
                return
        print("unrecognised id: " + id)


# see https://github.com/sparkfun/qwiic_twist_py/tree/main/examples
class Twists(Module):
    def __init__(self):
        print("iterating Twists devices")
        devices = []
        
        duped_ids = qwiic_twist.QwiicTwist.available_addresses
        ids = OrderedDict((x, True) for x in duped_ids).keys()

        for id in ids:
            device = qwiic_twist.QwiicTwist(id)
            if device.begin():
                devices.append(device)

        self.devices = devices

    def list(self):
        events = "#id:string,name:string,flag:bool,events:string\n"
        for device in self.devices:
            events += self.getEvents(device)
        return events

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

    def set(self, id, param, value):
        for device in self.devices:
            if str(device.address) == id:
                if param == "flag":
                    lum = 0
                    if value == "1":
                        lum = LED_BRIGHT
                    device.set_red(lum)
                    device.set_green(lum)
                    device.set_blue(lum)
                else:
                    print("invalid param: " + param)
                return
        print("unrecognised id: " + id)

# see https://github.com/sparkfun/qwiic_serlcd_py/tree/main/examples
class LCDs(Module):
    MAX_WIDTH = 20
    MAX_LINES = 4
    MAX_LEN = MAX_WIDTH * MAX_LINES

    def __init__(self):
        print("iterating LCDs devices (MAX_LEN=" + str(self.MAX_LEN) + ")")
        devices = []

        if True: # fudge for now
            devices.append(myLCD)
            print("id: " + str(myLCD.address))
        else:
            duped_ids = qwiic_serlcd.QwiicSerlcd.available_addresses
            ids = OrderedDict((x, True) for x in duped_ids).keys()

            for id in ids:
                device = qwiic_serlcd.QwiicSerlcd(id)
                if device.begin():
                    devices.append(device)

        self.devices = devices

        for device in self.devices:
            self.__resetText(device)

    def list(self):
        events = "#id:string,name:string,value:float,text:string\n"
        for device in self.devices:
            events += self.__getEvents(device)
        return events

    def __getEvents(self, device):
        # we can't read this, so have to get it from ini
        value = config.getfloat(BRI_CONFIG_SECTION, str(device.address), fallback=0.1)
        # we can't read this either, but meh
        text = ""
        return str(device.address) + "," + str(device.address) + "," + str(value) + "," + text + "\n"
    
    def set(self, id, param, value):
        for device in self.devices:
            if str(device.address) == id:
                #print("setting id:" + id + " param:" + param + " value:" + value)
                if param == "value":
                    # setting brightness can corrupt text, idk why
                    print("setting value to " + str(value))
                    setLum(device, float(value))
                    configWrite(BRI_CONFIG_SECTION, id, value)
                    # fudge: setting the luminance corrupts the text for some reason
                    self.__resetText(device)
                elif param == "text":
                    #print("setting text to " + value)
                    if True: # fancy (faster)
                        self.__setText(device, value)
                    else: # simple
                        device.setCursor(0,0) #lcd.clearScreen()
                        time.sleep(0.1) # https://github.com/sparkfun/qwiic_serlcd_py/issues/11
                        device.print(value)
                else:
                    print("invalid param: " + param)
                return
        print("unrecognised id: " + id)
        
    def __resetText(self, device):
        self.curText  = "`" * self.MAX_LEN

    def __setText(self, device, value):
        oldText = self.curText
        newText = value[0:self.MAX_LEN].ljust(self.MAX_LEN)
        maxLen = self.MAX_LEN

        index = 0
        while index < maxLen:
            # count characters to skip
            while index < maxLen and newText[index] == oldText[index]:
                index = index + 1

            # count characters to write
            start = index
            while index < maxLen and newText[index] != oldText[index]:
                index = index + 1
            run = index - start

            # output any characters
            if run:
                x = int(start % 20)
                y = int(start / 20)
                text = newText[start:start+run]
                if False: # debugs
                    print(str(x) + "," + str(y) + "[" + text + "]")
                #time.sleep(0.5)
                device.setCursor(x, y)
                time.sleep(0.01) # https://github.com/sparkfun/qwiic_serlcd_py/issues/11
                device.print(text)

        self.curText = newText


# see https://github.com/sparkfun/qwiic_bme280_py/tree/main/examples
class Temps(Module):
    def __init__(self):
        print("iterating Temps devices")
        devices = []

        if True: # fudge for now
            devices.append(mySensor)
        else:
            duped_ids = qwiic_bme280.QwiicBme280.available_addresses
            ids = OrderedDict((x, True) for x in duped_ids).keys()
            
            for id in ids:
                device = qwiic_bme280.QwiicBme280(id)
                if device.connected:
                    if device.begin():
                        devices.append(device)

        self.devices = devices

    def list(self):
        events = "#id:string,name:string,value:float\n"
        for device in self.devices:
            events += self.getEvents(device)
        return events

    def getEvents(self, device):
        temp = device.temperature_celsius
        return str(device.address) + "," + str(device.address) + "," + str(temp) + "\n"
    
    def set(self, id, param, value):
        print("Temps: set not implemented")

def run(modules, lcd, sensor, command, params):
    global lum
    if noisy:
        print("command", command)
        print("params", params)
        print("executing command=", str(command), "params=", str(params))
    match command:
        # >> kill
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
        # << kill
        case "list":
            events = ""

            module = params
            if module in modules:
                events = modules[module].list()
            else:
                print("unrecognised module: " + module)

            # returning zero length strings confuses the server
            if len(events) == 0:
                events = "none"
            return events

        case "set":
            # we split in the caller, but deliberately only once to keep 'text' simple
            # so actually split by space here
            all = text.split(' ')
            all.pop(0)

            #print(len(all))
            #print(str(all))

            if len(all) >= 4:
                module = all[0]
                id = all[1]
                param = all[2]
                value = ' '.join(all[3:])
                #print("type:" + type + " id:" + id + " param:" + param + " value:" + value)

                if module in modules:
                    events = modules[module].set(id, param, value)
                else:
                    print("unrecognised module: " + module)
            else:
                print("set: wrong number of params " + str(len(all)))
            return

        case _:
            print("unrecognised")
            if command.startswith("get_"):
                return "error"
            return
        
# read args
try:
    # https://docs.python.org/3/library/getopt.html
    opts, args = getopt.getopt(sys.argv[1:], "w:h:")
except getopt.GetoptError as err:
    print(err)
    sys.exit(1)
for o, a in opts:
    if o == "-w":
        print("set lcd width to " + a)
        LCDs.MAX_WIDTH = int(a)
    elif o in "-h":
        print("set lcd height to " + a)
        LCDs.MAX_LINES = int(a)
    else:
        assert False, "unhandled option"
LCDs.MAX_LEN = LCDs.MAX_WIDTH * LCDs.MAX_LINES

# setup default devices (ideally deprecate this and move more of it into separate classes)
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

# instantiate
modules = {}
modules["buttons"] = Buttons()
modules["twists"] = Twists()
modules["lcds"] = LCDs()
modules["temps"] = Temps()
print("finished creating devices")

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
            reply = run(modules, myLCD, mySensor, command, params)
            if reply:
                connection.send(reply.encode('utf8'))
        except Exception as error:
            print(traceback.format_exc())
    connection.close()
    
