#!/usr/bin/env bash
set -euo pipefail

usage() {
    printf 'Usage: %s --description "Descriptive summary" [--push]\n' "$0" >&2
}

description=""
#!/usr/bin/env bash
set -euo pipefail

usage() {
    printf 'Usage: %s --description "Descriptive summary" [--push]\n' "$0" >&2
}

description=""
push_branch=false
while (($#)); do
    case "$1" in
        --description)
            (($# >= 2)) || { usage; exit 2; }
            description="$2"
            shift 2
            ;;
        --push)
            push_branch=true
            shift
            ;;
        *)
            usage
            exit 2
            ;;
    esac
done

if ((${#description} < 12 || ${#description} > 120)); then
    printf 'Description must be between 12 and 120 characters.\n' >&2
    exit 2
fi

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

branch="$(git rev-parse --abbrev-ref HEAD)"
if [[ "$branch" == "master" || "$branch" != feature/* ]]; then
    printf "Checkpoint requires a feature branch; current branch is '%s'.\n" "$branch" >&2
    exit 1
fi

if ! grep -Fq 'Current iteration: `HARDWARE_ACCEPTED`' docs/project/CURRENT_STATE.md || \
   ! grep -Fq 'ACCEPTED ON HARDWARE' docs/project/CURRENT_STATE.md; then
    printf 'Checkpoint requires a recorded HARDWARE_ACCEPTED state and acceptance phrase.\n' >&2
    exit 1
fi

"$ROOT/scripts/project-check.sh"

native_tests_skipped=false
if ! command -v gcc >/dev/null 2>&1 || ! command -v g++ >/dev/null 2>&1; then
    native_tests_skipped=true
fi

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

get_ci_native_result() {
    local commit_sha="$1"
    command -v gh >/dev/null 2>&1 || {
        printf 'GitHub CLI is required to verify native CI for the exact commit.\n' >&2
        return 3
    }
    local python_cmd
    python_cmd="$(resolve_python || true)"
    if [[ -z "$python_cmd" ]]; then
        printf 'Python is required to inspect GitHub Actions results.\n' >&2
        return 3
    fi

    local runs_json
    runs_json="$(gh run list --commit "$commit_sha" --workflow ci.yml --limit 100 --json databaseId,headSha,status)" || {
        printf 'Could not query GitHub Actions; authenticate gh and retry.\n' >&2
        return 3
    }
    local run_rows
    run_rows="$(printf '%s' "$runs_json" | "$python_cmd" -c 'import json,sys; sha=sys.argv[1]; [print(str(run["databaseId"])+"|"+run.get("status", "")) for run in json.load(sys.stdin) if run.get("headSha") == sha]' "$commit_sha")"
    if [[ -z "$run_rows" ]]; then
        printf 'missing\n'
        return 1
    fi

    local saw_pending=false
    local saw_failure=false
    while IFS='|' read -r run_id run_status; do
        local jobs_json
        jobs_json="$(gh run view "$run_id" --json jobs)" || {
            printf 'Could not read jobs for GitHub Actions run %s.\n' "$run_id" >&2
            return 3
        }
        local job_state
        job_state="$(printf '%s' "$jobs_json" | "$python_cmd" -c 'import json,sys; jobs=json.load(sys.stdin).get("jobs", []); job=next((item for item in jobs if item.get("name")=="Native unit tests"), None); print("success" if job and job.get("conclusion")=="success" else "pending" if sys.argv[1]!="completed" or (job and job.get("status")!="completed") else "failed")' "$run_status")"
        case "$job_state" in
            success) printf 'success:%s\n' "$run_id"; return 0 ;;
            pending) saw_pending=true ;;
            failed) saw_failure=true ;;
        esac
    done <<< "$run_rows"
    if [[ "$saw_pending" == true ]]; then printf 'pending\n'; return 1; fi
    if [[ "$saw_failure" == true ]]; then printf 'failed\n'; return 2; fi
    printf 'missing\n'
    return 1
}

append_checkpoint_record() {
    local commit_sha="$1"
    local run_id="$2"
    if ! grep -Eiq "^- CHECKPOINTED: \\`$commit_sha\\`;" docs/project/CURRENT_STATE.md; then
        printf '\n- CHECKPOINTED: `%s`; GitHub Actions run `%s`; Native unit tests succeeded.\n' \
            "$commit_sha" "$run_id" >> docs/project/CURRENT_STATE.md
        git add -- docs/project/CURRENT_STATE.md
        git commit -m "Mark provisional checkpoint ${commit_sha:0:7} verified"
        git push origin "$branch"
    fi
}

head_subject="$(git log -1 --format=%s)"
if [[ "$head_subject" == PROVISIONAL:* ]]; then
    if [[ -n "$(git status --porcelain)" ]]; then
        printf 'PROVISIONAL_CI_BLOCKED: pending changes differ from the provisional commit; resolve them before checking CI.\n' >&2
        exit 1
    fi

    head_sha="$(git rev-parse HEAD)"
    if ci_result="$(get_ci_native_result "$head_sha")"; then
        run_id="${ci_result#success:}"
        append_checkpoint_record "$head_sha" "$run_id"
        printf 'CHECKPOINTED: provisional commit %s passed native CI run %s.\n' "$head_sha" "$run_id"
        exit 0
    else
        ci_status=$?
    fi
    case "$ci_status:$ci_result" in
        1:pending:*)
            printf 'PROVISIONAL_CI_PENDING: %s; rerun after GitHub Actions completes.\n' "$ci_result"
            exit 2
            ;;
        3:*) exit 1 ;;
        *)
            printf 'PROVISIONAL_CI_FAILED: no successful Native unit tests job for exact commit %s. Keep it provisional; correct or revert with a new commit.\n' "$head_sha" >&2
            exit 1
            ;;
    esac
fi

if ! git diff --quiet; then
    printf 'Unstaged tracked changes exist; stage the intended checkpoint first.\n' >&2
    exit 1
fi
if [[ -n "$(git ls-files --others --exclude-standard)" ]]; then
    printf 'Untracked files exist; stage or remove them before checkpointing.\n' >&2
    exit 1
fi

staged_files="$(git diff --cached --name-only)"
if [[ -z "$staged_files" ]]; then
    printf 'No staged changes to checkpoint.\n' >&2
    exit 1
fi
if printf '%s\n' "$staged_files" | grep -Eiq '(^|/)(\.env|.*\.(pem|key|p12|pfx)|credentials?[^/]*)$'; then
    printf 'A staged secret/credential filename was detected.\n' >&2
    exit 1
fi
git diff --cached --check
staged_patch="$(git diff --cached --)"
if printf '%s\n' "$staged_patch" | grep -Eiq '^\+.*(-----BEGIN (RSA |EC |OPENSSH )?PRIVATE KEY-----|AKIA[0-9A-Z]{16}|gh[pousr]_[A-Za-z0-9_]{20,}|api[_-]?key.*[:=].{16,})'; then
    printf 'A staged secret-like value was detected.\n' >&2
    exit 1
fi

if [[ "$native_tests_skipped" == true ]]; then
    commit_message="PROVISIONAL: $description"
else
    commit_message="Hardware accepted: $description"
fi
git commit -m "$commit_message"

if [[ "$native_tests_skipped" == true ]]; then
    provisional_sha="$(git rev-parse HEAD)"
    git push origin "$branch"
    printf 'PROVISIONAL_CI_PENDING: pushed %s to %s; checkpointing waits for successful native CI.\n' "$provisional_sha" "$branch"
    exit 2
fi

if $push_branch; then
    git push origin "$branch"
fi
printf 'Checkpoint created on %s. No merge was performed.\n' "$branch"