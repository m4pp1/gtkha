# Purpose
GTK3 based Home-Assistant alike interface to run on Raspberry Pi (or similar Linux device) with a touchscreen.
Intended as something quite minimal, definitely not reliant on a web-browser as my 1Gb Pi 3 couldn't handle one.

- Some of GTK is abstracted, hope is the interface could come from other things
- There is a Source/Device/DeviceUI/Property model and the concept of binding those Properties to UI (also avoiding GTK, possibly pointlessly)
- Property abstraction (rather than just using structs) largely added to try and move toward fetching data from scripts rather than C, with mixed results
- Kinda abstracted some dependencies into Modules, but no concept of anything complex like module dependencies, and we likely wont .so
- Legacy ini based .page config exist, but mainly .yaml using a very basic homegrown parser

# Contributions
- This is a pet project, it has a fair amount of filth as it's something I use every day and function often wins
- I'm not likely to take contributions

# Setup
- see ./build.sh
- dependencies can be reduced, see defines CMakeLists.txt
- for data either use symlink.sh or create your own using the .sample files as reference (these are my working ones)
