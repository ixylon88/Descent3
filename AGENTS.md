# Descent 3 community fork

This guide applies to
[ixylon88/Descent3-Revival](https://github.com/ixylon88/Descent3-Revival).
[DescentDevelopers/Descent3](https://github.com/DescentDevelopers/Descent3) is upstream.

## Scope

Modernize the engine and its development tools while preserving the original
Descent 3 experience. Improve reliability, performance, platform support,
localization and test coverage. Limit gameplay changes to bug fixes. Leave
game balance, mission design, progression rules and content intact unless
a reproducible defect requires a correction.

When the intended behavior is unclear, compare it with the original game,
upstream or a known working version. Record the evidence before changing it.

## Modernizing shared code

- Keep each PR small and focused on one change. Include the tests needed to
  verify it. Split unrelated cleanup into a separate PR and keep each step
  buildable and testable.
- Keep it simple (KISS). Prefer the smallest clear implementation. A direct
  fix in an existing function is fine when it keeps the change local.
- Avoid duplicating rules (DRY). When several callers need the same behavior,
  give it one implementation and test that implementation directly. For
  example, weapon grants and ammo packs can share the calculation for how
  many rounds fit. The callers decide when to select a weapon or show a message.
- Don't reinvent the wheel. For common tasks, prefer proven, widely used
  implementations. Start with the C++ standard library and the project's
  existing dependencies. For example, check whether a standard container
  supports the operations we need before writing a linked list by hand.
  Choose a maintained implementation that works on our supported platforms
  and has no known serious issues affecting our use case. If we need custom
  code, explain in the PR which requirement existing solutions cannot meet
  and test that requirement.
- When a change needs substantial new logic, put it in a focused source file
  or header with a narrow interface. Where practical, integrate it into
  upstream files with a single call. Keep surrounding code and formatting
  intact so future upstream changes are easier to merge.
- Keep fork-specific behavior easy to identify and review independently.
  During a sync, check both the upstream behavior and our local changes,
  even when Git reports a clean merge. If compatibility requires a trade-off,
  explain the affected behavior and the options in the PR.

## Branches and pull requests

| Branch | Purpose |
| --- | --- |
| `main` | Exact mirror of upstream `main`. Keep fork-specific files, including this guide, on `experimental`. |
| `experimental` | Integrate reviewed changes and upstream updates for the community build. |
| `dev` | Previous community build, retained for reference. |
| `fix/*` | Isolate one reproducible defect and its regression tests. |
| `feature/*` | Isolate one technical improvement and its tests. |
| `release/*` | Stabilize a tested snapshot of `experimental` for an independent release. |

- Before syncing, compare both heads. Fast-forward `main` only when it has
  no unique commits. If histories diverge, report the fork-only commits.
  Never force-push or delete a branch to synchronize it.
- Bring upstream updates into `experimental` through a pull request. Check which
  local fixes upstream has already adopted and avoid applying them twice.
- For a change suitable for upstream, start from current `main` when possible.
  Start fork-specific work from `experimental` and target that branch for
  integration. Check the destination repository before opening a PR.
- Offer self-contained changes back to upstream. Exclude fork-specific
  documentation, packaging and unrelated commits.

## Crediting work from other projects

- For code, tests, bug reports and ideas used from another project, credit the
  original authors by their public names or handles. Name the source project
  and link each original commit using its full SHA in both the commit message
  and the PR description. Trace each change through earlier forks and file
  moves to find its original author and commit.
- Explain what was cherry-picked, adapted or independently implemented. Name
  the contribution that inspired the work and describe local changes and tests.
  If an idea only appears in an issue or discussion, credit its author and link
  the exact post. Never guess an author or commit.
- Preserve authorship, co-author credits and required notices. Use
  `git cherry-pick -x` for direct picks and keep the original credits and links
  through rebases and squash merges. Check file-level licenses and third-party
  terms before reusing code or assets.

See [Descent 3 forks and ports](forks/Descent3-Forks.md) and the
[German edition](forks/Descent3-Forks.de.md) for examples and pinned source
references. Include the credit with each change even when the project already
appears in that list.

## Compatibility

- Preserve pilot profiles, savegames, mission and mod formats, scripting
  interfaces, and multiplayer compatibility with upstream.
- Before changing OSIRIS or network DLL interfaces, check whether existing
  modules still load. Document any required rebuilds and compatibility limits.
- Keep shared code portable across Windows, Linux and macOS. Isolate
  platform-specific behavior and follow the surrounding code style.
- For localization, preserve English fallback and the original five languages
  (English, French, German, Italian and Spanish). Keep language selection
  separate from text loading so upstream can adopt either change independently.
  Test missing translations and supplementary `i.str` tables. Preserve the
  identifiers that mission scripts use to find objectives.

## Verification

Reproduce each defect before fixing it. Include a focused regression test
that fails before the fix and passes afterward. Check a control case that
should stay unchanged. For example, verify that failing a mission leaves the
next level locked and that completing it unlocks the next level.

If a test requires the running game or retail data, document the starting
state, steps and expected result in the PR so another player can repeat it.

Follow [BUILD.md](BUILD.md) and the repository's CMake presets. From a configured
Windows x64 developer shell, run these commands at the repository root.

```powershell
cmake --preset win -DBUILD_TESTING=ON
cmake --build --preset win --config Debug
ctest --preset win -C Debug
```

- Use D3Trainer to prepare repeatable scenarios on copies of saves. Reproduce
  the relevant action in the game and record any modified starting conditions.
  Check Retribution and Mercenary when a shared change affects both campaigns.
- Keep retail assets, personal profiles and saves out of commits and build
  artifacts. Prefer synthetic fixtures or data already distributed with the engine.
- In PRs, describe the observed behavior, expected result, change and tests.
  Distinguish automated checks from manual playtests. State what remains untested.

## Releases

Publish tested snapshots as unofficial community builds on our own schedule.
Record the upstream commit, included fixes and known compatibility limits.
Ship the engine with its license and third-party notices, and provide the
matching source and build scripts alongside the binaries. Players supply
their own game data. Check redistribution rights before including translations
or other resources extracted from a retail installation.
