# ESP32 Modbus RTU/TCP Gateway

A generic firmware for an ESP32 to be used as a Modbus TCP/IP gateway for any modbus RTU device.
Default RX/TX pins for the TTL-RS485 communication are used from hardware-serial2 (check pinout of your esp32-board for UART2-TX and UART2-RX).
If you like to use different RX/TX pins, you can define them as build_flags in the platformio.ini.
E.g.:
    build_flags = -DRX_PIN=14 -DTX_PIN=5 

## State

It work's for me, but there's room for improvement. If you have an idea please open an issue - if you can improve anything just create a PR.


## Hardware

### ESP32 NodeMCU + XY-017 TTL-RS485 Board with automatic flow control
![Home](doc/img/esp32-xy017.png)


### WT32-ETH01 network setup

Build and upload the `wt32-eth01` environment with `pio run -e wt32-eth01 -t upload --upload-port /dev/cu.usbserial-XXXX`, replacing the example port with your USB-to-UART adapter's device path.

Open **Network** in the gateway web interface to choose Ethernet with Wi-Fi fallback, Ethernet only, or Wi-Fi only. For Ethernet, select DHCP or enter a static IPv4 address and subnet mask. The gateway and DNS fields are optional. Save and reboot to apply the settings. **Status** shows the active connection and its IPv4 address. Reconnect Modbus clients to that address after a switch.

The default is Ethernet with DHCP and Wi-Fi fallback. After about 8 seconds without an Ethernet address, the gateway tries the saved Wi-Fi network. If neither connection works, WiFiManager opens a setup hotspot. To set up Wi-Fi in advance, unplug Ethernet and join that hotspot. When Ethernet gets an IP address again in fallback mode, the gateway returns to Ethernet.

For the RS485 adapter, wire its TTL output to GPIO5 (RX) and its TTL input to GPIO17 (TX). Keep RTS on Auto for a converter with automatic direction control. For manual direction control, use GPIO33 (485_EN) and select D33 in the gateway settings.

## Screenshots

### Home

![Home](doc/img/home.png)

### Status

![Status](doc/img/status.png)

### Config

![Config](doc/img/config.png)

### Debug

![Debug](doc/img/debug.png)
