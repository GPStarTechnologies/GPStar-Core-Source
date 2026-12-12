# Wand Orientation Request

## Intent

Allow the Proton Pack, or the Attenuator through the Pack, to request the
Wand's current nine-axis motion data. The Pack stores the response locally.

## Flow

1. The Attenuator sends `A_REQUEST_WAND_ORIENTATION` to the Pack. The Pack
   forwards the request to the Wand when the Wand is connected.
2. On the ESP32 Wand, receiving the request sets a pending-send flag.
3. On the next motion-data check, populate a shared struct with the current
   magnetometer, accelerometer, and gyroscope X, Y, and Z values.
4. Send the struct to the Pack as its own packet type, `PACKET_MOTION`, then
   clear the flag. The struct is sent with no command envelope, since the
   packet type identifies the payload.
5. The Pack stores a local copy and forwards every valid reading to the
   Attenuator as `PACKET_MOTION` when the Attenuator is connected.
6. The Attenuator stores every valid reading it receives from the Pack.

## Implementation

- Follow the existing preference struct population and serial communication
  patterns, such as `getWandPrefsObject()`.
- Define a shared struct containing the nine motion values. Populate a named
  instance with a helper, `sendWandOrientation()`, rather than building it
  inline in the send switch.
- Send the populated struct with `txObj()` and receive it directly with
  `rxObj()` into the Pack's `motionData`. `PACKET_MOTION` is a dedicated
  packet type, so no command or start/end wrapper is needed.
- Keep the Wand motion handling ESP32-only. Do not add streaming, forwarding
  of the response to the Attenuator, or unrelated behavior.

## Editing

- Use VS Code edits with Keep/Undo controls so each change can be reviewed.
- Do not use `apply_patch` or other direct file edits.
