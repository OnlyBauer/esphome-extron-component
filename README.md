# ESPHome Extron CrossPoint 300

External component for Extron CrossPoint 300 matrix switchers over RS-232.

Primary target: **CrossPoint 300 84 HVA**. The model selector includes all
14 HV/HVA model configurations listed in the supplied CrossPoint 300 manual.

## Model selector

| YAML model | Inputs | Outputs | Audio |
|---|---:|---:|---|
| `crosspoint_300_84_hv` / `_hva` | 8 | 4 | HVA only |
| `crosspoint_300_88_hv` / `_hva` | 8 | 8 | HVA only |
| `crosspoint_300_816_hv` / `_hva` | 8 | 16 | HVA only |
| `crosspoint_300_124_hv` / `_hva` | 12 | 4 | HVA only |
| `crosspoint_300_128_hv` / `_hva` | 12 | 8 | HVA only |
| `crosspoint_300_168_hv` / `_hva` | 16 | 8 | HVA only |
| `crosspoint_300_1616_hv` / `_hva` | 16 | 16 | HVA only |

The model registry derives input count, output count and audio capability.
HV-only models reject audio routes and do not enqueue audio tie queries.

## Protocol implemented from the supplied manual

- Combined video/audio tie: `input*output!`
- Video tie: `input*output%` (the manual says `%` and `&` are interchangeable
  for video models; `%` is used here)
- RGBHV tie: `input*output&`
- Audio tie: `input*output$`
- Read video tie: `output%`
- Read audio tie: `output$`
- Recall global preset: `preset.`
- Save current ties as global preset: `preset,` (not exposed as a button in
  this initial version)

A zero input disconnects the corresponding route. Serial responses are
terminated by CR/LF. Query commands are serialized, one outstanding request
at a time, with a configurable timeout.

## ESPHome configuration

See `examples/crosspoint300_84_hva.yaml`.

Each select entity declares `output`, `signal`, and `input_count`. `input_count`
controls its Home Assistant option list; keep it consistent with the selected
model. The component independently validates requested routes against the
model's actual limits.

Named YAML presets are exposed as buttons. Native Extron global preset recall
is exposed through `global_preset`.

## Hardware

Use a MAX3232 RS-232 transceiver. Do not connect the Extron RS-232 port
directly to ESP32 GPIO.

Example ESP32 UART wiring:
- GPIO17 TX -> MAX3232 T1IN
- GPIO16 RX <- MAX3232 R1OUT
- ESP32 GND -> MAX3232 GND
- MAX3232 RS-232 transmit/receive -> the CrossPoint Remote connector's
  receive/transmit pins respectively.

Check the exact Remote connector pinout in the installation manual and use
the appropriate connector. Confirm the MAX3232 module supply requirements.

## Current development status / limitations

This is a development implementation and has **not been compiled against a
specific ESPHome release or tested on physical CrossPoint hardware**.

Before production use:
1. Compile with the exact ESPHome version used by the device.
2. Validate query timing and response framing on the physical unit.
3. Test unsolicited tie feedback and query responses together.
4. Add connection availability reporting and a robust retry/backoff policy.
5. Consider adding separate RGBHV select entities if the installation needs
   to distinguish RGBHV switching from video switching. The current select
   platform exposes the manual's video route query/tie path using `%`.
6. Add a dedicated save-global-preset button if desired.
7. Test native preset capacity on the exact hardware/firmware. The manual's
   model table lists the available global preset count as 12 or 16 depending
   on model; this scaffold validates 1..16 and does not yet encode per-model
   preset capacity.

The manual's response examples show verbose tie feedback (`Out..In..All`,
`Out..In..RGB`, `Out..In..Vid`, `Out..In..Aud`) and numeric responses for
individual tie queries. The parser supports these documented forms.

## License

MIT
