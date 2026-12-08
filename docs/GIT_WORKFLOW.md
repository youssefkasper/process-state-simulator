# Git Workflow

## Branch roles

- `main` contains reviewed releases.
- `develop` is the integration branch.
- Work occurs on feature branches, not directly on `main` or `develop`.
- Feature pull requests target `develop`. The leader reviews and controls merging.
- The setup work uses `feature/project-setup`. Implementation branches are created from the latest `develop` only when implementation begins.

## Starting a task

Update `develop` before creating a feature branch:

```sh
git switch develop
git pull --ff-only origin develop
git switch -c feature/<short-description>
```

Stay within the assigned modules in [TEAM_TASKS.md](TEAM_TASKS.md). Coordinate shared-header changes with youssefkasper instead of making unilateral edits or duplicating shared types.

## While working

- Keep commits small and focused on one logical change.
- Use concise commit messages in normal imperative wording, such as `Add legal-transition validation`.
- Build and run relevant tests once the implementation and build targets exist.
- Do not commit build outputs, credentials, tokens, private keys, or personal information.
- Do not commit directly to `main` or `develop`.

Update from the latest `develop` before finishing as well as before starting. Merge it into the feature branch and resolve any conflicts before opening or updating the pull request:

```sh
git fetch origin
git switch feature/<short-description>
git merge origin/develop
```

Resolve conflicts selectively. Read both sides, preserve the intended behavior from each, and check the result against the design contract. Do not resolve an entire conflicted file by choosing all `ours` or all `theirs`. After resolving, inspect the diff and rerun the available checks.

## Pull requests

Push the feature branch normally:

```sh
git push -u origin feature/<short-description>
```

Open the pull request with base `develop` and the feature branch as compare. Describe what changed, which requirement or issue it covers, what checks were actually run, and any remaining limitations. Keep the description direct and truthful; do not claim tests or sanitizers that were not executed.

The leader reviews and controls merging. Do not force-push shared branches. Use normal pushes and additional commits to address review feedback. Reviewed release updates from `develop` to `main` are coordinated by the leader after integration is ready.
