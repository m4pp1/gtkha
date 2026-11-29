#!/home/mappy/keep/bin/python3
#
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
import gkeepapi, json, os.path, sys, configparser

config = configparser.ConfigParser(strict = False)
config.read('data/secrets.ini')
section = config['keep']
master_token = section['MasterToken'] # dictionary test: if 'server' in section:
email = section['EMail']

note_name = '1-R07REu0uS1vQHzJqxZFGrIjqQRgJbXmAUQjLUniTuiqaDKL0cfY2YnoVIkAvsQ'
cache_name = "data/transient_keep.json"

def eprint(*args, **kwargs):
    print(*args, file=sys.stderr, **kwargs)

eprint("startup")
keep = gkeepapi.Keep()

# load cache if available
if os.path.isfile(cache_name):
	fh = open(cache_name, 'r')
	state = json.load(fh)
	keep.restore(state)

# auth and sync
eprint("auth & sync")
success = keep.authenticate(email, master_token)
eprint("post-auth sync")
keep.sync() # i think this is probably redundant, even if we had cache contents
eprint("sync complete")

# TODO: bad hardcode, pass this in
note = keep.get('1-R07REu0uS1vQHzJqxZFGrIjqQRgJbXmAUQjLUniTuiqaDKL0cfY2YnoVIkAvsQ')
if note == None:
	eprint("failed to find shopping list")
	sys.exit(1)

# process commands
args = sys.argv[1:]
dirty = False
if len(args) >= 1:
	cmd = args[0]
	if cmd == "list":
		for n in note.items:
			int_checked = "1" if n.checked else "0"
			print(n.text + "\t" + int_checked)
	elif cmd == "set":
		if len(args) >= 3:
			itemName = args[1]
			newState = args[2]

			found = False
			for n in note.items:
				if n.text == itemName:
					found = True
					n.checked = (newState == "1")

					eprint("new checked state: " + str(n.checked))
					dirty = True
					break

			if not found:
				eprint(itemName + ": not found")

		else:
			eprint("insufficient parameters")
	elif cmd == "add":
		if len(args) >= 2:
			itemName = args[1]

			item = note.add(itemName, False, gkeepapi.node.NewListItemPlacementValue.Top)

			dirty = True
		else:
			eprint("insufficient parameters")

	else:
		eprint("unrecognised command")

else:
	eprint("no params")

if dirty:
	keep.sync()

# write state
state = keep.dump()
fh = open(cache_name, 'w')
json.dump(state, fh)
