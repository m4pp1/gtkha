# Function
Show calendar events for next week

# Dependencies
apt: base libcurl

Modules: none

# Config
modules.ini section: none

secrets.ini:
```
[calendar]
ClientID=<BLAH.apps.googleusercontent.com>
ClientSecret=<BLAH>
RefreshToken=<BLAH>
```

# Setting up
Google auth is fairly painful, I'll write copy/paste quickly here from Calendar.cpp
```
	// for getting a refresh token, see scripts/auth/
	// - dumpcode.php describes how to set up a web server
	// - run the two other scripts in sequence, following instruction (mainly in the .sh files)
	// you should get some json returned, the refresh_token is our refreshToken
```
I will endevour to describe this process better in the future, several other online resources will help, eg. primers for Home Assistant 
