# Descent 3 community fork

This guide applies to [ixylon88/Descent3](https://github.com/ixylon88/Descent3).
[DescentDevelopers/Descent3](https://github.com/DescentDevelopers/Descent3) is upstream.

## Scope

Modernize the engine and its development tools while preserving the original
Descent 3 experience. Improve reliability, performance, platform support,
localization and test coverage. Limit gameplay changes to bug fixes. Leave
game balance, mission design, progression rules and content intact unless
a reproducible defect requires a correction.

When the intended behavior is unclear, compare it with the original game,
upstream or a known working version. Record the evidence before changing it.

## Branches and pull requests

| Branch | Purpose |
| --- | --- |
| `main` | Exact mirror of upstream `main`. Keep fork-specific files, including this guide, on `dev`. |
| `dev` | Integrate reviewed changes and upstream updates for the community build. |
| `fix/*` | Isolate one reproducible defect and its regression tests. |
| `feature/*` | Isolate one technical improvement and its tests. |
| `release/*` | Stabilize a tested snapshot of `dev` for an independent release. |

- Before syncing, compare both heads. Fast-forward `main` only when it has
  no unique commits. If histories diverge, report the fork-only commits.
  Never force-push or delete a branch to synchronize it.
- Bring upstream updates into `dev` through a pull request. Check which
  local fixes upstream has already adopted and avoid applying them twice.
- For a change suitable for upstream, start from current `main` when possible.
  For work that depends on fork changes, start from `dev`. Target the fork's
  `dev` for integration and check the destination repository before opening a PR.
- Offer self-contained changes back to upstream. Exclude fork-specific
  documentation, packaging and unrelated commits. Prefer small PRs, but keep
  changes together when splitting them would break a build or a test.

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

Reproduce the defect, add a focused regression test where practical, and
check both the corrected case and the behavior that should stay unchanged.
For example, verify that failing a mission leaves the next level locked and
that completing it unlocks the next level.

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
