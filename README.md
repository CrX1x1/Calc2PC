# Calc2PC

A lightweight USB-to-BLE bridge and calculator client that lets a TI-84 Plus CE send and receive messages over USB via Raspberry Pi Pico W.

## Architecture
    **TI-84 Plus CE**(client): Acts as the USB Host on vendor specific bulk endpoints
    **Raspberry Pi Pico W**(bridge): Acts as a USB Device and relays messages in both directiona over BLE
## Features
 - Bidirectional bridging: Yes, I've already said it before
 - Vendor USB Interface: Yes, said this too, but allows for enumeration without the troubles of standard HID or CDC/serial.
 - Chunked Transfering: Splits long strings over multiple packets each with 64 bytes
 - Plus-and-Play: Offloads all the wireless and BLE radio stuff onto the Pico, allowing developers to quickly integrate this into projects
## Requirements

### Bridge
 - Hardware: Raspberry Pi Pico W
 - Firmware: Calc2PC .uf2 image in `Releases`
### Client
 - Hardware: TI-84 Plus CE or computer
 - On-calc libs: import standard clibs from [GitHub](https://github.com/CE-Programming/libraries/releases)
 - Tooling: optional if you are using my demo also in `Releases`
## On-calc Controls
Just in case you are using the prebuilt program.
Alpha: Toggles between letter and number/symbol mode
0: inserts a space in letter mode
Del: Backspace
Enter: Sends current typed message, automatically appends `\n`
Clear: clean up and exit