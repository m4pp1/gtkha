#!/home/mappy/sparkenv/bin/python
# ^ run sparkfun stuff with a custom env (annoyingly, doesn't accept ~)
# - virtual environments: http://rptl.io/venv
#   - ie. python -m venv PATH # relative to cwd
#   - <venv_path>/bin/activate
#   - stuff # iic i still needed to path python when running it, so it's unclear what this accomplished
#   - deactivate
# - sparkfun
#   - shim guide: https://learn.sparkfun.com/tutorials/qwiic-shim-for-raspberry-pi-hookup-guide
#   - just use this: https://learn.sparkfun.com/tutorials/qwiic-shim-kit-for-raspberry-pi-hookup-guide
#     obvs turn on i2c
#     sparkenv/bin/python -m pip install --upgrade pip
#     sparkenv/bin/pip install sparkfun_qwiic
#     git clone https://github.com/sparkfun/Qwiic_9DoF_IMU_ICM20948_Py
#     cd yada
#     python ex1_qwiic_ICM20948.py
#   - lcd api: https://qwiic-serlcd-py.readthedocs.io/en/latest/apiref.html
import qwiic_serlcd, qwiic_icm20948, time, sys

myLCD = qwiic_serlcd.QwiicSerlcd()
if myLCD.connected == False:
    print("The Qwiic SerLCD device isn't connected to the system. Please check your connection", file=sys.stderr)
    exit(1)

# by default when we set the backlight it'll tediously display r,g,b it's setting, we don't want that
myLCD.disableSystemMessages()

# set rgb
lum = 25 # 255
myLCD.setBacklight(lum, lum, lum)

myLCD.clearScreen()
myLCD.print(time.strftime("%H:%M:%S", time.localtime()))	
