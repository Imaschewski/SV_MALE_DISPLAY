# Burger Menu Specification

Status: Accepted product requirement, recorded by D-019 on 2026-10-02.

This document defines the required Display navigation menu. It does not claim
that the current firmware implements every required entry or destination.

## Structure and Entries

The burger menu is a flat list with no submenus. All seven entries are
mandatory and appear together in this order whenever the menu is visible:

| Order | Entry | Destination page | Page owner |
| ---: | --- | --- | --- |
| 1 | HOME | HOME | Display UI |
| 2 | MOTOR | MOTOR | Display UI |
| 3 | TANKS | TANKS | Display UI |
| 4 | WETTER | WETTER | Display UI |
| 5 | GRAPHEN | GRAPHEN | Display UI |
| 6 | ALARME | ALARME | Display UI |
| 7 | SETUP | SETUP | Display UI |

No entry has conditional visibility. There are no optional or future entries
defined by this requirement.

## Navigation Behavior

- The burger button remains at the top left.
- HOME is the selected page after startup.
- Selecting an entry navigates to its corresponding page and does not
  automatically hide the menu.
- The menu remains flat; selecting an entry does not expose a submenu.

## Visibility and Layout

- The burger button retains the existing menu hide/show behavior.
- When the menu is shown, all seven entries are visible together.
- The content area retains its existing resize behavior when the menu is
  hidden or shown.
- Entry visibility is not conditional on page, data, or system state.

## Icons

No per-entry icons are required or decided. The existing burger button remains
at the top left; its current menu-toggle icon is not changed by this
specification.

## Accepted Decisions

- D-019 accepts the seven mandatory entries, their order, flat hierarchy,
  navigation behavior, visibility rules, and the preservation of existing
  burger placement, hide/show behavior, and content resizing.
- Existing accepted navigation behavior remains protected. This requirement
  does not authorize changes to unrelated pages or accepted page behavior.

## Open Questions

There are no open questions for the menu requirement defined here. Any changes
to this specification require explicit approval.

## Implementation Status

This is an accepted product requirement, not a statement of firmware
completion or hardware acceptance. UI source changes remain a separate,
explicitly authorized task.
