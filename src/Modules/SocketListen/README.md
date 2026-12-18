# Function
Trigger things in response to a socket being connected to.

e.g. I've hooked [Motion](https://motion-project.github.io/) to run a local script on the machine which sends me a packet.
We listen on the socket and run the payload when we get a connection.
Detail below.

# Dependencies
apt: base libcurl

Modules: none

# Config
modules.ini section: 

This example setup listens on the specified port, then triggers a flip to the camera page and turn on a light.
That behaviour can be disabled via a switch (which also has a light).
You can see this using conditional bangs to read from a sparkfun device, setting the visible page, unblanking (screensaver module) and setting a sparkfun device light

```
[SocketListen]
# check red clear, if it is continue command chain
60069=!sf_flipped_get_bool sfButton 111 flag && !stack_setpage Camera && !ss_unblanknow && !sf_set sfButton 112 flag 1
```

secrets.ini: none

# Setting up
pi2-ir's motion.conf
```
on_event_start /home/pi/trigger.sh %f
```

pi2-ir's trigger.sh
```
#!/bin/bash
cd "$(dirname "$0")"

# (bunch of stuff which isn't really relevant omitted)

# trigger pc
./flashPC.py # tbh you could maybe extend to call multiple times with various machine names
```

flashPC.py (replicated in all its bugginess):
```
#!/usr/bin/python
import socket
import syslog

host = 'gtkha' # explicit name of the pc to notify
port = 60069
timeout = 1.0 # seconds

address = (host,port)
try:
        sock = socket.create_connection(address, timeout);
        sock.connect((host,port))
        print "success"
        #sock.shutdown()

        #system('logger -s \"caught webcam event\"')
        syslog.syslog("caught webcam event")

except socket.error, msg:
        print "flashPC failed"
```

At some point I hope to flesh this out into a simple server running on the same machine as Motion, eg.
* clients connect to it, it registers their ip
* when the event fires, we send the notify to all registered ips
* periodically we ping registered ips to see if they have died (and should be unregistered), or maybe we rely on the clients to send keepalive style packets
