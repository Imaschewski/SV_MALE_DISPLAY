# Mandatory project instructions

## Sources of truth

Before proposing or making any change, read completely:

1. AI_WORKING_STATE.md
2. The files directly involved in the requested task
3. git status
4. git log --oneline -10

The newest hardware-verified Git commit and the latest confirmed decisions in
AI_WORKING_STATE.md are authoritative.

Newer confirmed decisions always override older decisions, prototypes, previous
implementations, chat history, comments and assumptions.

If instructions conflict or the newest decision is unclear, stop and ask the
user. Never guess.

## Mandatory approval gate

Before editing any file, report:

- confirmed Git anchor
- exact requested feature
- exact files that would be modified
- existing functionality that will remain unchanged
- expected visible result
- proposed validation steps

Then stop and wait for explicit user approval.

## Scope discipline

- Implement exactly one approved feature per iteration.
- Make the smallest possible patch.
- Never rewrite an entire working file when a local patch is sufficient.
- Never combine unrelated improvements.
- Preserve all accepted and hardware-tested behavior.
- Do not introduce alternative designs or revive older agreements.
- Do not modify files outside the announced scope.

## Protected areas

Do not modify these unless the user explicitly requests it:

- hardware drivers
- display initialization
- touch initialization
- LVGL port
- RGB panel configuration
- I2C and IO-expander code
- backlight code
- fonts
- alarm logic
- communication protocols
- unrelated pages or widgets

Never modify src/sv_latin_fonts.c unless the task explicitly concerns fonts.

## Validation

After an approved edit:

1. Show the exact diff.
2. Build the PlatformIO environment waveshare_7b.
3. If the build fails, fix only errors introduced by this change.
4. Do not apply speculative follow-up changes.
5. Do not commit, push or begin another feature.
6. Wait for physical hardware acceptance by the user.

## Acceptance and rollback

After hardware acceptance:

- update AI_WORKING_STATE.md with the verified result
- create one descriptive Git commit only when requested
- push only when explicitly requested

If rejected:

- revert the complete iteration to the previous confirmed commit
- do not layer repairs onto a rejected experiment

## Communication

Keep responses concise and concrete.
Do not repeatedly ask for files already available in the repository.
Do not explain basic concepts unless asked.
Never claim that a change is verified before the user confirms it on hardware.
