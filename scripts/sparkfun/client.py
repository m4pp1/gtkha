#!/home/mappy/sparkenv/bin/python
import socket
import time
import sys

port = 60242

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
clientsocket.connect(('localhost', port))
clientsocket.send(text.encode('utf8'))
if command.startswith("get_") or command == "list":
    reply = clientsocket.recv(256)
    print(reply.decode('utf8'))
