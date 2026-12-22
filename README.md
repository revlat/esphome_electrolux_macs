# Electrolux MACS component for ESPHome

This is a small project to integrate my dryer to Home Assistant.

**Be very very very careful, because the board is not very much isolated from the mains, so don't even try to open your appliance if you don't have RCD or you are not a specialist!**

### Compatible units

Actually most Electrolux / AEG / Zanussi appliances with EDR and EWX controllers should be compatible, but I have only tested this on mine.

Tested compatible models:

| Brand           | Model             | Type                 | Motor to drum ratio |
|-----------------|-------------------|----------------------|---------------------|
| Electrolux      | EDC2086GDW        | Dryer                |                     |
| Electrolux      | EW6SN347SHI       | Washing machine      |                12.2 |
| AEG             | LR6F66486 (tested by revlat) | Washing machine |          12.2 |


If you have access and motivation to add new devices, feel free to open an issue with your findings. Please don't make requests without at least serial dumps, I won't buy a dryer just to help you.

To check what infos I've found, look at FINDINGS.md

### Connection to the dryer

You should find the MACS port. I used the one on the front panel as shown below. But I think there should also be one on the main board.

The MACS port is a 4-pin connector on the side of the board.
You should look for a pad that's connected to the ground and one that looks like an inverted (so 0V on idle) UART TX (on a scope). The machine periodically sends a heartbeat, so you'll see it.
Also the logic high level should be at 5V, otherwise that might be a different interface.

To connect an ESP8266 or ESP32 board to the appliance, you need to do level shifting like this: Without it the higher voltage might damage the board and can cause data errors.
```
        MACS (5V)
            |
           [4k7]
            |
            +-----------> ESP_RX (3.3V)
            |
           [10k]
            |
           GND
```

#### If the divider causes E91: 100k in series

Findings by [revlat](https://github.com/revlat): on an AEG LR6F66486 (PNC 914913134, front panel EUI16P70BE) the 4k7/10k divider made the machine stop with **E91** (communication error with the front panel). The divider probably loads the data line too much. A single 100k resistor in series works, with nothing to GND:
```
        MACS (5V) ---[100k]---> ESP_RX (3.3V)
```
The protection diode of the ESP32 input clamps the voltage, and the 100k limits the current to about 15 uA. This is outside the datasheet's input voltage range, but in a first test of about 11 minutes all 532 captured frames had a valid checksum. Do not enable an internal pull-up or pull-down on the RX pin (`mode: INPUT`), it would shift the level.

The board in the picture is an M5Stack Atom Lite, which already comes with a case. RX is GPIO32 (yellow Grove wire), the 100k is inside the heat shrink tube. 5V (red) and GND (black) come from the front panel:

![Atom Lite connected to the front panel of an AEG LR6F66486](images/aeg_lr6f66486_atom_lite.jpg)

**Saying this again. Be very very very careful, because the board is not very much isolated from the mains! Use only isolated instruments for measurements!!!**
