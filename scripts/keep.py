#!/home/mappy/keep/bin/python3
#
# https://github.com/kiwiz/gkeepapi/
# docs: https://gkeepapi.readthedocs.io/en/latest/#id4
import gkeepapi, json, os.path, sys

master_token = None
email = None

note_name = '1-R07REu0uS1vQHzJqxZFGrIjqQRgJbXmAUQjLUniTuiqaDKL0cfY2YnoVIkAvsQ'
cache_name = "data/transient_keep.json"

args = sys.argv[1:]
cmd = None
while len(args):
	arg = args.pop(0)
	#eprint("got arg: " + arg)
	if arg == "--token":
		master_token = args.pop(0)
		#eprint("got token: " + master_token)
	elif arg == "--email":
		email = args.pop(0)
		#eprint("got email: " + email)
	else:
		cmd = arg

if master_token == None or email == None:
	print("either -token and -email were not specified")
	sys.exit(1)

def eprint(*args, **kwargs):
    print(*args, file=sys.stderr, **kwargs)

eprint("startup")
keep = gkeepapi.Keep()

if os.path.isfile(cache_name):
	fh = open(cache_name, 'r')
	state = json.load(fh)
	keep.restore(state)

eprint("auth & sync")
success = keep.authenticate(email, master_token)
eprint("post-auth sync")
keep.sync()
eprint("sync complete")

state = keep.dump()
fh = open(cache_name, 'w')
json.dump(state, fh)

note = keep.get('1-R07REu0uS1vQHzJqxZFGrIjqQRgJbXmAUQjLUniTuiqaDKL0cfY2YnoVIkAvsQ')
if note != None:
	for n in note.items:
		int_checked = "1" if n.checked else "0"
		print(n.text + "\t" + int_checked)
