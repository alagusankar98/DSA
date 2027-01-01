#!/usr/bin/env python3
"""Stop hook: a new C++ exercise file must carry a TOPIC MAP.

Rule: .agents/rules/cpp-notes.md, "The topic map". Any uncommitted (new) file CPP/NN-Topic/NN_name.cpp that sets the
owner a task or predictions ("// TASK" or "// PREDICT") must have a "// TOPIC MAP" block mapping each thing the owner
writes or predicts to a cold question of the topic. Committed files are left alone.

Checks only that the map exists, not that it's honest.
"""
import json
import re
import subprocess
import sys

FILE = re.compile(r"^CPP/\d\d-[^/]+/\d\d_[^/]+\.cpp$")


def main() -> int:
    try:
        payload = json.load(sys.stdin)
    except ValueError:
        payload = {}
    root = subprocess.run(["git", "rev-parse", "--show-toplevel"], capture_output=True, text=True).stdout.strip()
    if not root:
        return 0
    status = subprocess.run(
        ["git", "status", "--porcelain", "--untracked-files=all", "--", "CPP"],
        capture_output=True, text=True, cwd=root,
    ).stdout.splitlines()

    missing = []
    for line in status:
        code, path = line[:2], line[3:]
        if code not in ("??", "A ", "AM") or not FILE.match(path):
            continue
        try:
            text = open(f"{root}/{path}", encoding="utf-8").read()
        except OSError:
            continue
        sets_work = "// TASK" in text or "// PREDICT" in text
        if sets_work and "// TOPIC MAP" not in text:
            missing.append(path)

    if not missing:
        return 0
    reason = (
        "New C++ exercise file(s) without a TOPIC MAP: " + ", ".join(missing) + ". "
        "Per .agents/rules/cpp-notes.md 'The topic map': add a '// TOPIC MAP' block after THE PAIN, mapping every "
        "thing the owner writes, each requirement and each question to a cold question of the current topic; "
        "mark everything else GIVEN or cut it."
    )
    if payload.get("stop_hook_active"):
        # Already blocked once this turn: don't loop, tell the owner instead.
        print(json.dumps({"systemMessage": "Topic-map check: " + reason}))
        return 0
    print(json.dumps({"decision": "block", "reason": reason}))
    return 0


if __name__ == "__main__":
    sys.exit(main())
