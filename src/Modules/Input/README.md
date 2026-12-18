# Function
Trigger things from key events.

Since it just listens for keys, you can use any HID device.

I can't find mine, but this kind of thing https://www.amazon.co.uk/Controller-Vaydeer-Multimedia-Controll-Function-black/dp/B08V4ZB5MV 
will send key inputs and volume up/down and may have reprogramming software (often windows only).

Similarly perhaps you can use an IR remote with FLIRC #itstimetogetcreative

# Dependencies
apt: none

Modules: none

# Config
Key=<command or !bang>
```
[Input]
(=!wheel_scroll -1
```
