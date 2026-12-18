# Repository workflow

These instructions apply to work in this repository.

## Startup

At the start of every session, before other work:

1. Fetch from `origin` so remote branch information is current.
2. Compare the number and names of local branches with remote branches, excluding the `origin/HEAD` symbolic reference. If remote branches are missing locally, create local tracking branches for them and fast-forward existing local branches only when they have no local-only commits. Never reset, overwrite, or delete a local branch to make the lists match.
3. Switch to `vaxry` and, if `origin/main` has commits that `vaxry` lacks, update it with `git merge --ff-only origin/main`. If it cannot fast-forward, stop and inform the user. Do not create a merge commit.
4. If any local-only branch exists, or any local-only branch would need to be removed or overwritten to sync, ask the user what to do before changing those branches.
5. Read `ROADMAP.md` and tell the user which tasks it lists, how many are done (marked `✓`), and which is the next unfinished task in each section, including the Simulus section. Do not start any task until the user picks one.

## Branching

1. Before changing code, inspect the working tree and available branches. Keep any existing user changes intact.
2. Before starting feature work, fetch from `origin`, switch to local `vaxry`, and update it with `git pull --ff-only origin vaxry`. This ensures the task branch starts from the latest remote version without creating an automatic merge commit.
3. If the update cannot fast-forward, stop and inform the user. Do not merge, rebase, reset, stash, or discard changes to make it succeed.
4. Create a task-specific branch from the updated `vaxry` and switch to it before editing. Use a short, descriptive, kebab-case name, such as `triangle-rasterizer` or `depth-buffer`.
5. Do not work directly on `main` or `vaxry` for feature implementation.

Example:

```sh
git fetch origin
git switch vaxry
git pull --ff-only origin vaxry
git switch -c descriptive-feature-name
```

If the local `vaxry` branch does not exist, create it to track `origin/vaxry` first. If a branch name is already in use, choose another descriptive name instead of resetting or overwriting a branch.

If Git reports a conflict during a pull, merge, rebase, or cherry-pick, stop all work immediately and inform the user which operation conflicted and which files are affected. Do not resolve the conflict, abort the operation, continue with other commands, or push changes. Leave the repository state for the user to review.

## Scope and task size

- Keep each task, branch, and pull request focused on one clear goal or a small set of closely related changes.
- Treat broad, open-ended requests such as “overhaul the renderer” as a request to plan the work, not as approval for a sweeping rewrite.
- Inspect the code, break broad work into small milestones, recommend a first milestone, and ask the user to choose or confirm the scope before editing.
- For requests that combine unrelated changes, identify the separate pieces and work on one coherent scope at a time. Do not add unrelated cleanup or features.

## Project conventions

- Use C++20 and follow the repository's `.clang-format` settings.
- Keep renderer code in the existing `src/core/`, `src/render/`, `src/platform/`, and `src/md/` areas where appropriate. Use the existing `sr` namespace and its nested namespaces.
- The app target and binary are named `software-renderer`. Renaming them to `simulus` changes the CMake `project()` and `add_executable()` names, the SDL window title, the usage strings, and the build commands in `README.md`, `CONTRIBUTION.md`, and this file in the same change.
- Prefer clear ownership and cleanup of resources, especially for platform resources such as SDL objects.
- Do not commit generated build output or rendered images, including the `build/` directory, `.ppm` files, and `.png` screenshots, unless the task explicitly requires a checked-in artifact.

## Contribution

From the repository root, use this sequence to configure, build, test, and launch the app:

```sh
cmake --preset default
cmake --build --preset default --parallel 2
ctest --preset default
./build/software-renderer
```

- Configure with the shared default Release preset, which writes build files to `build/`.
- Build the app and test targets. CMake uses incremental builds and recompiles only affected targets.
- Run tests after building; CTest runs the existing test executables and does not compile them.
- Launch the app after the build. Use `./build/software-renderer --help` to see its options.

## Implementing and checking changes

1. Make the requested code changes on the task branch.
2. Add or update tests for the behavior changed. Keep tests focused on observable behavior and edge cases.
3. Update `README.md` when the change affects project behavior, build steps, command-line options, dependencies, architecture, or planned usage.
4. Update other relevant project material when needed, such as CMake configuration, comments, examples, or this workflow document. Keep documentation consistent with the code.
5. Review the final diff for accidental files, formatting issues, and unrelated changes. Run the relevant build and tests when authorized and practical; report anything not run or any failures clearly.
6. Commit the completed task on its feature branch with a concise, descriptive commit message.

Use the Contribution commands above for the standard build and test checks.

### Roadmap progress

`ROADMAP.md` lists every planned task and is the project roadmap. Track progress on it as part of the task that finishes a step:

- When a task completes a roadmap step, mark that step with a `✓` right after its number in `ROADMAP.md`, for example `2. ✓ Add a triangle rasterizer...`.
- Make the change in the same branch and pull request as the work, and only after the step is actually done. Do not mark a step for partial work or work that is still failing.
- Do not renumber, reword, reorder, or remove roadmap steps when marking one. Leave steps that are not done unmarked.
- If a task finishes more than one step, mark each of them. If it finishes none, leave the list unchanged.
- Mention the marked step in the pull request summary.

### Commit message format

Use the Conventional Commits style:

```text
type(scope): short imperative summary
```

The scope is optional. Keep the summary concise, start it with a verb, and do not end it with a period. Use these types:

- `feat`: add user-facing functionality.
- `fix`: correct a bug.
- `docs`: change documentation.
- `style`: formatting-only changes that do not affect behavior.
- `refactor`: restructure code without changing behavior.
- `test`: add or change tests.
- `chore`: maintenance work that does not fit another type, such as repository setup.
- `build`: change build configuration or dependencies.
- `ci`: change continuous integration configuration.
- `perf`: improve performance.

Examples:

```text
feat(render): add triangle rasterization
fix(platform): handle SDL window creation failure
test: cover framebuffer bounds
docs: explain renderer command-line options
style: format math helpers
chore: add repository instructions
build: require SDL2 for window rendering
```

Use `!` after the type or scope for a breaking change, and explain the change in the commit body, for example `feat(render)!: replace framebuffer color format`.

## Integrating and requesting review

1. After the feature is complete, fetch from `origin`, switch to `vaxry`, and update it with `git pull --ff-only origin vaxry` before merging the task branch into `vaxry`.
2. If the update or merge reports a conflict, stop immediately and follow the conflict rule above. Do not continue to push or create/update a pull request until the user resolves it.
3. Push all local branches to `origin` with `git push --all origin` when pushing changes. Never force-push; if a branch push is rejected because it is not a fast-forward, stop and report it rather than overwriting remote work.
4. Use GitHub CLI (`gh`) to create or update a pull request with base `main` and head `vaxry`. Give it a clear title and a body that summarizes what changed, lists the build and tests run with their results, and mentions any known gaps or checks that could not be run.
5. Leave the `vaxry` → `main` pull request open for other people to review. Do not merge it, close it, or enable auto-merge unless the user explicitly asks after review.
6. Report the pull request link and its review status. Do not claim that it is merged while it remains open.

### Pull request title and description

- Use a short title that states the outcome of the change. A Conventional Commit prefix is welcome when it reads clearly, for example `feat(render): add triangle rasterization`.
- In the description, explain the reason for the change and summarize its user-visible or architectural effects. Keep implementation detail to what reviewers need to understand the change.
- List the build and tests actually run, with their results. Clearly say when checks were not run; never imply a check passed if it was skipped.
- Call out breaking changes, compatibility concerns, and known limitations when relevant. Include screenshots or rendered examples only when they help reviewers assess a visual change.
- Keep the description current as the branch changes, and link a related issue or discussion when one exists.

Use this compact body structure when useful:

```markdown
## Summary
- What changed and why

## Validation
- Checks run and results, or checks not run

## Notes
- Breaking changes, limitations, or visual evidence when relevant
```

Never force-push, reset a branch, discard user changes, or bypass repository review requirements as part of this workflow.
