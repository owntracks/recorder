## original script by smmr0 as found in the deprecated owncloud/tools repo
## updated to make tid value configurable
## updated to work with new takeout json format

#!/usr/bin/env python3
from datetime import datetime, timezone
import argparse
import json
from paho.mqtt import client, publish
import re

class ProtocolAction(argparse.Action):
	def __call__(self, parser, namespace, value, option_string=None):
		setattr(namespace, self.dest, getattr(client, value))

## Custom type for tid argument to allow only 2 letters
def tid_type(arg_value, pat=re.compile(r"^[A-Za-z]{2}$")):
    if not pat.match(arg_value):
        raise argparse.ArgumentTypeError("invalid value, must be 2 letters (e.g. 'aa')")
    return arg_value


parser = argparse.ArgumentParser(description='Import Google Location History into OwnTracks')
parser.add_argument('-H', '--host', default='localhost', help='MQTT host (localhost)')
parser.add_argument('-p', '--port', type=int, default=1883, help='MQTT port (1883)')
parser.add_argument('--protocol', action=ProtocolAction, default=client.MQTTv31, help='MQTT protocol (MQTTv31)')
parser.add_argument('--cacerts', help='Path to files containing trusted CA certificates')
parser.add_argument('--cert', help='Path to file containing TLS client certificate')
parser.add_argument('--key', help='Path to file containing TLS client private key')
parser.add_argument('--tls-version', help='TLS protocol version')
parser.add_argument('--ciphers', help='List of TLS ciphers')
parser.add_argument('-u', '--username', help='MQTT username')
parser.add_argument('-P', '--password', help='MQTT password')
parser.add_argument('-i', '--clientid', help='MQTT client-ID')
parser.add_argument('-t', '--topic', required=True, help='MQTT topic (e.g. owntracks/<user>/<deviceId>)')
parser.add_argument('--tid', required=True, type=tid_type, help="Two letter Tracker ID you want these associated to (e.g. 'aa')")
parser.add_argument('filename', help='Path to file containing JSON-formatted data from Google Location History exported by Google Takeout (Records.json) or from the phone (Timeline.json)')

def parse_time(value):
	"""Return epoch seconds for a Google timestamp: ISO 8601 with Z or an offset, or epoch milliseconds."""
	if isinstance(value, (int, float)) or value.isdigit():
		return int(value) // 1000
	value = value.replace('Z', '+00:00')
	# Python before 3.11 only parses 3 or 6 fractional digits
	value = re.sub(r'\.(\d+)', lambda m: '.' + (m.group(1) + '000000')[:6], value)
	when = datetime.fromisoformat(value)
	if when.tzinfo is None:
		when = when.replace(tzinfo=timezone.utc)
	return int(when.timestamp())

def parse_latlng(value):
	"""Return (lat, lon) from "50.0506312°, 14.3439906°" or "geo:50.0506312,14.3439906"."""
	value = value.replace('geo:', '').replace('\u00b0', '')
	lat, lon = value.split(',')
	return float(lat), float(lon)

def records_locations(lh_data):
	"""Locations from the Takeout Records.json export ("locations" list)."""
	for location in lh_data['locations']:
		point = {}
		if 'timestamp' in location:
			point['tst'] = parse_time(location['timestamp'])
		elif 'timestampMs' in location:
			point['tst'] = parse_time(location['timestampMs'])
		if 'latitudeE7' in location:
			point['lat'] = location['latitudeE7'] / 10000000
		if 'longitudeE7' in location:
			point['lon'] = location['longitudeE7'] / 10000000
		if 'accuracy' in location:
			point['acc'] = location['accuracy']
		if 'altitude' in location:
			point['alt'] = location['altitude']
		yield point

def timeline_locations(lh_data):
	"""Locations from the on-device Timeline export (Timeline.json, "semanticSegments" and "rawSignals")."""
	for signal in lh_data.get('rawSignals', []):
		position = signal.get('position')
		if not position or 'LatLng' not in position or 'timestamp' not in position:
			continue
		lat, lon = parse_latlng(position['LatLng'])
		point = {'tst': parse_time(position['timestamp']), 'lat': lat, 'lon': lon}
		if 'accuracyMeters' in position:
			point['acc'] = position['accuracyMeters']
		if 'altitudeMeters' in position:
			point['alt'] = position['altitudeMeters']
		yield point
	for segment in lh_data.get('semanticSegments', []):
		for path_point in segment.get('timelinePath', []):
			if 'point' in path_point and 'time' in path_point:
				lat, lon = parse_latlng(path_point['point'])
				yield {'tst': parse_time(path_point['time']), 'lat': lat, 'lon': lon}
		place = segment.get('visit', {}).get('topCandidate', {}).get('placeLocation', {})
		if 'latLng' in place and 'startTime' in segment:
			lat, lon = parse_latlng(place['latLng'])
			yield {'tst': parse_time(segment['startTime']), 'lat': lat, 'lon': lon}

def read_locations(lh_data):
	"""Locations from either export, one per timestamp."""
	if 'locations' in lh_data:
		return list(records_locations(lh_data))
	if 'semanticSegments' in lh_data or 'rawSignals' in lh_data:
		points, seen = [], set()
		for point in timeline_locations(lh_data):
			if point['tst'] not in seen:
				seen.add(point['tst'])
				points.append(point)
		return sorted(points, key=lambda point: point['tst'])
	raise SystemExit('Unknown file format: expected "locations" (Takeout Records.json) or "semanticSegments" (on-device Timeline.json)')

def build_messages(locations, topic, tid):
	messages = []
	for point in locations:
		payload = {'_type': 'location', 'tid': tid}
		payload.update(point)
		messages.append(
			{
				'topic': topic,
				'payload': json.dumps(payload),
				'qos': 2
			}
		)
	return messages

args = parser.parse_args()

with open(args.filename) as lh:
	messages = build_messages(read_locations(json.load(lh)), args.topic, args.tid)

if args.username != None:
	auth={
		'username': args.username,
		'password': args.password
	}
else:
	auth = None

if args.cacerts != None:
	tls = {
		'ca_certs': args.cacerts,
		'certfile': args.cert,
		'keyfile': args.key,
		'tls_version': args.tls_version,
		'ciphers': args.ciphers
	}
else:
	tls = None

publish.multiple(
	messages,
	hostname=args.host,
	port=args.port,
	client_id=args.clientid,
	auth=auth,
	tls=tls
)
