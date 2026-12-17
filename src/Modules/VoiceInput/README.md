# Function
vosk-backed local speech to text interface, see https://alphacephei.com/vosk/

they also have a better larger model, but i've defaulted to the small one to minimize memory use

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

# Optional: Server-Client
* at time of writing, the version of vosk in debian pip isn't great for use with a server.
* i'm running gktha on a pi3 and as i've got a billion pi's, so i also setup vosk on a server.
* this setup has a few quirks, described below.

## Server
* create a user and switch user to it
  ```
  sudo useradd --create-home vosk
  sudo passwd vosk # enter password twice
  su - vosk
  ```
* setup the venv and populate it as above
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
* fix the server for latest websocksets, edit vosk-server/websocket/asr_server.py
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
* permissions
  ```
  chmod +x ~/vosk/mappy_server.sh
  ```
* run it as a test if you like
  ```
  # on server
  ~/vosk/mappy_server.sh
  # on client (for example with my device and bigpi server specified)
  ./scripts/speech_to_text.sh alsa_input.usb-Creative_Technology_Ltd_Sound_Blaster_Play__3_YDSB1730327003785P-00.analog-stereo ws://bigpi:2700
  ```
* return to your normal user
  ```
  exit
  ```
* create a service as /etc/systemd/system/vosk.service
  ```
  [Unit]
  Description=vosk service
  After=network.target
  
  [Service]
  Type=simple
  User=vosk
  
  Restart=on-failure
  RestartSec=10
  
  ExecStart=/home/vosk/vosk/mappy_server.sh
  
  [Install]
  WantedBy=multi-user.target
  ```
* start and enable the service
  ```
  sudo systemctl start vosk
  sudo systemctl enable vosk
  ```
* you can tail it's logs
  ```
  journalctl -f -u vosk
  ```
* again test on the client
  ```
  ./scripts/speech_to_text.sh alsa_input.usb-Creative_Technology_Ltd_Sound_Blaster_Play__3_YDSB1730327003785P-00.analog-stereo ws://bigpi:2700
  ```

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
