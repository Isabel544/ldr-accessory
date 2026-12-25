# ldr-accessory
everything involving the project, not just the code
Connect to Bluetooth to receive and send signals (blink, vibrate, speaker)

Reference for connecting to Pico 2 W Bluetooth
https://forums.raspberrypi.com/viewtopic.php?t=390294


Reference for using VSC Pico Extension
https://www.youtube.com/watch?v=e536gcOmMbc

# Expo go set up
https://reactnative.dev/docs/environment-setup
- using Expo for the application set up
- it works as environment and libraries to support React Native
- https://docs.expo.dev/get-started/set-up-your-environment/
    - use the command 'npx expo start --tunnel' to get the QR code for the expo app
    - 'npx expo -c --tunnel' to help clear cache first
    - 'npx expo start' , is the basic command that should work, but it always gives "failed to download remote update or network" issue when Phone and Laptop is already connected using the same network for some reason

# Check if debugger (RP2040) is detecting RP2350
use openocd:
    - .\openocd -f interface/cmsis-dap.cfg -f target/rp2350.cfg -c "adapter speed 5000"


# Rebuild firmware when code is edited for just uploading purposes
cmake files to run/ build on their own, must use Power Shell and that it can access all these env paths (at least till piasm) or else will fail:
-	$env:Path += ";C:\Users\User\.platformio\packages\toolchain-gccarmnoneeabi\bin"
    o	Check: arm-none-eabi-gcc --version
-	$env:Path += ";C:\Users\User\.pico-sdk\cmake\v3.31.5\bin"
    o	Check: cmake –version
-	$env:Path += ";C:\Users\User\.pico-sdk\ninja\v1.12.1"
    o	Check: ninja –version
    o	To run cmake using Ninja instead of Microsoft
        	cmake -S . -B build -G Ninja -DPICO_BOARD=pico2_w -DPICO_NO_PICOTOOL=1
        	cmake –build build
-	$env:PICO_SDK_PATH = "C:\Users\User\.pico-sdk\sdk\2.2.0"
    o	Check: Test-Path "$env:PICO_SDK_PATH\pico_sdk_init.cmake"
-	$PioasmDir = "$env:USERPROFILE\.pico-sdk\tools\2.2.0\pioasm"
-   cmake -S . -B build -G Ninja `
    -DPICO_BOARD=pico2_w `
    -DPICO_NO_PICOTOOL=1 `
    "-Dpioasm_DIR=$PioasmDir"

Optional:
-	Invoke-WebRequest `
    - Uri "https://raw.githubusercontent.com/raspberrypi/pico-examples/master/bluetooth/config/btstack_config_common.h" `
    -OutFile ".\btstack_config_common.h"

if changes were made to .gatt file, run
- cmake -S . -B build

- to actually start building firmware for just code upload to board only
    - go to build directory fist
        - to-get-debugger-connection
    - then run build command
        - cmake --build build --clean-first

# Reset RP2350 using OpenOCD and Debuger (command)
& "C:\Users\User\Downloads\pico-tools\openocd\openocd.exe" `
    -f interface/cmsis-dap.cfg `
    -f target/rp2350.cfg `
    -c "adapter speed 5000" `
    -c "init" `
    -c "reset run" `
    -c "shutdown"

# Flashing Code to RP2350 using OpenOCD (command)
& "C:\Users\User\Downloads\pico-tools\openocd\openocd.exe" `
    -f interface/cmsis-dap.cfg `
    -f target/rp2350.cfg `
    -c "adapter speed 5000" `
    -c "program build/ldr_rgb.elf verify reset exit"


# Downloading developed/ built app
When you first create the app or each time you edit app.json, you have to follow the below:
- Run the cmd below in embedded-bluetooth path directory to get the link to download the app:
    - eas build --profile development --platform android

- cause app.json messes with the whole configuration of the app, so you will need to rebuild the whole thing if you want the updates
- if it's just regular code without touching app.json, then you don't need to do this

If you cleared terminal and want to get the link again without rebuilding the whole thing again:
- npx eas-cli@latest build:list

