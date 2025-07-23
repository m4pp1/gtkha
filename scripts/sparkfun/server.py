#!/home/mappy/sparkenv/bin/python
import qwiic_serlcd # obviously these things should be optional
import qwiic_bme280 # me too
import qwiic_button
import sys
import socket

noisy = False
port = 60242
lum = 0.1 # there is no api for getitng the current luminance, so this will have to do

def setLum(lcd, flum):
    ilum = int( flum * 255.0 )
    lcd.setBacklight(ilum, ilum, ilum)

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
        case "get_buttons":
            events = ""
            if redButton:
                #print("checking pressed")
                while redButton.is_pressed_queue_empty() == False:
                    redButton.pop_pressed_queue()
                    events += "pressed"
                #print("checking clicked")
                while redButton.is_clicked_queue_empty() == False:
                    redButton.pop_clicked_queue()
                    events += "clicked"
                if len(events) == 0:
                    events = "none"
                #print("returning [" + events + "]")
                return events
            return str(False)
        case _:
            print("unrecognised")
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
redButton = None

button = qwiic_button.QwiicButton(111)
if button.is_connected():
    if button.begin():
        redButton = button
        
# https://stackoverflow.com/questions/7749341/basic-python-client-socket-example
serversocket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
try:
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
