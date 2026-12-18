# Function
Show weather for the next few hours

Supports nodes 'openMeteo' and 'openMeteoSmall'

Actual layout and stats are hardcoded (see OpenMeteo.cpp and Weather.cpp)

# Dependencies
apt: base libcurl

Modules: none

# Config
modules.ini section: none

secrets.ini: (in secrets as i don't want to dox myself, downside: you can't have multiple locations)
```
[Weather]
latitude=<BLAH>
longitude=<BLAH>
```

# Setting up
External icons are required, but are automatically downloaded by ./setupWeather.py, called from ./build.sh
