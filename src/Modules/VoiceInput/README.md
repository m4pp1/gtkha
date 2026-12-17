# Function
vosk-backed speech to text interface, see https://alphacephei.com/vosk/

# Config
## Modules.ini
```
[VoiceInput]
# list card ids: pactl list short sources | awk '{ print $2 }'
device=alsa_input.usb-Creative_Technology_Ltd_Sound_Blaster_Play__3_YDSB1730327003785P-00.analog-stereo
# optionally, set server
server=ws://bigpi:2700
```

# Scripts
scripts/speech_to_text.sh

# Setup
* create a venv:
  ```
  python3 -m venv ~/vosk
  ```
* populate it:
  ```
  ~/vosk/bin/pip3 install vosk
  ```
* optionally apply the server setup

# Server-Client
at time of writing, the version of vosk in debian pip isn't great for use with a server.
i'm running gktha on a pi3 and as i've got a billion pi's, so i also setup vosk on a server.
this setup has a few quirks, described below.

## Server
* setup the venv and populated it as above
* from vosk...
  ```
  cd ~/vosk
  ```
* clone the server repo:
  ```
  git clone https://github.com/alphacep/vosk-server
  ```
* download a model (populates /home/mappy/.cache/vosk/vosk-model-small-en-us-0.15)
  ```
  cd vosk-server
  ~/vosk/bin/vosk-transcriber --input ./websocket/test.wav
  cd ..
  ```
* fix the server for latest websocksets, edit websocket/asr_server.py
  ```
  #async def recognize(websocket, path):
  async def recognize(websocket):
  ```
* create server script: ~/vosk/mappy_server.sh
  ```
  #!/bin/bash
  cd "$(dirname "$0")"
  # model was gathered by running: ~/vosk/bin/vosk-transcriber --input vosk-server/websocket/test.wav
  VOSK_MODEL_PATH=~/.cache/vosk/vosk-model-small-en-us-0.15 ~/vosk/bin/python3 vosk-server/websocket/asr_server.py
  ```
* run it

## Client
quirks
- vosk-transcriber doesn't accept the server parameter properly afaics
- vosk-transcriber starts up the model locally, even though it isn't going to use it (wasting ~4 secs on pi3)

both of these are fixed in latest https://github.com/alphacep/vosk-api/tree/master/python/vosk/transcriber

i've approximated that with the following local hacks
* change directory
  ```
  cd ~/vosk/lib/python3.13/site-packages/vosk/transcriber
  ```
* change cli.py
  ```
  parser.add_argument(
  #        "--server", "-s", const="ws://localhost:2700", action="store_const", # old
          "--server", "-s", type=str, # new
          help="use server for recognition")
  ```
* change transcriber.py
```
    def __init__(self, args):
        # old:
        #self.model = Model(model_path=args.model, model_name=args.model_name, lang=args.lang)
        # from latest:
        self.model = None
        if args.server is None:
            self.model = Model(
                model_path=args.model, model_name=args.model_name, lang=args.lang
            )
        # change ends
        self.args = args
        self.queue = Queue()
```
