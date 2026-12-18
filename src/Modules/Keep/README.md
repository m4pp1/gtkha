# Function
Maintain a (single) Google Keep list

# Dependencies
apt: none

Modules: VoiceInput is required to be able to Add things

# Related
scripts: ./scripts/keep/run.py

Once configured, you can test this outside gtkha
* server: ./scripts/keep/run.py server
* client: ./scripts/keep/run.py client list

# Config
modules.ini section: none

secrets.ini:
```
[keep]
EMail=<same google email used below to acquire MasterToken below>
MasterToken=<see below>
Shopping=<shopping list id, see below>
```
Once again the issue with multiple lists or users is that we want to keep per-user config 1/ secret 2/ out of the config files.
This Shopping list is arguably an exception.

# Setting up
Email/MasterToken detail, just moved from ./scripts/keep/run.py as it's a passable explanation
```
# api:
# - repo: https://github.com/kiwiz/gkeepapi/
# - docs: https://gkeepapi.readthedocs.io/en/latest/#id4
# 
# as the README.md calls out, you can now use normal google apis (and auth) to access keep, but only if you have an enterprise account (boo).
# gkeepapi is a nice fallback, but to workaround the restriction you need to get a master token for your google account.
# be incredibly careful with it as it's literally a master key :(
#
# setup (i'm venv focussed because that's how python/pip are setup under debian):
# first, create a venv and install gpsoauth
# - (wsl: see note about venvs in ./build.sh)
# - python3 -m venv ~/keep
# - ~/keep/bin/pip3 install gpsoauth
# follow flow described here https://github.com/simon-weber/gpsoauth#alternative-flow
# but note
# - it definitely did hang after clicking "i agree" for me, as it says this is fine
# - the second way of getting the oauth key worked for me: https://github.com/rukins/gpsoauth-java/blob/b74ebca999d0f5bd38a2eafe3c0d50be552f6385/README.md#second-way
#   ie. f12 (for developer tools), application tab, from tree: storage -> cookies, https://accounts.google.com, copy value for oath_token
# - run the one liner, i avoided docker and just used:
#   ~/keep/bin/python3 -c 'print(__import__("gpsoauth").exchange_token(input("Email: "), input("OAuth Token: "), input("Android ID: ")))'
#   enter your email, the oath_token value we got above and an android id (which can simply be 0123456789abcdef)
#   it will dump out a load of json, copy the value for 'Token'
# - use this as your 'MasterToken' value in secrets.ini, set your 'EMail' in there too
# now install gkeepapi into the same venv
# - ~/keep/bin/pip3 install gkeepapi
```
Shopping: ID of your shopping list
* open keep.google.com in a browser
* open the your shopping list
* the address bar should now be https://keep.google.com/u/0/#LIST/SOMETHING
* that SOMETHING is goes in 'Shopping' above
