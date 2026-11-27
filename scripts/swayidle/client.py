#!/usr/bin/env python3
import socket
import time
import sys

port = 60001

args = sys.argv[1:]

text = 'hello'
text = 'text ' + time.strftime("%H:%M:%S", time.localtime())
text = str(args) # i think this is introducing the ['a','b','c'] stuff

command = ""
text = ""
for i in range(1, len(sys.argv)):
    arg = sys.argv[i]
    if i > 1:
        text += " "
    else:
        command = arg
    text += arg

clientsocket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
clientsocket.settimeout(5) # preferable than None, at least if we lose connection it will hopefully now die
clientsocket.connect(('localhost', port))
clientsocket.send(text.encode('utf8'))
