# Create a JavaScript .mjs Script — Felix C-256 Simulator Rules

The rules of the `create-javascript-mjs` skill that are specific to this
project. They extend `SKILL.md`, and take precedence where they differ.

- The scripts in `maintenance/scripts/` are generated: use them as models,
  but do not edit them.
- Put a new script in `maintenance/scripts/`, without a `DO NOT EDIT!`
  comment, and add it to `scripts` in
  the top-level `package.json`. There is no `tests/package.json`.
- Prefer the built-in modules of Node.js; ask before adding an npm
  package.
