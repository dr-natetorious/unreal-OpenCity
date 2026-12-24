---
name: test-game
description: Run OpenCity automated tests and report real results. Use for validating C++ or gameplay changes. Detect and report silent skip conditions.
argument-hint: Optional test focus or tier
user-invocable: true
---

# Test Game

Use this skill to run OpenCity tests and report whether tests truly executed.

## Command
bash Tools/run_tests.sh

## Required validation
Always check first lines of output before trusting pass/fail:
bash Tools/run_tests.sh 2>&1 | head -3

Expected real run line:
[run_tests] Running all OpenCity tests...

Silent skip line:
[run_tests] Project not yet built — skipping automated tests.

If skip is detected, report:
- Tests did not run
- Build is required first
- Do not claim success based on stale output

## Reporting format
Return:
1. Did tests actually execute? yes or no
2. Final result summary
3. Any failing suites or key errors
4. Next required action

## Notes
Do not infer success from prior logs or tmp results. Only current command output counts.
