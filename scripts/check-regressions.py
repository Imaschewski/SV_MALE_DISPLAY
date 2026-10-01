#!/usr/bin/env python3
"""Check that accepted features and required geometry have regression entries."""

from __future__ import annotations

import re
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
COVERAGE = {
    "AF-001": ("Waveshare 7B firmware compatibility", "Display/touch hardware operation"),
    "AF-002": ("Navigation and all pages",),
    "AF-003": ("Navigation and all pages",),
    "AF-004": ("HOME drawer and navigation",),
    "AF-005": ("Status indicators",),
    "AF-006": ("Latin glyphs",),
    "AF-007": ("MOTOR page",),
    "AF-008": ("HOME coordinates",),
}


def main() -> int:
    accepted_path = ROOT / "docs/project/ACCEPTED_FEATURES.md"
    matrix_path = ROOT / "docs/project/REGRESSION_MATRIX.md"
    errors: list[str] = []

    for path in (accepted_path, matrix_path):
        if not path.is_file():
            errors.append(f"Missing regression input: {path.relative_to(ROOT)}")
    if errors:
        for error in errors:
            print(f"FAIL: {error}", file=sys.stderr)
        return 1

    accepted = accepted_path.read_text(encoding="utf-8")
    matrix = matrix_path.read_text(encoding="utf-8")
    accepted_ids = set(re.findall(r"^\|\s*(AF-\d{3})\s*\|", accepted, re.MULTILINE))

    for feature_id in sorted(accepted_ids):
        labels = COVERAGE.get(feature_id)
        if labels is None:
            errors.append(f"No regression-matrix mapping is defined for {feature_id}")
        elif not any(label in matrix for label in labels):
            errors.append(f"No regression entry found for accepted feature {feature_id}")

    required_geometry = {
        "all-page navigation visibility": "every page with navigation visible and hidden",
        "all four HOME drawer/navigation combinations": "all four combinations",
        "MOTOR display regression": "MOTOR page (AF-007)",
    }
    for check, phrase in required_geometry.items():
        if phrase not in matrix:
            errors.append(f"Regression matrix is missing {check}")

    if "Calibration mathematics is excluded until a formal specification is accepted." not in matrix:
        errors.append("Calibration regression must remain gated on an accepted specification")

    if errors:
        for error in errors:
            print(f"FAIL: {error}", file=sys.stderr)
        return 1

    print(f"PASS: {len(accepted_ids)} accepted features have regression entries")
    print("PASS: required page, navigation, HOME drawer, and MOTOR geometry are listed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())