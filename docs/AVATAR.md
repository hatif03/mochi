# Mochi avatar

Canonical Open Bot Avatar for the whole application. Use this same JSON in the tray, overlay, setup, about, and empty states.

Validated strictly on 2027-01-01:

```
node .agents/skills/generate-avatar/scripts/validate.mjs --strict assets/avatar/mochi.json
```

Result: `ok: bounds x 20..80 y 10.5..86, area 3272; face: eyes drawn 1.45x, clearance 15.1`

## Definition

```json
{"version":1,"id":"mochi","name":"Mochi","body":{"path":"M20 54C20 34 34 20 50 20C66 20 80 34 80 54C80 72 66 86 50 86C34 86 20 72 20 54ZM42 22C44 12 56 8 68 12C64 16 58 20 50 22C46 22 43 22 42 22Z"},"eyes":{"x":50,"y":52,"spacing":16,"scale":1.15}}
```

The first subpath is a squat rice-cake body. The second is a leaf so the silhouette reads as mochi at 28 px. Do not add a mouth, color, or extra keys. The renderer supplies color and motion. Product colors are maroon `#6B1D2A` on off-white `#F6F0E8`. Preview SVG uses `--color "#6B1D2A"` on an off-white tile.

Files:

- `assets/avatar/mochi.json` — source of truth
- `assets/avatar/mochi.svg` — still preview from the validator
