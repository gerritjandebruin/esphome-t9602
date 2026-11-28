# ESPHome Telaire T9602

An [ESPHome](https://esphome.io) external component for the Amphenol **Telaire T9602** temperature and humidity sensor (based on the ChipCap 2), connected over I2C.

## Usage

```yaml
external_components:
  - source: github://gerritjandebruin/esphome-t9602
    components: [t9602]

i2c:
  sda: GPIO21
  scl: GPIO22

sensor:
  - platform: t9602
    address: 0x28        # default
    update_interval: 60s # default
    temperature:
      name: Temperature
    humidity:
      name: Humidity
```

Both `temperature` and `humidity` are optional and accept all options of an ESPHome [sensor](https://esphome.io/components/sensor/).

## How it works

Each update sends a measurement request, waits 60 ms for the measurement cycle and reads 4 bytes. The status bits are checked: stale data is read again (up to three attempts) and anything other than a valid measurement raises a warning instead of publishing a value.

- Humidity: `((b0 & 0x3F) << 8 | b1) / 2^14 × 100` %
- Temperature: `(b2 << 6 | b3 >> 2) / 2^14 × 165 − 40` °C

The sensor ships with address `0x28`. To run several sensors on one bus, give each one a different address in its EEPROM first.

## License

MIT
