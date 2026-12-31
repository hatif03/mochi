# Mochi avatar

Canonical Open Bot Avatar for the whole application. Use this same JSON in the tray, overlay, setup, about, and empty states.

Validated strictly on 2027-01-01:

```
node .agents/skills/generate-avatar/scripts/validate.mjs --strict assets/avatar/mochi.json
```

Result: `ok: bounds x 18..82 y 10.4..86, area 3582; face: eyes drawn 1.45x, clearance 17.1, gaze L1 R1 U1 D1`

## Definition

```json
{"version":1,"id":"mochi","name":"Mochi","body":{"path":"M18 50C18 32 32 18 50 18C68 18 82 32 82 50C82 70 68 86 50 86C32 86 18 70 18 50ZM46 20C52 12 64 8 74 12C70 16 62 20 54 22C50 22 47 21 46 20Z"},"eyes":{"x":50,"y":50,"spacing":16,"scale":1.15}}
```

The first subpath is a round rice-cake body. The second is a leaf so the silhouette reads as mochi at 28 px. Do not add a mouth, color, or extra keys. The engine supplies color and motion.

Files:

- `assets/avatar/mochi.json` — source of truth
- `assets/avatar/mochi.svg` — still preview from the validator
