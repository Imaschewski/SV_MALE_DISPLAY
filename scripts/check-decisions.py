#!/usr/bin/env python3
"""Validate authoritative project memory and optional source-change policy."""

from __future__ import annotations

import argparse
import re
import subprocess
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
BASELINE = "7d1702e"
PROTECTED_PATHS = {
    "src/rgb_lcd_port.cpp", "src/rgb_lcd_port.h",
    "src/lvgl_port.cpp", "src/lvgl_port.h",
    "src/gt911.cpp", "src/gt911.h",
    "src/touch.cpp", "src/touch.h",
    "src/i2c.cpp", "src/i2c.h",
    "src/io_extension.cpp", "src/io_extension.h",
    "src/backlight.cpp", "src/backlight.h",
    "src/sv_latin_fonts.c",
}


def git_output(*args: str) -> str:
    result = subprocess.run(
        ["git", *args], cwd=ROOT, check=True, capture_output=True, text=True
    )
    return result.stdout.strip()


def changed_files(base_ref: str) -> set[str]:
    git_output("rev-parse", "--verify", f"{base_ref}^{{commit}}")
    output = git_output("diff", "--name-only", f"{base_ref}...HEAD")
    return {line.replace("\\", "/") for line in output.splitlines() if line}


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--base-ref",
        help="also enforce protected-path and source-to-memory rules against this commit",
    )
    args = parser.parse_args()

    errors: list[str] = []
    current_path = ROOT / "docs/project/CURRENT_STATE.md"
    decisions_path = ROOT / "docs/project/DECISIONS.md"
    accepted_path = ROOT / "docs/project/ACCEPTED_FEATURES.md"
    required_paths = (current_path, decisions_path, accepted_path)

    for path in required_paths:
        if not path.is_file():
            errors.append(f"Missing project-memory file: {path.relative_to(ROOT)}")

    if not errors:
        current = current_path.read_text(encoding="utf-8")
        decisions = decisions_path.read_text(encoding="utf-8")
        accepted = accepted_path.read_text(encoding="utf-8")

        baseline_match = re.search(
            r"Authoritative hardware-accepted baseline: commit `([0-9a-f]{7,40})`",
            current,
        )
        if not baseline_match or baseline_match.group(1) != BASELINE:
            errors.append(f"CURRENT_STATE must identify {BASELINE} as its baseline")
        else:
            try:
                git_output("cat-file", "-e", f"{baseline_match.group(1)}^{{commit}}")
            except subprocess.CalledProcessError:
                errors.append(f"CURRENT_STATE references an unknown commit: {BASELINE}")

        decision_ids = re.findall(r"^\|\s*(D-\d{3})\s*\|", decisions, re.MULTILINE)
        duplicates = sorted({item for item in decision_ids if decision_ids.count(item) > 1})
        if duplicates:
            errors.append("Duplicate decision IDs: " + ", ".join(duplicates))
        if "D-001" not in decision_ids or not re.search(
            r"\|\s*D-001\s*\|[^\n]*`7d1702e`", decisions
        ):
            errors.append("DECISIONS must record D-001 as the 7d1702e baseline decision")

        feature_ids = re.findall(r"^\|\s*(AF-\d{3})\s*\|", accepted, re.MULTILINE)
        duplicates = sorted({item for item in feature_ids if feature_ids.count(item) > 1})
        if not feature_ids:
            errors.append("ACCEPTED_FEATURES has no accepted-feature entries")
        if duplicates:
            errors.append("Duplicate accepted-feature IDs: " + ", ".join(duplicates))

    if args.base_ref:
        try:
            paths = changed_files(args.base_ref)
        except (subprocess.CalledProcessError, FileNotFoundError) as error:
            errors.append(f"Could not compare changes with base ref {args.base_ref}: {error}")
            paths = set()

        protected = sorted(paths & PROTECTED_PATHS)
        if protected:
            errors.append("Protected hardware/font paths changed: " + ", ".join(protected))

        source_changes = {
            path for path in paths if path.startswith(("src/", "include/"))
        }
        memory_changes = {
            path for path in paths if path.startswith("docs/project/")
        }
        if source_changes and not memory_changes:
            errors.append(
                "Source/header changes require a corresponding docs/project/ update"
            )

    if errors:
        for error in errors:
            print(f"FAIL: {error}", file=sys.stderr)
        return 1

    print(f"PASS: project decisions and baseline {BASELINE} are valid")
    if args.base_ref:
        print("PASS: protected paths and source-to-memory policy are valid")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())