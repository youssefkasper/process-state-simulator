# Report and Submission Checklist

This checklist is for the eventual submission. It is not the final report, a contribution statement, or a record of completed testing. Every submission item remains unchecked during setup.

## Items to confirm with the instructor

- [ ] **Team size:** the source assignment specifies a five-person team, but the actual team has exactly two members: youssefkasper and mouadamjar. Confirm that a two-person submission and an approximately 70/30 responsibility split are acceptable. Do not add three fictional students.
- [ ] **Final terminal environment:** the original assignment names Ubuntu for final terminal evidence, while the chosen development environment is Arch Linux. Confirm whether genuine Arch Linux terminal evidence is acceptable or whether separate Ubuntu evidence is required. Never describe Arch output as Ubuntu output or fabricate screenshots.

## Source and documentation package

- [ ] Include all necessary `.c` and `.h` files.
- [ ] Include the Makefile and the agreed test sources.
- [ ] Include accurate build and run instructions for `make`, `make test`, and `make clean`.
- [ ] Document the strict flags `-std=c11 -Wall -Wextra -Wpedantic -Werror`.
- [ ] If the optional sanitizer target is used, record the actual command, environment, and output; make no sanitizer claim otherwise.
- [ ] Check that the submission contains no credentials, tokens, private keys, personal information, or unrelated project files.

## Report, approximately 4–6 pages

- [ ] Background
- [ ] State definitions for exactly seven states
- [ ] Transition rules for exactly twelve transitions
- [ ] System design
- [ ] Detailed design
- [ ] Testing results from tests actually executed
- [ ] Conclusion
- [ ] Build and run instructions
- [ ] A truthful contribution section covering only youssefkasper and mouadamjar, based on work actually completed rather than line counts

The planned 70/30 ownership split is in [TEAM_TASKS.md](TEAM_TASKS.md). It must not be presented as a final statement of completed contributions until the work is finished and reviewed.

## Genuine terminal evidence

Capture real terminal evidence only after implementation. Record the distribution and tool versions alongside the evidence, and retain enough context to reproduce each run.

- [ ] Normal-transition evidence: create, active admission, dispatch, and termination
- [ ] Suspended-path evidence: suspension, rejected suspended dispatch where applicable, activation, and suspended-blocked I/O completion
- [ ] CPU-busy rejection evidence showing the second ready process remains `READY_ACTIVE`
- [ ] Invalid-operation evidence showing rejection without a state change
- [ ] Evidence that the CPU is released after I/O request, running-process suspension, and termination
- [ ] Test output from the environment actually used
- [ ] No invented output, mock screenshots, or claims about unexecuted tests

See [TEST_PLAN.md](TEST_PLAN.md) for the cases to execute before preparing this evidence.

## Environment record from setup

The following environment was actually detected on 2026-12-08. These are environment checks only, not simulator build or test results.

| Check | Detected result |
| --- | --- |
| `/etc/os-release` | `PRETTY_NAME="Arch Linux"`; `ID=arch`; rolling build |
| `uname -a` | `Linux kasper 7.3.6-arch1-2 #1 SMP PREEMPT_DYNAMIC Sat, 28 Nov 2026 21:15:57 +0000 x86_64 GNU/Linux` |
| `git --version` | `git version 2.56.1` |
| `gh --version` | `gh version 2.106.0 (2026-11-25)` |
| `gh auth status` | Active GitHub account `youssefkasper`; Git operations protocol HTTPS |
| `gh api user --jq .login` | `youssefkasper` |
| `gcc --version` | `gcc (GCC) 16.2.1 20260810` |
| `make --version` | `GNU Make 4.4.1` |

All required development tools were present. No `sudo` command or package installation was run. If a fresh Arch machine needs the tools, the documented package command is `sudo pacman -S --needed base-devel git github-cli`; it should be run only with the user's confirmation.

No Ubuntu environment was used or detected. No simulator build, test run, sanitizer run, screenshot, final report, or final contribution statement exists during setup.
