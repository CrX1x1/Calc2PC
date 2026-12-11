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
## Setup

### Pico
1. Download and flash Calc2PC.uf2 from `Releases` and flash by holding down the BOOTSEL button while plugging it in or via pico-tool if you already have it.
2. Drag the file from your downloads folder to the now-attached RPI-RP2 device (or mount it yourself if you on linux or whatever, idk, can you even run the desktop executable? if not, then just run the python script directly, much better lol)
3. Profit
 
### Calculator
1. Download Calc2PC.8xp from the `Releases` as well and
2. Open up TI-Connect CE or your preferred sending program and send the program
3. Check your calculator version via the linking tool or by pressing 2nd + mem + 1. If it is below 5.5, then skip this step. Otherwise, download arTIfiCE as a precursor. https://yvantt.github.io/arTIfiCE/
4. Connect the Pico to your calculator with an OTG adapter
5. Run the program you downloaded from `Releases`.
6. Go to computer step.
7. (optional) type something on the calculator and watch it
### Computer
1. Set your discord token(preferably an alt) into the `TOKEN` environment variable.
2. Run Calc2PC.exe from releases.
3. Input guild and channel id in the prompt.
4. profit
5. (optional) send a message in that channel and watch it appear on the calculator screen.
## On-calc Controls
Just in case you are using the prebuilt program.
Alpha: Toggles between letter and number/symbol mode
0: inserts a space in letter mode
Del: Backspace
Enter: Sends current typed message, automatically appends `\n`
Clear: clean up and exit
