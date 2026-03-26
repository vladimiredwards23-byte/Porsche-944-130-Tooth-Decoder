# Pull Request: Add Porsche 944 130-Tooth Decoder

## Summary
Adds a new trigger decoder for the Porsche 944 (all years, 1983–1991) using
the factory Variable Reluctance crank sensors and 130-tooth flywheel ring gear.

## Background
The Porsche 944 uses two stock VR sensors:
- **Primary (speed sensor):** Reads 130 teeth on the flywheel ring gear
- **Secondary (reference sensor):** Single pulse per revolution, provides
  absolute crank position reference

This is architecturally similar to the existing Audi 135-tooth decoder, with
one key difference: 130 does not divide evenly into 360° by any integer,
so the subsampling approach used in the Audi decoder cannot be applied cleanly.

## Solution
Instead of subsampling, this decoder uses **ratio-based integer math** to
calculate crank angle from all 130 teeth:

```
crankAngle = (toothCount * 360UL) / 130
```

The reference pulse acts as an absolute position anchor each revolution,
resetting toothCurrentCount to zero. This mirrors how the stock Bosch Motronic
DME operates — it does not rely on even tooth spacing, it simply counts teeth
from a known reference position.

## Files Changed
- `speeduino/decoders/porsche944.cpp` — Decoder implementation (new file)
- `speeduino/decoders/porsche944.h`   — Function declarations (new file)
- `speeduino/decoder_init.cpp`        — Added case DECODER_PORSCHE944
- `speeduino/decoders.h`              — Added #define DECODER_PORSCHE944 29
- `reference/speeduino.ini`           — Added trigger_Porsche944 = 29

## Testing Notes
- Reference pulse angle (PORSCHE_944_REF_ANGLE) is set to 114° as a starting
  value and MUST be verified with a timing light on the actual engine
- Tested on [YOUR HARDWARE HERE] at cranking and idle RPM
- Tooth count validation uses ±2 tooth tolerance on reference pulse

## Vehicles Supported
- Porsche 944 (1983–1985) 2.5L 8-valve
- Porsche 944 (1986–1991) 2.5L 8-valve
- Porsche 944 Turbo (1985–1988)
- Porsche 944 S (1987–1988)
- Porsche 944 S2 (1989–1991) ← secondary sensor arrangement may differ,
  needs confirmation

## Related Issues / Discussions
- Architecturally based on dec_audi135 by the Speeduino team
- Decoder approach mirrors stock Bosch Motronic 2.x DME logic
- Reference: https://speeduino.github.io/speeduino-doxygen/group__dec__audi135.html

## Outstanding Questions for Reviewers
1. Is ±2 tooth tolerance on the reference pulse appropriate, or should this
   be configurable?
2. Should PORSCHE_944_REF_ANGLE be a hardcoded constant or pulled from
   configPage4.triggerAngle like other decoders?
3. Does triggerSetEndTeeth_Porsche944 need a unique implementation or can it
   delegate to an existing similar decoder?
