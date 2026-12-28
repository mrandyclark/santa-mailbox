# Optional Wi-Fi and event output

The [offline mailbox](README.md) is complete at Stage 5. These two additional stages let you send a signal to a service you operate. The only thing the sensor can tell you is that something broke the beam. One trip to the box might turn up several letters.

## Stage 6 · Check reception

Make a local copy of [secrets.example.yaml](firmware/secrets.example.yaml) named `secrets.yaml` in the same folder. Keep any existing secrets file. Fill in `wifi_ssid` and `wifi_password`. From the same terminal you used for Stage 5, run `esphome run stage6-wifi.yaml`. Check the serial log for a connection and signal readings every 15 seconds.

## Stage 7 · Report a beam break

Set `mailbox_event_url` to your own HTTPS endpoint. Set `mailbox_event_token` to a fresh 32–128 character token shared with that endpoint. Keep the local settings and any compiled images private. Run `esphome run stage7-events.yaml`.

The [reporter](firmware/components/mailbox_reporter/mailbox_reporter.cpp) sends a JSON POST with an `Authorization: Bearer <token>` header. Here’s a fictional event.

```json
{
  "deviceId": "north-pole-mailbox",
  "eventId": "0123456789abcdef-1",
  "event": "beam_broken",
  "uptimeMs": 60000,
  "wifiRssi": -64
}
```

The board expects a 2xx response. Each event ID combines a random startup ID with a counter. The reporter ignores additional breaks within one second, skips reports when Wi-Fi is down and makes one attempt per queued event. The light and sound run locally throughout.

This package ends at the outgoing request. You supply any service that receives it. To return to offline operation, install Stage 5 again.
