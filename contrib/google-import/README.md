# Google Location History Importer
Reads a JSON export of Google Location History and publishes all of its locations to MQTT. It
understands both the older `Records.json` from [Google Takeout](https://takeout.google.com/settings/takeout)
and the `Timeline.json` that Google Maps now exports from the phone (Timeline settings, "Export
Timeline data"). Useful for importing Google Location History into OwnTracks Recorder.

## Installation
`google-import.py` depends on [`paho.mqtt`](https://github.com/eclipse/paho.mqtt.python) which you can install with pip:
```
pip install paho.mqtt
```
## Usage
The script will read the `Records.json` or `Timeline.json` file and create messages on your MQTT broker.  At a minimum you need to specify the location of the JSON file, your TrackerID (`--tid`) and the topic (`-t` or `--topic`) it should place the messages on.
Example:
```
python3 google-import.py records.json --tid <trackerID> -t owntracks/<user>/<deviceID>
```
Make sure to change `<trackerID>`, `<user>`, and `<deviceID>` to your usecase
