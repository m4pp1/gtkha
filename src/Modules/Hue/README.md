# Function
Enumerate and control Hue devices via libcurl

This is largely deprecated in favour of a python script, but that has the same setup requirements

# Dependencies
apt: base libcurl

Modules: none

# Related
This is my original implentation, which you'd enable with
```
[modules]
Hue=
```
However, i generally now use the script version (written as a test of the script system)
```
[script]
script=./scripts/hue.py
alias=hue
```
Both have the same secrets requirements

# Config
modules.ini section: see above

secrets.ini:
```
[hue]
server=<IP of your hub>
key=<api key, see below>
```

# Setting up
See https://developers.meethue.com/hue-api/v2/getting-started/
* Per it's suggestion you can get your IP from the HUE app. At time of writing: Settings -> My Homes -> Home (...) -> Hue Bridge -> IP Address
* Open that ip in a browser, eg. http://192.168.86.28/debug/clip.html (idk why the url is currently wrong in their docs), fill in form as follows
  * URL: /api
  * Message Body: {"devicetype":"gtkha#home", "generateclientkey":true}
  * Click: POST
* Response will say "Link button not pressed", press the button on your hue hub and retry
* Response will now give a username and client key. Confusingly, the 'username' is what we need for an apikey
