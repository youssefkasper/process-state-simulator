# Process State Transition Simulator

A private two-person Operating Systems project implementing a C11 command-line simulator for the seven-state process transition model. The finished program will use a fixed-size process table to demonstrate process admission, dispatch, I/O, suspension, activation, and termination. It will simulate state transitions only; it will not create or control real operating-system processes.

## Current status

The repository is in the project-setup stage. This stage covers architecture, documentation, task ownership, and collaboration settings. Simulator source files, shared headers, the Makefile, and executable tests are not implemented yet. No build or test success is claimed.

Implementation will take place on separate feature branches after the setup pull request has been reviewed.

## Team and responsibilities

| Contributor | Planned responsibility | Main focus |
| --- | --- | --- |
| youssefkasper | Approximately 70% | Architecture, shared interfaces, process table, CPU operations, CLI, integration, build configuration, and integration testing |
| mouadamjar | Approximately 30% | State names, legal-transition validation, suspension, activation, I/O completion, related unit tests, and validation documentation |

These percentages describe planned responsibility and integration effort, not lines of code. See [TEAM_TASKS.md](docs/TEAM_TASKS.md) for file ownership and dependencies.

## Development environment

The chosen development environment is **Arch Linux with GCC and Make**, using C11. Git and GitHub CLI are used for version control and collaboration.

The setup environment was checked on 2026-12-08 and contained:

- Arch Linux (rolling), running kernel `7.3.6-arch1-2` on x86_64
- Git 2.56.1
- GitHub CLI 2.106.0, authenticated as `youssefkasper`
- GCC 16.2.1
- GNU Make 4.4.1

If any required tool is missing on an Arch development machine, the relevant packages can be installed with:

```sh
sudo pacman -S --needed base-devel git github-cli
```

Package installation is a manual step; no packages were installed during repository setup. The original assignment's request for Ubuntu terminal evidence still needs instructor confirmation. Arch output must not be presented as Ubuntu output.

## Documentation

- [Requirements](docs/REQUIREMENTS.md): states, transitions, invariants, menu, exclusions, and deliverables
- [Team tasks](docs/TEAM_TASKS.md): the 70/30 ownership plan, file boundaries, branches, and dependencies
- [Git workflow](docs/GIT_WORKFLOW.md): branch, review, conflict-resolution, and pull-request rules
- [Design contract](docs/DESIGN_CONTRACT.md): shared C types, interfaces, module authority, and error conventions
- [Test plan](docs/TEST_PLAN.md): required and additional cases, all currently unexecuted
- [Report checklist](docs/REPORT_CHECKLIST.md): eventual submission evidence and items to confirm with the instructor

## Proposed source layout

The following layout is a plan, not a statement that these files already exist:

```text
include/
    process.h
    process_table.h
    state.h
    cpu_operations.h
    suspension_operations.h
    cli.h
    history.h                  # only if optional history is attempted
src/
    main.c
    cli.c                      # if kept separate from main.c
    process_table.c
    cpu_operations.c
    state.c
    suspension_operations.c
    history.c                  # only if optional history is attempted
tests/
    test_process_table.c
    test_cpu_operations.c
    test_state.c
    test_suspension_operations.c
    test_integration.c
docs/
Makefile
README.md
```

The shared headers will define the state enum, process and process-table structures, operation return values, and public function prototypes. youssefkasper will coordinate changes to those headers after the interface contract is reviewed.

## Build and test

Build commands will become available with the implementation. The planned commands are:

```sh
make
make test
make clean
```

They are not runnable yet because the implementation and Makefile have not been added. The planned strict flags are `-std=c11 -Wall -Wextra -Wpedantic -Werror`. A separate optional sanitizer target may use AddressSanitizer and UndefinedBehaviorSanitizer when supported; results will be reported only if that target is actually run.

## Collaboration

`main` contains reviewed releases and `develop` is the integration branch. Feature branches target `develop` through pull requests. youssefkasper reviews and controls merging, and both contributors keep changes within their assigned module boundaries. See [GIT_WORKFLOW.md](docs/GIT_WORKFLOW.md) for the working procedure.
