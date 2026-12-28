# Build a mailbox for Santa

**[Read the full build story and watch a letter drop on hiimandy.com](https://www.hiimandy.com/woodworking/christmas-mailbox)**

Slide an envelope through the slot. The *Received* window lights up for five seconds and the mailbox plays a recording. If a second kid drops a letter in three seconds later, the window stays lit longer and the song gets to finish.

**[Stage 5](firmware/stage5-lights.yaml) is the complete offline mailbox.** It needs no Wi-Fi, website, account or Home Assistant. The earlier stages let you test one part at a time. [Optional Wi-Fi](OPTIONAL-WIFI.md) lets the board report a drop to your own website.

[Install via USB](https://www.hiimandy.com/woodworking/christmas-mailbox#firmware) · [Shop the parts](https://www.hiimandy.com/woodworking/christmas-mailbox/parts) · [Print the wiring guide](hardware/mailbox-wiring-and-parts.pdf) · [Full parts CSV](hardware/mailbox-parts.csv)

## Shopping for one mailbox

Upload the [DigiKey CSV](hardware/mailbox-digikey.csv) to [DigiKey My Lists](https://www.digikey.com/en/mylists/). It has 14 part numbers with quantities for a single build, including the six individual resistors. The PUI speaker has wire leads, so you can skip the JST adapter.

Use the [full shopping list](https://www.hiimandy.com/woodworking/christmas-mailbox/parts#parts) for the controller, terminal adapter, LED strip, USB-C power plug, microSD card, wire and mounting supplies. I marked the alternatives I haven’t tested in my own box.

## Start with an envelope on the bench

You can try the best part before you build the box. With just the controller and the wired sensor assembly, install Stage 3. Pass an envelope between the two sensor heads. The tiny light on the board should turn green. We used that light to test the slot while we waited for parts.

Our board is a HW678 ESP32-S3 N16R8 with 16 MB of flash. Use the [wiring diagram](hardware/mailbox-wiring.png) to match the connections to your board. The sensor circuit includes a voltage divider ahead of GPIO4. The speaker connects to the MP3 player and the window light uses a separate driver.

| Install this file | Check this before moving on |
| --- | --- |
| [1 · Controller](firmware/stage1-controller.yaml) | Look for “Controller alive” every five seconds in the serial log. |
| [2 · Sensor](firmware/stage2-sensor.yaml) | Pass the envelope through. Look for “Beam BLOCKED” followed by “Beam CLEAR”. |
| [3 · Onboard light](firmware/stage3-feedback.yaml) | The onboard LED goes from blue to green. If the beam is still blocked after five seconds, it turns red. |
| [4 · Sound](firmware/stage4-audio.yaml) | The envelope starts your recording. A second quick drop lets it finish. |
| **[5 · Complete mailbox](firmware/stage5-lights.yaml)** | The *Received* window lights up too. Every new drop restarts the five-second timer. |

Each file includes the earlier stages. If you’ve already wired everything, you can go straight to Stage 5.

## Give it a voice

For Stages 4 and 5, put your own recording on a FAT32 microSD card in a folder named `mp3`. Name the file `0001.mp3` and insert the card into the MP3 player. The recording stays on the card.

In [audio-playback.yaml](firmware/audio-playback.yaml), set `mailbox_volume` to suit your speaker. Our outdoor setting was 27 out of 30. Start lower on the bench. Set `mailbox_audio_lockout` a little longer than your clip. Our recording ran just under 11 seconds, so we used 12 seconds. The player’s return wire is unused, so this timer tells the board when it can play again.

## Install the firmware

### From your browser

For the 16 MB ESP32-S3 board in the parts list, [open the USB installer](https://www.hiimandy.com/woodworking/christmas-mailbox#firmware) in desktop Chrome or Edge. It installs the complete offline mailbox from [Stage 5 at 8550f7a](https://github.com/mrandyclark/santa-mailbox/tree/8550f7a2837a97fb471411f405b7d1fdd24bd8cb/firmware). You can skip the Python setup below.

1. Unplug the standalone power adapter. Use a USB data cable to connect your computer to the board’s **COM** port.
2. Click **Connect via USB**, choose the board and select **Install Santa’s mailbox**.
3. Leave **Erase device** unchecked unless you intend to clear all data. Confirm the install only on the board you want to reprogram. Keep it connected until installation finishes.

The installer replaces the existing firmware, including any previous Wi-Fi build. The sound comes from [your own microSD card](#give-it-a-voice). Once everything is wired up, [try two letters](#try-two-letters).

### From source

Use this route for individual test stages, changes to the pins or timers, or the optional Wi-Fi build.

We used Python 3.13 and ESPHome 2026.10.2. From the extracted project folder on macOS or Linux, run these commands once to set up ESPHome.

```sh
cd firmware
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements.txt
```

Follow the power and connection notes in the [wiring guide](hardware/mailbox-wiring-and-parts.pdf). Use a USB data cable at the board’s **COM** port in place of the standalone USB power adapter.

From that same terminal, run the following commands for the complete mailbox. To try an earlier stage, substitute its filename in both lines.

```sh
esphome config stage5-lights.yaml
esphome run stage5-lights.yaml
```

The first command checks the configuration. The second builds and installs it, then opens the serial log. Select the correct USB serial port when prompted. To build without writing to the board, use `esphome compile stage5-lights.yaml` instead. See the [ESPHome command guide](https://esphome.io/guides/cli/).

## Try two letters

Drop one envelope through, let the beam clear, then drop a second one three seconds later. You should hear the recording once. The light should go out about eight seconds after the first drop.

If something seems off, the last stage that worked tells you where to look.

- **The onboard light stays red.** Check that the slot is clear and the emitter and receiver face one another. Watch the Stage 2 log as you adjust them.
- **The light turns green but the player stays silent.** Check the card format, the path `/mp3/0001.mp3` and the connection from GPIO17 to the player’s RX pin through the resistor. Wait for the playback timer before trying again.
- **The recording plays but the window stays dark.** Check the GPIO5 connection to the DFR0457 and compare the strip wiring with the diagram.

## Optional Wi-Fi

We used two more stages to tell our own website when the beam broke. If you’d like to connect yours, see the [optional event output](OPTIONAL-WIFI.md). The light and sound work exactly the same either way.

## Wiring diagram

![Connections between the ESP32-S3, beam sensor, strip driver, MP3 player, speaker and power distribution](hardware/mailbox-wiring.png)

## Automated builds

[GitHub Actions](https://github.com/mrandyclark/santa-mailbox/actions/workflows/firmware.yml) checks all seven stages and compiles the two complete configurations. Each successful offline build on main saves the Stage 5 factory image and checksum as `santa-mailbox-offline` for 14 days. The connected build uses sample settings and keeps no firmware artifact.

## License

The source code is available under the [MIT license](LICENSE). Supply your own recording for the MP3 player.
