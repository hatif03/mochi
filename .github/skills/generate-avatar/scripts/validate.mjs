#!/usr/bin/env node
// Cross-platform wrapper around the bundled Open Bot Avatar validator.
//   node scripts/validate.mjs <file.json|-> [--strict] [--svg out.svg] [--color #hex] [--state s] [--mood m] [--time s]
import { spawnSync } from "node:child_process";
import { existsSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const engine = path.join(here, "..", "engine", "scripts", "avatar-validate.ts");
if (!existsSync(engine)) {
  console.error(`error: bundled avatar engine not found at ${engine}`);
  process.exit(2);
}

const result = spawnSync(process.execPath, [engine, ...process.argv.slice(2)], {
  stdio: "inherit",
});
process.exit(result.status ?? 1);
