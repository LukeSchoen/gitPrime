# gitPrime Work Loop

Use this loop for any shell-menu change:

1. Read `tasks.txt` and confirm the requested Explorer menu behavior.
2. Inspect the current registration path and shell-extension code before changing anything.
3. Make the code change.
4. Rebuild with `build.cmd`.
5. Re-register with `register.cmd` or clear state first with `unregister.cmd` then `register.cmd`.
6. Dump the actual Explorer context menu with `dump_context_menu.cmd`.
7. Only report success after the dump output proves the requested menu entries are present or absent as required.

# Required End-of-Task Rebind

After code changes are complete, always run this sequence so the latest build is active in Explorer and the user can immediately verify results:

1. Unbind old registration with `unregister.cmd`.
2. Rebuild with `build.cmd`.
3. Rebind with `register.cmd`.
4. Verify with `dump_context_menu.cmd` (include target path when needed).

Do not stop after editing code. Do not report completion until the unbind/rebuild/rebind sequence has run and the dump output has been checked.

# Ground Truth

Do not guess based on registry writes, code inspection, or what Explorer "should" do. The source of truth is the output from `dump_context_menu.cmd`.

# Performance Integrity

When optimizing startup, refresh, or UI responsiveness, do not make the app faster by avoiding requested work, reducing the dataset, hiding entries, collapsing detailed results, or changing the user's visible behavior unless the user explicitly asks for that tradeoff. For example, the commit window must not replace a full untracked-file scan with top-folder-only results just to open faster. Optimize by doing the same work more efficiently, incrementally, asynchronously, lazily with equivalent final results, or with better caching/invalidation.

# Using the Dumper

From Explorer:

- Double-click `dump_context_menu.cmd` to dump the menu for the current working directory when launched from a terminal in this folder.
- Drag a folder onto `dump_context_menu.cmd`, or run it with a path argument, to inspect a specific target folder.

From a terminal:

```bat
dump_context_menu.cmd
dump_context_menu.cmd C:\path\to\folder
```

# Success Criteria

Before reporting a shell-menu task complete:

- Run the dumper against at least one Git repo folder and one non-repo folder when the task depends on repo state.
- Verify the printed menu tree contains `gitPrime` when expected.
- Verify the `gitPrime` submenu items match the task exactly.
- If `gitPrime` is missing entirely, treat that as a registration or COM-loading failure and keep debugging.
