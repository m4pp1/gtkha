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

def sfPrint(str):
	print("[sparkfun-server] " + str)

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

# workaround
resetLCD = False

# config
CONFIG_FILENAME = str(Path.home()) + '/mappy-sparkfun.ini'
BRI_CONFIG_SECTION = 'lcd-bri'
ENABLED_CONFIG_SECTION = 'lcd-enabled'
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
        sfPrint("iterating Buttons devices")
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
                    sfPrint("debounce: " + str(device.get_debounce_time()))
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
                #sfPrint("available")
                if device.is_button_pressed() == False:
                    #sfPrint("release")
                    events.append("clicked")
                #else:
                #    sfPrint("press")
                device.clear_event_bits()
            #time.sleep(0.1) # moved to the end of list()
        else:
            # seems less reliable

            #sfPrint("checking pressed")
            while device.is_pressed_queue_empty() == False:
                time.sleep(0.001)
                device.pop_pressed_queue()
                events.append("pressed")

            #sfPrint("checking clicked")
            while device.is_clicked_queue_empty() == False:
                time.sleep(0.001)
                device.pop_clicked_queue()
                events.append("clicked")

        #sfPrint("returning [" + events + "]")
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
                    sfPrint("Buttons.set() invalid param: " + param)
                return
        sfPrint("Buttons.set() unrecognised id: " + id)


# see https://github.com/sparkfun/qwiic_twist_py/tree/main/examples
class Twists(Module):
    def __init__(self):
        sfPrint("iterating Twists devices")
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
                    sfPrint("Twists.set() invalid param: " + param)
                return
        sfPrint("Twists.set() unrecognised id: " + id)


# see https://github.com/sparkfun/qwiic_serlcd_py/tree/main/examples
class LCDs(Module):
    MAX_WIDTH = 20
    MAX_LINES = 4
    MAX_LEN = MAX_WIDTH * MAX_LINES
    DEFAULT_LUM = 0.1

    def __init__(self):
        sfPrint("iterating LCDs devices (MAX_LEN=" + str(self.MAX_LEN) + ")")
        devices = []

        duped_ids = qwiic_serlcd.QwiicSerlcd.available_addresses
        ids = OrderedDict((x, True) for x in duped_ids).keys()

        for id in ids:
            device = qwiic_serlcd.QwiicSerlcd(id)
            if device.connected: # .begin() fails
                devices.append(device)
                # by default when we set the backlight it'll tediously display r,g,b it's setting, we don't want that
                device.disableSystemMessages()
                # hack for cursor issues elsewhere
                device.clearScreen()
                # apply from config
                self.__updateLum(device)

        self.devices = devices

        for device in self.devices:
            self.__resetText(device)

    def list(self):
        events = "#id:string,name:string,value:float,flag:bool,text:string\n"
        for device in self.devices:
            events += self.__getEvents(device)
        return events

    def __getEvents(self, device):
        # we can't read these, so have to get them from ini
        value = config.getfloat(BRI_CONFIG_SECTION, str(device.address), fallback=self.DEFAULT_LUM)
        flag = config.getboolean(ENABLED_CONFIG_SECTION, str(device.address), fallback=True)
        # we can't read this either, but meh
        text = ""
        return str(device.address) + "," + str(device.address) + "," + str(value) + "," + str(flag) + "," + text + "\n"
    
    def set(self, id, param, value):
        for device in self.devices:
            if str(device.address) == id:
                #sfPrint("setting id:" + id + " param:" + param + " value:" + value)
                if param == "value":
                    sfPrint("setting value to " + str(value))
                    configWrite(BRI_CONFIG_SECTION, id, value)
                    self.__updateLum(device)
                    # fudge: setting the luminance corrupts the text for some reason
                    self.__resetText(device)
                elif param == "flag":
                    sfPrint("setting flag to " + str(value))
                    configWrite(ENABLED_CONFIG_SECTION, id, value)
                    self.__updateLum(device)
                    # fudge: setting the luminance corrupts the text for some reason
                    self.__resetText(device)
                elif param == "text":
                    #sfPrint("setting text to " + value)
                    if True: # fancy (faster)
                        self.__setText(device, value)
                    else: # simple
                        device.setCursor(0,0) #lcd.clearScreen()
                        time.sleep(0.1) # https://github.com/sparkfun/qwiic_serlcd_py/issues/11
                        device.print(value)
                elif param =="reset":
                    global resetLCD
                    resetLCD = True
                else:
                    sfPrint("LCDs.set() invalid param: " + param)
                return
        sfPrint("LCDs.set() unrecognised id: " + id)
        
    def __updateLum(self, device):
        value = config.getfloat(BRI_CONFIG_SECTION, str(device.address), fallback=0.1)
        flag = config.getboolean(ENABLED_CONFIG_SECTION, str(device.address), fallback=True)
        if not flag:
            value = 0
        self.__setLum(device, value)

    def __setLum(self, device, flum):
        ilum = int( flum * 255.0 )
        device.setBacklight(ilum, ilum, ilum)

    def __resetText(self, device):
        self.curText  = "`" * self.MAX_LEN

    def __setText(self, device, value):
        oldText = self.curText
        newText = value[0:self.MAX_LEN].ljust(self.MAX_LEN)
        maxLen = self.MAX_LEN
        #sfPrint("[" + oldText + "] -> [" + newText + "]")

        # we almost always want to run this path,
        # but when have an i2c error we get display corruption
        incremental = True

        global resetLCD
        if resetLCD:
            sfPrint("resetLCD triggered. sending full text") # debug log, as this path is bad
            incremental = False
            resetLCD = False

        if incremental:
            # incremental change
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
                    x = int(start % self.MAX_WIDTH)
                    y = int(start / self.MAX_WIDTH)
                    text = newText[start:start+run]
                    if False: # debugs
                        sfPrint(str(x) + "," + str(y) + "[" + text + "]")
                    #time.sleep(0.5)
                    device.setCursor(x, y)
                    time.sleep(0.01) # https://github.com/sparkfun/qwiic_serlcd_py/issues/11
                    device.print(text)
        else:
            # full write (slow)
            device.setCursor(0, 0)
            device.print(newText)

        self.curText = newText


# see https://github.com/sparkfun/qwiic_bme280_py/tree/main/examples
class Temps(Module):
    def __init__(self):
        sfPrint("iterating Temps devices")
        devices = []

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
        sfPrint("Temps: set not implemented")

def run(modules, command, params):
    global lum
    if noisy:
        sfPrint("command:" + command)
        sfPrint("params:" + str(params))
        sfPrint("executing command:" + str(command) + " params:" + str(params))
    match command:
        case "list":
            events = ""

            dumpModules = False
            if len(params) == 0:
                sfPrint("no module specified")
                dumpModules = True
            else:
                module = params
                if module in modules:
                    events = modules[module].list()
                else:
                    sfPrint("unrecognised module: '" + module + "'")
                    dumpModules = True

            if dumpModules:
                for module in modules:
                    sfPrint("module: " + module)

            # returning zero length strings confuses the server
            if len(events) == 0:
                events = "none"
            return events

        case "set":
            # we split in the caller, but deliberately only once to keep 'text' simple
            # so actually split by space here
            all = text.split(' ')
            all.pop(0)

            #sfPrint(len(all))
            #sfPrint(str(all))

            if len(all) >= 4:
                module = all[0]
                id = all[1]
                param = all[2]
                value = ' '.join(all[3:])
                #sfPrint("type:" + type + " id:" + id + " param:" + param + " value:" + value)

                if module in modules:
                    events = modules[module].set(id, param, value)
                else:
                    sfPrint("unrecognised module: " + module)
            else:
                sfPrint("set: wrong number of params " + str(len(all)))
            return

        case _:
            sfPrint("unrecognised")
            if command.startswith("get_"):
                return "error"
            return
        
# read args
try:
    # https://docs.python.org/3/library/getopt.html
    opts, args = getopt.getopt(sys.argv[1:], "w:h:")
except getopt.GetoptError as err:
    sfPrint(err)
    sys.exit(1)
for o, a in opts:
    if o == "-w":
        sfPrint("set lcd width to " + a)
        LCDs.MAX_WIDTH = int(a)
    elif o in "-h":
        sfPrint("set lcd height to " + a)
        LCDs.MAX_LINES = int(a)
    else:
        assert False, "unhandled option"
LCDs.MAX_LEN = LCDs.MAX_WIDTH * LCDs.MAX_LINES

# instantiate
modules = {}
modules["sfButton"] = Buttons()
modules["sfTwist"] = Twists()
modules["sfLCD"] = LCDs()
modules["sfTemp"] = Temps()
sfPrint("finished creating devices")
sfPrint("")

# https://stackoverflow.com/questions/7749341/basic-python-client-socket-example
serversocket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
try:
    serversocket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    serversocket.bind(('localhost', port))
    serversocket.listen(5) # become a server socket, maximum 5 connections
except socket.error as msg:
    sfPrint("Socket binding error: " + str(msg))
    exit(1)

while True:
    connection, address = serversocket.accept()
    bytes = connection.recv(256)
    text = bytes.decode('utf8')
    if len(text) > 0:
        if noisy:
            sfPrint("received: " + text)
        try:
            all = text.split(' ', 1)
            if len(all) > 1:
                (command,params) = all
            else:
                command = text
                params = []
            reply = run(modules, command, params)
            if reply:
                connection.send(reply.encode('utf8'))
        except Exception as error:
            sfPrint(traceback.format_exc())
            resetLCD = True
    connection.close()
