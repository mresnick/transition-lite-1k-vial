# Vial firmware for the Swagkeys Transition Lite 1K

Vial/VialRGB firmware for the Swagkeys Transition Lite 1K keyboard. It lets OpenRGB set the 90 key LEDs
and the 26 underglow LEDs one by one, and Vial change the keymap.

## Before you flash

**Check your board version.** This firmware is only for the version with USB ID `534B:5431`. There is also an
`AA96:AADE` version, and this firmware is wrong for it. With the keyboard plugged in normally:

- Linux: `lsusb` shows `ID 534b:5431`.
- Windows: in Device Manager, the keyboard's Details > Hardware Ids contain `VID_534B&PID_5431`.
- macOS: System Information > USB shows Vendor ID `0x534b` and Product ID `0x5431`.

**No warranty.** This has been tested on one keyboard. Flashing it is at your own risk.

| | Tested on the keyboard? |
|---|---|
| Flashing, typing, LEDs, animation from OpenRGB | Yes, with 0.1 |
| Holding Esc while plugging in to reach the bootloader | Yes, with 0.1 |
| Going to the bootloader after three failed starts | No, only in an emulator running the real bootloader |
| Restoring the stock firmware from the backup | No, only in an emulator running the real bootloader |

## Flash

1. Start the bootloader. In the stock keymap this is Fn + Right Alt + Left Ctrl: hold Fn, then Right Alt, then
   press Left Ctrl. A USB drive called `SW_BOOT` appears. If it does not, stop here.
2. **Back up first.** Copy `CURRENT.UF2` from that drive to your computer and check that the copy is 256 KB
   (262144 bytes). It is the only way back to the stock firmware. It contains the maker's firmware and your
   settings, so keep it to yourself.
3. Download the `.uf2` file from [Releases](../../releases) and copy it to the drive. The keyboard restarts by itself.

The lights start off; see [Lights](#lights).

Each new build resets the keymap and macros, so save your layout in Vial before you update. Updating from an earlier
build of this firmware keeps the light settings.

## Get back to the bootloader

- Hold Esc while plugging in the keyboard. This does not need a working keymap or USB.
- Or press Fn + Right Alt + Left Ctrl, unless you changed those keys.
- If the firmware crashes or hangs three times in a row soon after starting, it should go to the bootloader
  by itself. *Not tested on a keyboard.*

To leave the bootloader without flashing, unplug the keyboard and plug it in again.

## Restore the stock firmware

*Not tested on a keyboard.* Start the bootloader and copy your `CURRENT.UF2` backup to the drive. In the emulator,
the bootloader restored everything except itself, which it skips and never overwrites.

## Lights

The lights are off until OpenRGB sets them, so the keyboard does not show its own effect first. To use them without
OpenRGB, press Fn + Scroll Lock to turn them on or off, and Fn + Left or Right to change the effect. The keyboard
remembers this. While the lights are off, the Caps Lock and Scroll Lock lights are off too.

If you turn the lights off while OpenRGB is controlling them, the keyboard also remembers OpenRGB's Direct mode, which
shows nothing by itself. If they stay dark after you turn them on again, press Fn + Right to pick an effect.

## OpenRGB

This was tried with OpenRGB 1.1. In Settings > Manually Added Devices, add a "QMK (VialRGB Protocol)" device
with any name, USB VID `534B` and USB PID `5431`, then choose Save and Rescan. Or close OpenRGB and add this to
its `OpenRGB.json`:

```json
"QMKVialRGBDevices": {
    "devices": [
        { "name": "Transition Lite 1K", "usb_vid": "534B", "usb_pid": "5431" }
    ]
}
```

Choose the Direct mode to set single LEDs. The computed limit is about 38 full frames per second; it has not
been measured.

On Linux, OpenRGB and Vial need permission to open the keyboard. Put this in
`/etc/udev/rules.d/59-vial.rules` and plug the keyboard in again:

```
KERNEL=="hidraw*", SUBSYSTEM=="hidraw", ATTRS{serial}=="*vial:f64c2b3c*", MODE="0660", TAG+="uaccess"
```

The underglow starts at the top left and runs clockwise (LEDs 90-113). Where LEDs 114 and 115 sit is not known;
the firmware puts them in the middle.

## Vial

Vial finds the keyboard by itself. To unlock it, hold Esc and Enter. While it is unlocked, any program on the
computer can start the bootloader, so lock it again or replug the keyboard when you are done.

## Build

You need git, make, Python 3 and `arm-none-eabi-gcc` (13.3 was used).

```sh
git clone https://github.com/vial-kb/vial-qmk
git -C vial-qmk checkout dd43959ae5c08d8a28d38a1acf7b04e86b14a344
git -C vial-qmk submodule update --init --recursive
python3 -m venv venv && . venv/bin/activate
pip install qmk -r vial-qmk/requirements.txt

VIAL_QMK=/path/to/vial-qmk ./build.sh
python3 check_uf2.py /path/to/vial-qmk/tab_swagkeys_transition_lite_1k_vial.uf2
```

`build.sh` copies the keyboard into vial-qmk and applies `patches/`, one small change that lets LEDs without a
key report a position. Every build gets a new random ID, so two builds are never identical.

Effects 0-16 are all enabled on purpose: OpenRGB 1.1 uses the mode number as a list index without checking it,
so a gap in the list can crash it.

## Tools

- `check_uf2.py` refuses a file that could touch the bootloader or that the bootloader would not start.
  Run it on every build before you flash.
- `tools/emulate_recovery.py` runs the start-up code and the real bootloader in an emulator to test the recovery
  paths. It needs your own `CURRENT.UF2`.
- `tools/check_openrgb.py` checks the firmware's answers to OpenRGB's start-up questions.

## Credits

- The board support (pins, key LED order, layout) is based on the maker's
  [QMK pull request 24040](https://github.com/qmk/qmk_firmware/pull/24040) by tabkb.
- Built on [QMK](https://github.com/qmk/qmk_firmware) and [Vial](https://github.com/vial-kb/vial-qmk). The LED driver
  uses the method of QMK's `ws2812_pwm.c`, adapted from
  [joewa/WS2812-LED-Driver_ChibiOS](https://github.com/joewa/WS2812-LED-Driver_ChibiOS).

## Licence

Copyright 2026 mresnick and the authors named in the source files. GPL-2.0-or-later, see [LICENSE](LICENSE).
