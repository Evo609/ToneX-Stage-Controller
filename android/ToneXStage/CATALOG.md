# /stage/catalog: the effects of the controller, for the editor of the app

Firmware ToneX Stage Controller (4.3B and 1.69″) answers `GET /stage/catalog` with JSON that tells the
Android app which models every block has and which parameters each model has. The app builds its editor from
it (hold a tile on the Stage), so new or changed effects need no new app.

The catalog does not change while the controller runs: the app reads it once after connecting.
A firmware without it answers 404; the app then shows only the Amp editor (Gain, Bass, Mid, Treble, Volume).

## Format (version 1)

```json
{
  "version": 1,
  "categories": [
    {
      "category": "Reverb",
      "model": 52,
      "models": [
        {
          "value": 0,
          "name": "Spring 1",
          "params": [
            { "id": 53, "name": "Time",   "min": 0, "max": 10, "unit": "",  "decimals": 1, "lo": 0, "hi": 10 },
            { "id": 54, "name": "Pre-delay", "min": 0, "max": 500, "unit": "ms" },
            { "id": 56, "name": "Mix",    "min": 0, "max": 100, "unit": "%" },
            { "id": 51, "name": "Position", "min": 0, "max": 1, "options": ["Pre", "Post"] }
          ]
        },
        { "value": 4, "name": "Room", "params": [ ] }
      ]
    },
    {
      "category": "Amp",
      "model": -1,
      "models": [
        { "value": 0, "name": "Amp", "params": [
          { "id": 14, "name": "Gain", "min": 0, "max": 127 },
          { "id": 15, "name": "Bass", "min": 0, "max": 127 }
        ] }
      ]
    }
  ]
}
```

| Field | Meaning |
|---|---|
| `category` | The same text as `category` of the block in `/stage/state` (`blocks[].category`), compared without case. One entry per kind of block: Gate, Comp, EQ, Mod, Delay, Reverb, Amp, Cab. |
| `model` | Id of the parameter that chooses the model of the block (the app sends `p <model> <value>`), or `-1` when the block has one model. |
| `models[].value` | The value of the `model` parameter for this model. |
| `models[].name` | Shown on the chip: "Spring 1", "Plate", "Tape", "VIR". |
| `models[].params` | The parameters of this model, in the order to show. |
| `params[].id` | Parameter id, the same as the keys of `params` in `/stage/state` and in the command `p <id> <value>`. |
| `min`, `max` | The raw range that `/stage/state` reports and `p` accepts. Integers. |
| `step` | Optional, the raw step of − and + (1 by default). |
| `unit` | Optional, shown after the value: "ms", "%", "dB", "Hz". |
| `lo`, `hi`, `decimals` | Optional: the value shown for `min` and for `max`, straight line between, with that many decimals. Without them the raw value is shown. |
| `options` | Optional: names of the values `min`, `min+1`, … (on/off, Pre/Post, a type): shown as buttons instead of a slider. |

The block on/off switch is not in the catalog: the app sends `b <block id> <0|1>` as on the Stage.

Every parameter id in the catalog must be reported in `params` of `/stage/state`, so the editor shows the
value the pedal has. Values for the parameters of models that are not chosen may be missing.
