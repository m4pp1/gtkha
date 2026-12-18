# Function
Temperature control of Nest thermostat.

As this is implemented as a Source, you also get a 'enable' button. The button can be 'pressed' to set a target temperature and becomes unpressed when it reaches it.
The current temperature is shown in brackets on the button's label

# Dependencies
apt: base libcurl

Modules: none

# Config
modules.ini section: none

secrets.ini:
```
[nest]
ClientID=<BLAH.apps.googleusercontent.com>
ClientSecret=<BLAH>
RefreshToken=<BLAH>
ProjectID=<BLAH>
```

# Setting up
This also needs Google auth, see README of Calendar.
AFAICS some if this is described in https://developers.google.com/nest/device-access/get-started

ProjectID will be shown on beneath the project you create, can be seen here: https://console.nest.google.com/device-access/project-list
