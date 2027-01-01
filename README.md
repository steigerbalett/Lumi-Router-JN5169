# Lumi Router

This firmware replaces the stock firmware on the **JN5169 Zigbee chip** in **Xiaomi DGNWG05LM** and **Aqara ZHWG11LM** gateways. Instead of serving as a coordinator for the proprietary Xiaomi Mi Home network, the gateway can operate as a router in any Zigbee network.

These instructions assume **OpenWrt** is already installed on the gateway. If not, follow the [OpenLumi guide](https://openlumi.github.io/).

## Firmware

| Device | Firmware file |
|---|---|
| Xiaomi DGNWG05LM | `LumiRouter-DGNWG05LM.bin` |
| Xiaomi DGNWG02LM | `LumiRouter-DGNWG02LM.bin` (flash via external UART programmer or the [replacement firmware of the Wi-Fi chip](https://github.com/steigerbalett/dgnwg02lm-firmware), which can ask for the network state with serial command `0x0009` and for the version with `0x000A`, and set the TX power with `0x000B`) |
| Aqara ZHWG11LM | `LumiRouter-ZHWG11LM.bin` |

**Web interface**

1. Download the firmware file for your device model from [Releases](https://github.com/igorlistopad/Lumi-Router-JN5169/releases).
2. Go to `LuCI -> System -> Zigbee Tools`.
3. Click the `Upload Firmware…` button.
4. Select the downloaded file and click `Upload`.

**Command line**

Connect to the device via SSH and run the commands for your model.

*For Xiaomi:*

```shell
wget https://github.com/igorlistopad/Lumi-Router-JN5169/releases/latest/download/LumiRouter-DGNWG05LM.bin -O /tmp/LumiRouter-DGNWG05LM.bin
jnflash /tmp/LumiRouter-DGNWG05LM.bin
```

*For Aqara:*

```shell
wget https://github.com/igorlistopad/Lumi-Router-JN5169/releases/latest/download/LumiRouter-ZHWG11LM.bin -O /tmp/LumiRouter-ZHWG11LM.bin
jnflash /tmp/LumiRouter-ZHWG11LM.bin
```

## Reset and pairing

To reset the Zigbee settings, perform a PDM erase. After the reset, the device automatically searches for a network open for joining.

**Web interface**

Go to `LuCI -> System -> Zigbee Tools` and click the `Erase PDM` button.

**Command line**

```shell
jntool erase_pdm
```

## Restart

**Web interface**

Go to `LuCI -> System -> Zigbee Tools` and click the `Soft reset` button.

**Command line**

```shell
jntool soft_reset
```

## Connection to the coordinator

The router reports its device temperature to the coordinator every 4 minutes, so that Zigbee2MQTT does not mark it as offline in quiet hours. When the coordinator has answered before and then stays silent for half an hour, the router restarts. It keeps its network and its children.

On the serial line the command `0x0009` tells how many of these reports in a row have not been acknowledged, for example `Network: joined 15, +10 dBm, ack 00`.

## Frame counter

Every Zigbee frame carries a counter, and other devices drop frames of a router whose counter starts again. The router therefore keeps its counter when it leaves a network or is paired again, as Zigbee 3.0 asks for. Only an erased EEPROM loses it, for example when a programmer erases the whole chip. The router then skips about a million values to be on the safe side.

On the serial line the command `0x000C` tells the counter, for example `Counter: 0001062345`.

## Link cost

Zigbee routers add up link costs, 1 for the best link up to 7 for the worst, to find the best way, and they tell their neighbours how well they receive them. The NXP stack gives the best rating to everything from about -81 dBm up, so a router at the edge of its range looks like a perfect relay. This firmware gives cost 1 only from about -67 dBm, 2 from -74 dBm and 3 from -84 dBm. Weaker links keep the rating of the stack, so no link is lost.

## Building firmware

Use GitHub Codespaces or VS Code Dev Containers for a preconfigured environment,
or follow the local build instructions below.

[![Open in GitHub Codespaces](https://img.shields.io/static/v1?style=for-the-badge&label=GitHub+Codespaces&message=Open&color=lightgrey&logo=github)](https://codespaces.new/igorlistopad/Lumi-Router-JN5169)
[![Open in Dev Container](https://img.shields.io/static/v1?style=for-the-badge&label=Dev%20Containers&message=Open&color=blue)](https://vscode.dev/redirect?url=vscode://ms-vscode-remote.remote-containers/cloneInVolume?url=https://github.com/igorlistopad/Lumi-Router-JN5169)

### Local setup

Supported platforms:

- macOS: AMD64, ARM64
- Linux: AMD64, ARM64
- Windows: AMD64 (MSYS2)

Prerequisites:

- Git, make, and curl
- Python 3.5 or later

Clone the repository and install the SDK and toolchain:

```shell
git clone --recurse-submodules https://github.com/igorlistopad/Lumi-Router-JN5169.git
cd Lumi-Router-JN5169
make install
```

### Build

Build the firmware with `BOARD=DGNWG05LM` for Xiaomi, `BOARD=DGNWG02LM` for the
Xiaomi Gateway 2 CN or `BOARD=ZHWG11LM` for Aqara:

```shell
make BOARD=DGNWG05LM
```

The firmware is generated as `build/LumiRouter-<BOARD>.bin`.

Run `make clean` before switching boards. This also deletes previously
generated firmware files.
