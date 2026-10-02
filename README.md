# gitPrime: Fast Windows Explorer Git GUI

[Download the Windows zip](https://github.com/LukeSchoen/gitPrime/archive/refs/heads/main.zip)

gitPrime is a small native Windows Git helper that lives in the Explorer right
click menu.

It is for people who like TortoiseGit style access from Explorer, but want the
heavy paths to stay fast: big commits, first commits, and logs that include
very large file changes.

![gitPrime screenshot](media/screenshot.PNG)

## The Short Version

Right click a folder and open the `gitPrime` menu.

In a Git repo you get:

- `Commit`
- `Show Log`
- `About`

Outside a Git repo you get:

- `Clone...`
- `Create Repo`
- `About`

The app also has command support for push, pull, switch, reset, rebase, and
compare workflows. Compare/diff now uses gitPrime's own viewer instead of
TortoiseGitMerge.

## Compare

Right-click a changed file in the commit window or a commit in the log window
and choose `Compare with Working Tree` to open gitPrime's compare window.

The viewer is side-by-side, with line numbers and the app's own night colour
scheme. It supports:

- `Ignore whitespace` and `Ignore all ws` toggles that hide whitespace-only
  changes
- `Ignore case`
- `Show whitespace` to reveal spaces and tabs
- `Word wrap` and a `Unified` single-pane mode
- Previous/Next difference navigation with a difference counter
- Reliability: `Reload` (F5), a draggable repository file list, and a simple
  binary/oversized-file notice instead of a bogus text diff

The same engine is available from the command line:

```bat
gitPrime.exe diff <left-file> <right-file> [left-title] [right-title]
gitPrime.exe diffreport <left-file> <right-file> [ignore-ws|ignore-all-ws]
```

`diffreport` prints an `anchors=/changeRows=/lines=` summary without opening a
window, which is handy for scripts and tests.

## Source Layout

`src/main.c` is the module map; the code lives in sections:

```text
src/shared/    theme, fonts, controls, process helpers, explorer interop
src/commit/    commit window (records, view, staging, execution, menus)
src/log/       show-log window (model, graph render, changes pane, menu)
src/clone/     clone window
src/compare/   compare/diff viewer and repository compare
src/install/   shell menu registration
src/tests/     built-in smoke tests
src/bench/     benchmark entry points
src/app/       window loop, window launch helpers, command dispatch, entry
```

The modules are compiled as one ordered unity build so the shared `static`
helpers keep working exactly as they did in the old single file.

## Why gitPrime Exists

TortoiseGit is useful, but some workflows get painful when the repo is big.

The main cases gitPrime cares about are:

- opening a commit window without waiting forever for a huge working tree
- doing a first commit quickly when the whole project is untracked
- showing logs for commits that changed thousands of files
- showing the file list instead of giving up with a "too many changes" style
  message

gitPrime tries to keep the normal Explorer workflow, but takes a more direct
path through Git for the slow parts.

For example, the commit path lists untracked files, hashes objects, feeds the
index with `update-index --index-info`, then creates the commit with calls to:
`write-tree`, `commit-tree`, and `update-ref`.

## Built With cPrime

This repo is built with the bundled `cpc.exe`.

cPrime is my fast C compiler project. gitPrime follows the same spirit: native,
small, direct, no big framework install, no giant runtime just to call a Git
command.

## Build

Install Git for Windows.

Then build:

```bat
build.cmd
```

This builds:

- `gitPrime.exe`
- `gitPrimeShell.dll`

## Install The Explorer Menu

Register the shell menu:

```bat
Install.cmd
```

Remove it:

```bat
Uninstall.cmd
```

Check what Explorer will actually show:

```bat
dump_context_menu.cmd
dump_context_menu.cmd C:\path\to\folder
```

If it shows `gitPrime`, Explorer will show it aswell.

## Local Benchmark Notes (comaring to tortuise git)

Commit:
45 seconds for a big init -> down to just 800ms in gitPrime

Showlog:
4 seconds opening on a commit which touched thousands of files -> Near Instant In gitPrime (~50ms)

## Commands

```text
gitPrime.exe /register
gitPrime.exe /unregister
gitPrime.exe about
gitPrime.exe clone <path>
gitPrime.exe createrepo <path>
gitPrime.exe showlog <path>
gitPrime.exe commit <path>
gitPrime.exe push <path>
gitPrime.exe pull <path>
gitPrime.exe switch <path>
gitPrime.exe reset <path>
gitPrime.exe rebase <path>
gitPrime.exe compareworktree <path>
gitPrime.exe diff <left-file> <right-file> [left-title] [right-title]
gitPrime.exe diffreport <left-file> <right-file> [ignore-ws|ignore-all-ws]
gitPrime.exe benchstatus <path>
gitPrime.exe benchlog <path> [commit-count]
```

## Smoke Test

```bat
gitPrime.exe /test
```

The built-in smoke test exits with a non-zero code and prints the failing
assertion message to stdout (and to the debug output channel) when a regression
test fails.

## Benchmark Harness

`tools\bench_gitprime.ps1` builds synthetic repositories for the slow paths
gitPrime cares about and compares two builds of the app:

- a baseline build (`-DGITPRIME_BASELINE_DIFFSTATS`) that keeps the original
  per-file `git diff --numstat` behaviour
- the current build, which batches those calls into one
  `git diff --numstat` and one `git diff --numstat --cached` run

```bat
powershell -NoProfile -ExecutionPolicy Bypass -File tools\bench_gitprime.ps1 -BuildBaseline
```

The scenarios cover mass working-tree deletions, mass `git rm` removals, mixed
staged/unstaged/untracked changes, untracked first commits, staged renames plus
space and unicode quoted paths, binary changes and large log commits, at small,
medium and large repository sizes. For every scenario the harness requires the
printed rows (path, status code, added lines, removed lines, binary flag) to be
identical, then reports wall-clock time and git child-process counts.

Useful switches: `-SkipLarge` for a quick pass, `-KeepRepos` to keep the
generated repositories, `-OutDir <dir>` to write the raw dumps elsewhere.

## Contributing

Bug reports are welcome.
