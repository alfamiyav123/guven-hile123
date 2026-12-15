# Abacus AI — task prompt

Copy everything below the line and paste it as-is.

---

## TASK

I maintain an internal CS2 cheat written in C++. I want you to survey current
open-source CS2 projects on GitHub, vet them properly, pull useful techniques
into my project, and refresh my offsets.

### My project

- C++20, MSVC v143, x64, "Ship" configuration
- Manual-mapped DLL plus a separate injector
- Rendering: my own immediate-mode UI layer (xdraw/xui) on top of D3D11
- Existing systems: schema resolver, cached pattern scanner, entity list,
  chams via a `generate_primitives` hook, glow, ESP overlay, legitbot/ragebot,
  backtrack, prediction, movement (bhop / airstrafe), material system
- Offsets come from the schema system plus patterns; I also have dumper JSON

### 1. RESEARCH

Find current CS2 projects on GitHub and rank them by:

- Commits within the last 6 months (CS2 updates often; a dead repo is useless)
- Stars and forks
- **Source available** — skip anything that only ships release binaries
- Relevance to: offset/schema dumpers, render hooking, movement math
  (bhop, autostrafe), lag compensation / backtrack, UI layers

For each repo report: name, link, stars, last commit, license, what it does
well, and what it could contribute to my project.

### 2. SECURITY REVIEW — MANDATORY

**Do not download or execute any compiled artifact (.dll / .exe). Review
source only.** A meaningful share of binaries distributed in this scene carry
stealers or RATs, and you cannot establish that a binary is clean without its
source.

Read the source and **reject the repo** if you find:

- Large embedded base64/hex blobs or encrypted payloads
- Unexpected network calls: Discord webhooks, pastebin, Telegram bot API,
  POSTs to unfamiliar hosts
- Reads of browser profiles, cookies, `Local State`, or wallet directories
- Clipboard scraping or crypto-address substitution
- Writes to `Run` / `RunOnce` registry keys, or scheduled-task creation
- Injection into any process other than the game itself
- Download-then-execute patterns (`URLDownloadToFile` + `ShellExecute`)
- Heavily obfuscated, uncommented code with no clear purpose

For every repo you call clean, state **which files you actually read and what
made you conclude it is clean**. "Looks fine" is not an answer.

### 3. LICENSE CHECK — MANDATORY

Report the license for each repo and tell me plainly what using it obliges
me to do:

- MIT / BSD / Apache → keep the copyright notice
- GPL / AGPL → **I would have to open-source my entire project under the
  same license**; if I keep it closed I cannot use this code
- No license → all rights reserved by default, not usable without permission

Do not copy code out of GPL or unlicensed repos. Learn the *technique* and let
me write my own implementation instead. Mark every repo explicitly as either
**CODE MAY BE REUSED** or **CONCEPT ONLY**.

### 4. OFFSET REFRESH

- Find a current CS2 dumper (`a2x/cs2-dumper` or an actively maintained fork)
- Produce `client_dll.json`, `offsets.json` and `buttons.json` for the
  current game build
- Diff the schema field names against the ones my project uses and **list what
  changed**
- Flag any pattern-based address that no longer resolves

### 5. INTEGRATION PROPOSALS

For each proposal give me:

- The exact file and function to touch
- Whether it conflicts with what I already have — in particular the
  `generate_primitives` hook, where my chams run; adding a second render path
  there is risky
- What to test before and after
- How to revert it

**Propose one change at a time.** Do not send a bulk patch; I need to be able
to tell which change broke what.

### 6. REPORT FORMAT

```
## Repo: <name>
- Link / Stars / Last commit / License
- What it does
- Security: files reviewed + verdict (CLEAN / SUSPICIOUS / REJECTED) + why
- Legal: CODE MAY BE REUSED / CONCEPT ONLY
- Value to my project: <specific>
- Integration step: <single, small, testable>
```

Finish with a **prioritised to-do list**.

### RULES

1. No downloading or running binaries. Source only.
2. No copying code whose license does not permit it.
3. Never say "this should work" — cite the source you read.
4. Do not guess, measure. If you claim an offset changed, show me the line
   from the dumper output.
