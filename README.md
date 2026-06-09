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
compare workflows. Some compare/diff paths use TortoiseGit when it is installed.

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
register.cmd
```

Remove it:

```bat
unregister.cmd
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
```

## Contributing

Bug reports are welcome.

