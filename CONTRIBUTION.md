# Contributing

This guide covers the Git, GitHub, code, and validation workflow for this repository. `AGENTS.md` contains the full instructions; follow it if anything here is unclear.

## Before starting

1. Check the working tree and available branches, then fetch `origin`.
2. Compare local branch names with remote branch names, excluding `origin/HEAD`. Create missing local tracking branches and fast-forward them only when they have no local-only commits. Never reset, overwrite, or delete branches to make the lists match. Ask the user what to do if any local-only branch exists or would need to be removed or overwritten to sync.
3. Switch to `vaxry`. If `origin/main` has commits that `vaxry` lacks, run `git merge --ff-only origin/main`. Stop if it cannot fast-forward; do not create a merge commit for this update.
4. Read `ROADMAP.md`, report the completed and next unfinished tasks, and get the user's choice before starting work. Report the next unfinished task in every roadmap section, so the Simulus section is reachable and not hidden behind the renderer tasks.

## Branching and commits

Start each change on a short, descriptive task branch based on the updated `vaxry` branch:

```sh
git fetch origin
git switch vaxry
git pull --ff-only origin vaxry
git switch -c descriptive-task-name
```

If `vaxry` does not exist locally, create it to track `origin/vaxry` first. Do not implement feature work directly on `main` or `vaxry`. If a pull cannot fast-forward or Git reports a conflict, stop and leave the repository state for the user to review. Do not reset, rebase, stash, discard changes, or force-push.

Keep each branch focused on one goal. Commit completed work on the task branch with a Conventional Commit message:

```text
type(scope): short imperative summary
```

Use a scope when it helps explain the area, and omit a final period. Common types include `feat`, `fix`, `docs`, `style`, `refactor`, `test`, `chore`, `build`, `ci`, and `perf`.

## Code and project conventions

- Use C++20 and format C++ with the repository's `.clang-format` settings.
- Keep code in the existing `src/core/`, `src/render/`, `src/platform/`, and `src/md/` areas where appropriate. Use the `sr` namespace and its nested namespaces.
- The app target and binary are named `software-renderer`. Renaming them to `simulus` changes the CMake `project()` and `add_executable()` names, the SDL window title, the usage strings, and the build commands in `README.md`, this file, and `AGENTS.md` in the same change.
- Give resources clear ownership and cleanup, especially SDL resources.
- Add or update focused tests for changed behavior, including relevant edge cases.
- Update `README.md` when behavior, build steps, command-line options, dependencies, architecture, or planned usage changes.
- Update `ROADMAP.md` when a planned step is actually complete: add `✓` immediately after its number without changing the step text or order.
- Do not commit generated build output or rendered images, including `build/`, `.ppm` files, and `.png` screenshots, unless a checked-in artifact is explicitly required.

## Build and validation

From the repository root, configure, build, test, and launch the app with:

```sh
cmake --preset default
cmake --build --preset default --parallel 2
ctest --preset default
./build/software-renderer
```

The `default` preset writes a Release build to `build/`. CMake rebuilds affected targets incrementally. CTest runs the test executables after they are built; it does not compile them. Run relevant checks when practical and report any checks that were skipped or failed.

## GitHub integration and review

After the task branch is complete:

1. Fetch `origin`, switch to `vaxry`, and run `git pull --ff-only origin vaxry` before integrating the task branch. Stop if the update cannot fast-forward. If a merge reports a conflict, stop and leave it for the user to review.
2. Merge the task branch into `vaxry`.
3. When publishing, push local branches with `git push --all origin`. Never force-push; stop if a push is rejected because it is not a fast-forward.
4. Use GitHub CLI (`gh`) to create or update a pull request with base `main` and head `vaxry`. Keep it open for review; do not merge it, close it, or enable auto-merge unless the user explicitly asks after review.
5. In the pull request, explain the reason and effects of the change, list the build and tests actually run, and mention skipped checks, limitations, or compatibility concerns. Include visual evidence when it helps review a visual change.
6. Report the pull request link and review status. Do not describe an open pull request as merged.
