#!/usr/bin/env bash
set -uo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

failures=0

resolve_python() {
    local candidate
    if [[ -n "${PLATFORMIO_EXE:-}" ]]; then
        candidate="$(dirname "$PLATFORMIO_EXE")/python.exe"
        if [[ -x "$candidate" ]] && "$candidate" -c 'import sys' >/dev/null 2>&1; then
            printf '%s\n' "$candidate"
            return 0
        fi
    fi
    for candidate in python3 python; do
        if command -v "$candidate" >/dev/null 2>&1 && "$candidate" -c 'import sys' >/dev/null 2>&1; then
            command -v "$candidate"
            return 0
        fi
    done
    return 1
}

run_check() {
    local name="$1"
    shift
    printf '\n== %s ==\n' "$name"
    "$@"
    local result=$?
    if (( result == 0 )); then
        printf 'PASS: %s\n' "$name"
    else
        printf 'FAIL: %s (exit %s)\n' "$name" "$result" >&2
        failures=$((failures + 1))
    fi
}

printf '\n== Git branch and status ==\n'
if ! command -v git >/dev/null 2>&1; then
    printf 'FAIL: git executable not found\n' >&2
    failures=$((failures + 1))
else
    branch="$(git rev-parse --abbrev-ref HEAD 2>/dev/null || true)"
    if [[ -z "$branch" || "$branch" == "master" || "$branch" != feature/* ]]; then
        printf "FAIL: checks must run on a feature branch (current: '%s')\n" "$branch" >&2
        failures=$((failures + 1))
    else
        printf 'Branch: %s\n' "$branch"
        git status --short --branch || failures=$((failures + 1))
        printf 'PASS: Git branch and status\n'
    fi
fi

if [[ -n "${PLATFORMIO_EXE:-}" ]]; then
    platformio=("$PLATFORMIO_EXE")
elif command -v pio >/dev/null 2>&1; then
    platformio=(pio)
elif command -v platformio >/dev/null 2>&1; then
    platformio=(platformio)
elif command -v python3 >/dev/null 2>&1 && python3 -m platformio --version >/dev/null 2>&1; then
    platformio=(python3 -m platformio)
elif command -v python >/dev/null 2>&1 && python -m platformio --version >/dev/null 2>&1; then
    platformio=(python -m platformio)
else
    platformio=()
fi

if ((${#platformio[@]})); then
    run_check 'PlatformIO firmware build' "${platformio[@]}" run -e waveshare_7b
    native_tests_skipped=false
    if command -v gcc >/dev/null 2>&1 && command -v g++ >/dev/null 2>&1; then
        run_check 'PlatformIO native tests' "${platformio[@]}" test -e native
    else
        native_tests_skipped=true
        printf 'SKIPPED_NATIVE_TESTS: local gcc and/or g++ is unavailable; native tests must run in CI.\n' >&2
    fi
else
    printf 'FAIL: PlatformIO CLI not found; build and native tests were not run\n' >&2
    printf 'SKIPPED_NATIVE_TESTS: PlatformIO CLI is unavailable.\n' >&2
    failures=$((failures + 1))
    native_tests_skipped=true
fi

python_path="$(resolve_python || true)"
if [[ -n "$python_path" ]]; then
    python_cmd=("$python_path")
else
    python_cmd=()
fi

if ((${#python_cmd[@]})); then
    run_check 'Decision and document validation' "${python_cmd[@]}" scripts/check-decisions.py
    run_check 'Regression matrix validation' "${python_cmd[@]}" scripts/check-regressions.py
else
    printf 'FAIL: Python 3 not found; project-memory validation was not run\n' >&2
    failures=$((failures + 1))
fi

printf '\n== Changed modules ==\n'
if command -v git >/dev/null 2>&1; then
    changed_paths="$( { git diff --name-only; git ls-files --others --exclude-standard; } | sort -u )"
    if [[ -z "$changed_paths" ]]; then
        printf 'No changed modules detected.\n'
    else
        printf '%s\n' "$changed_paths" | awk -F/ 'NF { print $1 }' | sort -u | sed 's/^/- /'
    fi
fi

if (( failures > 0 )); then
    printf '\nPROJECT-CHECK: FAIL (%s check(s) failed)\n' "$failures" >&2
    exit 1
fi

if [[ "${native_tests_skipped:-false}" == true ]]; then
    printf '\nPROJECT-CHECK: PASS (SKIPPED_NATIVE_TESTS; CI validation required)\n'
    exit 0
fi

printf '\nPROJECT-CHECK: PASS\n'