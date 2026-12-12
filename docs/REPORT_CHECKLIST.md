# Report and Submission Checklist

## Items to confirm with the instructor

- [ ] **Team size:** the source assignment specifies five students, but the actual team has exactly two members: youssefkasper and mouadamjar. Confirm that the two-person submission and approximately 70/30 responsibility split are acceptable. Do not add fictional students.
- [ ] **Final terminal environment:** the assignment names Ubuntu for terminal evidence, while the chosen development environment is Arch Linux. Confirm whether genuine Arch Linux evidence is acceptable or whether separate Ubuntu evidence is required. Never describe Arch output as Ubuntu output.

## Completed source and documentation package

- [x] All necessary `.c` and `.h` files are included.
- [x] The Makefile builds `build/process_state_simulator` and supports `make test`, `make sanitize`, and `make clean`.
- [x] Build and run instructions are in [README.md](../README.md).
- [x] Strict flags `-std=c11 -Wall -Wextra -Wpedantic -Werror` are used.
- [x] Unit, real-module integration, isolated CLI, and production CLI tests are included.
- [x] Actual test and sanitizer results are recorded in [TEST_RESULTS.md](TEST_RESULTS.md).
- [x] The report source is [REPORT.md](REPORT.md).
- [x] The contribution section names only youssefkasper and mouadamjar and describes completed work.
- [x] Optional history remains excluded; all required menu operations are complete.

## Report contents

The report covers:

- [x] Background and objective
- [x] Exactly seven state definitions
- [x] Exactly twelve transition rules
- [x] System and detailed design
- [x] Build and run instructions
- [x] Testing results from executed tests
- [x] Defects found and corrected during integration
- [x] Two-person contribution statement
- [x] Conclusion and submission notes

## Genuine terminal evidence still to capture

Use [DEMO_GUIDE.md](DEMO_GUIDE.md) on the team's own machine. Record the distribution and tool versions alongside the evidence.

- [ ] Normal-transition evidence: create, active admission, dispatch, and termination
- [ ] Suspended-path evidence: suspension, rejected suspended dispatch, activation, and suspended-blocked I/O completion
- [ ] CPU-busy rejection showing the second ready process remains `READY_ACTIVE`
- [ ] Invalid-operation evidence showing rejection without a state change
- [ ] CPU release after I/O request, with another process subsequently dispatched
- [ ] Test output from the environment actually used
- [ ] No invented output, mock screenshots, or claims about unexecuted tests

The automated integration suite also verifies CPU release after running-process suspension and termination. Capture those paths interactively as well if the instructor expects every release path in the screenshots.

## Final submission checks

- [ ] Export the report with the required naming convention for the actual two-person team.
- [ ] Add the genuine terminal evidence required by the instructor.
- [ ] Confirm that the submitted archive contains no build outputs, credentials, tokens, private keys, or unrelated files.
- [ ] Merge the reviewed final integration pull request and prepare the reviewed release from `develop` to `main`.

## Environment record

The chosen Arch development environment was checked on 2026-12-08. The automated final build and sanitizer results currently recorded in [TEST_RESULTS.md](TEST_RESULTS.md) came from a separately identified Debian GNU/Linux 12 environment with GCC 12.2.0 and GNU Make 4.3. GitHub Actions provides additional Ubuntu CI. These environments are kept distinct; no result is relabeled.
