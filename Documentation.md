# TuissESP Documentation

This document holds the slightly more technical overview for `TuissESP`.

## Core behavior

- Discovery requires both:
  - advertised model name match
  - blind ID MAC match in manufacturer data
- Blind ID means the printed blind or motor ID MAC from the blind tag or bracket label.
- The printed blind ID is not necessarily the same as the live BLE advertising address shown by scanners.
- Position reporting is user-facing percent open.
- Battery reporting is binary only: `Good`, `Low`, or `Unknown`.

## BLE session order

Each command uses the same single-command session architecture:

1. scan
2. require both model-name match and blind-ID match
3. connect
4. discover write and notify characteristics
5. subscribe to notify
6. send keepalive
7. send compile-time timestamp
8. send command
9. wait for response when needed
10. disconnect and destroy the client

## Public API summary

Constructor:

```cpp
TuissESP(TuissModel model, const char* blindIdMac);
```

Core commands:

- `open()`
- `close()`
- `stop()`
- `setOpenPercent(uint8_t percentOpen)`

Reads:

- `getPosition(PositionResult& out)` returns percent open
- `getBattery(BatteryResult& out)`

Speed:

- `setSpeedStandard()`
- `setSpeedComfort()`
- `setSpeedSlow()`

Limits:

- `limitsInitialise()`
- `limitsMoveUp()`
- `limitsMoveDown()`
- `limitsStepUp()`
- `limitsStepDown()`
- `limitsStop()`
- `limitsSet()`

State/capabilities:

- `capabilities()`
- `lastPosition(PositionResult& out)`
- `lastBattery(BatteryResult& out)`

Unsupported methods return `false`.

## Models

| Model | Open/Close/Stop | Set Open % | Get Position | Battery | Speed | Limits | Verified by TuissESP | Documented by Tuiss2HA |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| TS3000 | Yes | Yes | Yes | Yes | No | Yes | No | Yes |
| TS5200 | Yes | Yes | Yes | Yes | Yes | Yes | No | Yes |
| TS5300 | Yes | Yes | Yes | Yes | No | Yes | No | Yes |
| TS2600 | Yes | Yes | Yes | Yes | No | Yes | No | Yes |
| TS2900 | Yes | Yes | Yes | Yes | No | Yes | No | Yes |
| TS5001 | Yes | Yes | Yes | Yes | Yes | Yes | Yes | Yes |
| TS5101 | Yes | Yes | Yes | Yes | Yes | Yes | No | Yes |

Limits are exposed for all listed models, but they are not individually verified by TuissESP on every model.

## Example layout

Arduino examples are standard Arduino sketches under:

- `examples/Arduino/BasicControl`
- `examples/Arduino/GetPosition`
- `examples/Arduino/GetBattery`
- `examples/Arduino/TS5001_Full`

PlatformIO examples are provided as a complete self-contained project under:

- `examples/PlatformIO/TuissESP_Examples`
