# Function
Expose a public web-server which other modules can use WebHook interface to register with.

This is quite useful for getting horribly long urls from your work PC to BrowserModule or MediaModule

# Dependencies
apt: none

Modules: none

# Config
modules.ini: if you want to listen on a port other than 80, specify it here
```
[WebServer]
port=6900
```

# Bangs
