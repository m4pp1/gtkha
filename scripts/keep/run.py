#!/home/mappy/keep/bin/python3
# for setup see src/Modules/Keep/README.md
import gkeepapi, json, os.path, sys, configparser, socket, traceback, signal
from enum import Enum

config = configparser.ConfigParser(strict = False)
config.read('data/secrets.ini')
section = config['keep']
master_token = section['MasterToken'] # dictionary test: if 'server' in section:
email = section['EMail']
note_name = section['Shopping']

cache_name = "data/transient_keep.json"
port = 60243
noisy = False
delimiter = "/" # beware

is_server = False

def log(text):
	prefix = ""
	out = sys.stdout
	if is_server:
		prefix = "[keep] "
	else:
		out = sys.stderr

	print(prefix + text, file=out)

def fatal(*args, **kwargs):
	log(args, kwargs)
	sys.exit(1)

# server functionality
class Server:
	def __init__(self, keep):
		serversocket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
		try:
			serversocket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
			serversocket.bind(('localhost', port))
			serversocket.listen(5) # become a server socket, maximum N connections
		except socket.error as msg:
			log("socket binding error: " + str(msg))
			exit(1)

		# our try/except will handle ^C
		try:
			# also register a sigterm handler to catch being killed, which will trigger ^C
			# note this doesn't handle kill -9
			def handle_sigterm(signum, frame):
				raise KeyboardInterrupt()
			signal.signal(signal.SIGTERM, handle_sigterm)

			while True:
				connection, address = serversocket.accept()
				log("connection from: " + str(address))

				file = connection.makefile('rw', encoding='utf8', newline="\n")
				log("waiting")
				text = file.readline()

				if text:
					# sync changes to keep (mainly an issue when multiple clients)
					# - list: needs a sync before (to fetch any stale data, or we lag)
					# - set/add: need a sync after (to write the data)
					# this creates command decoding issues, we either
					# - decode the command first to know which whether to sync before or after,
					#   which risks duplicating logic
					# - or we just do the lazy option and sync both before and after
					# for now i'll go with the latter, as (incremental) syncs seem quite fast
					log("sync changes: pre")
					keep.sync()

					text = text.rstrip("\r\n")
					if len(text) > 0:
						if noisy:
							log("received: " + text)
						try:
							args = text.split(delimiter)
							self.run(keep, args, file)
						except Exception as error:
							log(traceback.format_exc())
						file.flush()

					# sync changes to keep
					log("sync changes: post")
					keep.sync()

				file.close()
				connection.close()

				log("connection closed")
		except KeyboardInterrupt:
			log("keyboard interrupt")
		finally:
			log("write cache")
			state = keep.dump()
			fh = open(cache_name, 'w')
			json.dump(state, fh)
			log("done")
	
	def run(self, keep, args, file):
		for arg in args:
			log("arg: " + arg)

		note = keep.get(note_name)
		if note == None:
			log("failed to find shopping list")
			return

		cmd = args[0]
		if cmd == "list":
			for n in note.items:
				int_checked = "1" if n.checked else "0"
				file.write(n.text + "\t" + int_checked + "\n")
		elif cmd == "set":
			if len(args) >= 3:
				itemName = args[1]
				newState = args[2]

				found = False
				for n in note.items:
					if n.text == itemName:
						found = True
						n.checked = (newState == "1")

						log("new checked state: " + str(n.checked))
						break

				if not found:
					log(itemName + ": not found")

			else:
				log(cmd + ": insufficient parameters")
		elif cmd == "add":
			if len(args) >= 2:
				itemName = args[1]

				item = note.add(itemName, False, gkeepapi.node.NewListItemPlacementValue.Top)
			else:
				log(cmd + ": insufficient parameters")

		else:
			log(cmd + ": unrecognised command")

		#file.write("\n")

# client functionality
def client(args):
	text = delimiter.join(map(str, args))
	text += "\n"

	clientsocket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
	clientsocket.connect(('localhost', port))

	clientsocket.send(text.encode('utf8'))
	file = clientsocket.makefile('r', encoding='utf8', newline="\n")

	while True:
		if noisy:
			log("waiting for reply")
		line = file.readline()
		if not line:
			break
		line = line.rstrip("\r\n")
		#log("got: " + line)
		print(line)

	file.close() # we aren't using 'with' so need to manually close

	if noisy:
		log("done")

# main
args = sys.argv[1:]
if len(args) >= 1:
	command = args[0]
	args = args[1:]
	if command == "server":
		is_server = True

		# start api
		keep = gkeepapi.Keep()

		# load cache if available
		if os.path.isfile(cache_name):
			# cache gets corrupted weirdly often, don't break
			try:
				log("loading cache")
				fh = open(cache_name, 'r')
				state = json.load(fh)
				keep.restore(state)
			except:
				log("cache load failed, deleting cache")
				os.remove(cache_name)

		# auth and sync
		log("auth & sync (note: first time syncs take a while)")
		success = keep.authenticate(email, master_token)
		log("post-auth sync")
		keep.sync() # i think this is probably redundant, even if we had cache contents
		log("sync complete")

		server = Server(keep)

	elif command == "client":
		client(args)
	else:
		log("unknown mode: server, client")
else:
	log("no mode given: server, client or now")
