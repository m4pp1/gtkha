# install dracula colour theme:
- dracula theme: https://draculatheme.com/gtk
- git clone https://github.com/dracula/gtk/
- mv 'gtk' directory to /usr/share/themes and rename 'gtk' to 'Dracula'

they also have an icon pack but i'm not nuts about it

you can view icons (for reference) with gtk3-icon-browser from: apt install "gtk-3-examples"
on a limited size display:
- use cursor keys to select section
- use mouse wheel to browse icons

# configuring themes in gtkha
- see theme.ini

# configuring themes globally under wayland
general notes
- the below specifically refers to Wayland
- below, 'reset' refers to default pi light theme in trixie
- you can change these while apps are running, it's dynamic (though run.sh forces the GTK_THEME)

org.gnome.desktop.interface gtk-theme
- show:  gsettings get org.gnome.desktop.interface gtk-theme
- path:  /usr/share/themes
- set:   gsettings set org.gnome.desktop.interface gtk-theme "Dracula"
- reset: gsettings set org.gnome.desktop.interface gtk-theme "PiXtrix"

org.gnome.desktop.interface icon-theme
- show:  gsettings get org.gnome.desktop.interface icon-theme
- path:  /usr/share/icons
- set:   gsettings set org.gnome.desktop.interface icon-theme gnome
- reset: gsettings set org.gnome.desktop.interface icon-theme PiXtrix
- caveat
  - gnome is a bit of an odd theme, if you have apt package gnome-icon-theme
    (no longer installed by default) you get colour icons, else you get mono ones
    and you'll find gtk3-icon-browser shows mono ones for both normal and symbolic
  - in theory you can force icon-theme Adwaita to get the new ones, but this didn't work for me

org.gnome.desktop.wm.preferences theme
- i ignored this, but it also exists

# touchscreen
- i haven't any luck getting gtk to work as i'd like with touchscreen on either pi or chromebook.
  in dracula (and likely others): if you leave your mouse over a toggle button you've just toggled to 'off'
  then it appears in the pressed state, which is confusing
- there is some other touchscreen nuance in the source/scripts, search #labwc-touch
- this once existed: gtk-touchscreen-mode
  https://docs.gtk.org/gtk3/property.Settings.gtk-touchscreen-mode.html
  the flag can still be set, but has no effect.
  code to set is roughly here: https://docs.gtk.org/gtk3/class.Settings.html
  i just did the main set in my GtkActivate()
- i could see description of hover state (afaics aka GTK_STATE_PRELIGHT)
  and that this state was managed by GTK_CROSSING_POINTER logic,
  mainly within GtkEventControllerMotion - but i couldn't see anything
  which would let me disable this functionality. 
  iirc x11 behaved a bit better than wayfire/labwc, but maybe this is 'rose tinted spectacles' on my part
- gtk themeing has these applicable states
  - hover: mouse is over it (you can replicate this over 'screen sharing' by moving the mouse over control).
    this is also the state if you effectively left the mouse over it on a touch screen 
	(ie. it was the last thing you clicked)
  - active: touchscreen 'pressed' over it (equivalent of: mouse hover + left mouse button held down)
  - checked: it's genuinely in the pressed state (ie. a toggle button in its "on" state)
  - note that if you hover/active over a checked button, the 'checked' themeing takes priority
- for dracula theme, my hacks are below, with these aims:
  - we don't want ANY 'hover' themeing (i don't care when the 'mouse' is over a control)
  - we want some 'active' themeing (touch is held over a button), 
    but it should be subtle and we should clearly be able to distinguish it from a toggle button being in its on state

```
/usr/share/themes/Dracula/gtk-3.20/gtk.css
  ...
  notebook > header > tabs > arrow:hover,
  /*button:hover*/button:active {
    color: #f8f8f2;
    outline-color: rgba(248, 248, 242, 0.3);
    /*background-color: rgba(174, 123, 248, 0.5);*/
    background-color: rgba(70, 72, 84, 0.6);
    text-shadow: none;
    box-shadow: inset 0px 1px 0px 0px rgba(255, 255, 255, 0.1), inset 0px -1px 0px 0px rgba(0, 0, 0, 0.1);
    -gtk-icon-effect: highlight; }
  notebook > header > tabs > arrow:active, notebook > header > tabs > arrow:checked,
  /*button:active,*/
  button:checked {
    color: #f8f8f2;
    outline-color: rgba(248, 248, 242, 0.3);
    background-color: rgba(174, 123, 248, 0.5);
    text-shadow: none;
    box-shadow: inset 0px 1px 0px 0px rgba(255, 255, 255, 0.1), inset 0px -1px 0px 0px rgba(0, 0, 0, 0.1);
    transition-duration: 50ms; }
```
