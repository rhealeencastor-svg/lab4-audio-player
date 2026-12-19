# Lab 4 · Animal audio player

The ESP32 plays four animal sounds from flash. The LCD shows the selected animal and the active controls. Start on **Dog** at 20% volume, then tap the center button to play.

![Dog, Donkey, Goose and Sheep on the LCD](preview.png)

## Controls

Double-click the center button within 300 ms to switch modes. The red highlight moves between the Play button and the volume bar. The side buttons light up when pressed and act once on release.

| Mode | Left · GPIO 32 | Center · GPIO 33 | Right · GPIO 25 |
| --- | --- | --- | --- |
| Playlist | Previous | Play or pause | Next |
| Volume | Lower by 10% | Mute or unmute | Raise by 10% |

The list wraps at both ends. Changing tracks stops the old sound and leaves the new one ready to play. A white X shows mute. Volume mode keeps its red outline at zero or while muted.

## Run in VS Code

Open [Lab 4 – Audio Player](Lab%204%20-%20Audio%20Player.code-workspace) with PlatformIO. Select **Build Lab 4 on WROOM** or **Test Lab 4 offline** under **Tasks → Run Task**. The equivalent terminal commands are

```sh
pio run -e wroom
sh test/run.sh
```

The checks run on macOS or Linux with a C compiler. They decode the four MP3s, exercise volume and mute, and check button timing and screen updates. No board is needed. To run on hardware, use the `wroom` environment and a 115200 baud serial monitor. The player and assets fit in one firmware image.

## Classroom demo

Use the animal playlist for the checks on page 202 of the [Lab 4 handout](https://classroom.google.com/c/ODc0NjE0MjY2NjQ1/a/ODg4NDYwNDkxMDIx/details).

1. After the color bars, check for Dog and **Play**. Tap Center, pause once, then resume. The label should return to **Play** when the sound ends.
2. Tap Right for Donkey and Left for Dog. Check that the name and picture change together. Left from Dog wraps to Sheep.
3. Double-click Center. The volume bar should turn red. Raise and lower it, then try mute and unmute.
4. Double-click Center again. Play a clip and listen for the new volume. Compare the display to the serial log.

## Hardware

The handout uses an ESP32-S3-BOX-Lite. Our breadboard uses an ESP32-WROOM-32 DevKit with 4 MB flash, a 320 × 240 ST7789 SPI LCD, three normally open buttons, a MAX98357A I²S amplifier and one passive 8 Ω speaker.

| Part | Connection |
| --- | --- |
| Left, center, right | GPIO 32, 33, 25 respectively. Other side of each button to GND |
| LCD CS, DC, RST, SDA, SCL | GPIO 23, 22, 21, 19, 18 respectively |
| LCD VCC and GND | 3V3 and GND for the 3.3 V module |
| MAX98357A BCLK, LRC/WS, DIN | GPIO 14, 26, 27 respectively |
| Amplifier VIN and GND | Regulated 5 V supply with a common ground to the ESP32 |
| Amplifier GAIN and SD | GAIN open. Leave SD open only on a module with its own pull-up |
| Speaker | One isolated passive driver across SPK+ and SPK−. Neither output goes to ground |

Disconnect power before wiring. Keep 5 V off the LCD rail. Use only undamaged components. The [breadboard diagram](wroom-wiring.png) shows the **silent test** with both speaker outputs open. For playback, connect the speaker as shown in the table. See the [amplifier pinout](https://learn.adafruit.com/adafruit-max98357-i2s-class-d-mono-amp/pinouts).

## Implementation

- [Button handling](include/player.h) uses a 20 ms debounce. The center click waits briefly for a second tap. A side press cancels a pending click so it cannot start another track.
- [Playback](src/mp3_player.c) decodes the four 44.1 kHz MP3s with Helix, mixes to mono and writes the same audio to both I²S slots. The gains are tuned to these recordings.
- [The display task](src/main.c) reads the latest player state from a FreeRTOS queue. [The LCD renderer](include/lcd_ui.h) refreshes just the controls when the animal stays the same.
- The chapter uses C++, the BOX board support package, LVGL and SPIFFS. Our ESP-IDF C version embeds the MP3s and pre-rendered screens in flash. The button and playback logic share one loop, and the display runs separately.

The `wroom_oled` build is for a [128 × 64 monochrome SPI OLED](oled-preview.png). The `esp32s3_n16r8` build targets an S3 DevKit with external modules. Check [pins.h](include/pins.h) for the alternate pins. Use the color WROOM build for the red focus test.

The [chapter example](https://github.com/PacktPublishing/Developing-IoT-Projects-with-ESP32-2nd-edition/tree/main/ch5/audio_player) supplies the [four recordings](media/) and their [license](media/LICENSE). The [Helix source and notices](components/esp-libhelix-mp3/libhelix-mp3/) are included. The screen artwork can be rebuilt with [demo.py](tools/demo.py) and [oled.py](tools/oled.py) on macOS with Pillow and Arial Bold.
