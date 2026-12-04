#!/bin/python3
# google wrote the bulk of this
import os
import signal
import subprocess
import sys

name = None

def run_and_stream(args):
	# Start the child in its own process group (works on both Linux & macOS)
	proc = subprocess.Popen(
		args,
		stdout=subprocess.PIPE,
		stderr=subprocess.STDOUT,  # Merge stderr into stdout
		stdin=subprocess.DEVNULL,  # Prevent child from hanging on stdin
		text=True,                 # Decode bytes to str automatically
		bufsize=1,                 # Line-buffered reading on the parent side
		start_new_session=True,    # Equivalent to setsid() / new process group
	)

	def cleanup(signum=None, frame=None):
		if proc.poll() is None:
			try:
				# Kill the entire child process group
				os.killpg(proc.pid, signal.SIGTERM)
				proc.wait(timeout=2)
			except subprocess.TimeoutExpired:
				os.killpg(proc.pid, signal.SIGKILL)
			except ProcessLookupError:
				pass
		if signum is not None:
			sys.exit(128 + signum)

	# Forward SIGINT (Ctrl+C) and SIGTERM to the child process group
	signal.signal(signal.SIGINT, cleanup)
	signal.signal(signal.SIGTERM, cleanup)

	try:
		# Read output line-by-line as it arrives
		for line in proc.stdout:
			print("[" + name + "] " + line, end="")
	finally:
		cleanup()

	return proc.wait()

os.environ["PYTHONUNBUFFERED"] = "1";
args = sys.argv[1:]
name = args.pop(0)
exit_code = run_and_stream(args)

#print(f"Exited with status: {exit_code}")
