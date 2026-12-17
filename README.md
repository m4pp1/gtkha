# Purpose
GTK3 based Home-Assistant alike interface to run on Raspberry Pi (or similar Linux device) with a touchscreen.
Intended as something quite minimal, definitely not reliant on a web-browser as my 1Gb Pi 3 couldn't handle one.

- YAML based layout definition with cutdown homebrew loader. Layout supports hierarchies of pages using containing box/grid packing. Beneath these are more functional nodes
- GTK is largely abstracted, with the hope we could support other UI models
- Source/Device/DeviceUI/Property model for gathering multiple Devices state from a Source in one call (eg. Hue). Simpler inputs can instead be implemented in a single LayoutNode class
- Property abstraction (rather than just using c structs) largely added to try and move toward fetching data from scripts rather than C, with mixed results.
  This is also convenient for binding LayoutNode/Device properties to their UIControls (clearly GTK also supports this)
- Intention is that anything non-generic goes in Modules (though there is no concept of anything complex like module dependencies - we likely wont use .so)

# Images

You too can have blu-tac covered cack on your desk:

<img src="preview/desk.png" width="320"/>

Hue & Nest:

<img src="preview/page-lights.png" width="320"/>

Alsa:

<img src="preview/page-audio.png" width="320"/>

MPV/MPD library and video:

<img src="preview/page-medialib.png" width="320"/>

<img src="preview/page-video.png" width="320"/>

# Beware
- This is a pet project, it has a fair amount of filth as it's something I use every day and function often wins
- See https://github.com/m4pp1/public/blob/main/BEWARE.md

# Setup
- See ./build.sh (sorry, this is currently awful, i'll try to improve)
- Dependencies can be reduced, see defines CMakeLists.txt
- For data either use symlink.sh, or create your own using the .sample files as reference (these are my working ones)
