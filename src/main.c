/* gitPrime - application entry point and module map.
 *
 * gitPrime is compiled as an ordered unity build: every module listed below is
 * textually included, in the same order the code had in the original
 * monolithic main.c, so all modules share a single translation unit and the
 * static linkage they were written against.
 *
 * Sources are grouped by section under src/:
 *
 *   shared/   theme, fonts, controls, process helpers, explorer interop
 *   commit/   commit window (records, view, staging, execution, context menu)
 *   log/      show-log window (model, graph render, changes pane, menu)
 *   clone/    clone window
 *   compare/  diff/compare tooling
 *   install/  shell menu registration
 *   tests/    built-in smoke tests
 *   bench/    benchmark entry points
 *   app/      window loop, window launch helpers, command dispatch, entry point
 */

#include "shared/prelude.c"
#include "shared/tool_paths.c"
#include "shared/declarations.c"
#include "shared/menu_resources.c"
#include "shared/util.c"
#include "shared/night_controls.c"
#include "commit/changes_header.c"
#include "commit/changes_view.c"
#include "shared/controls.c"
#include "shared/progress.c"
#include "commit/commit_rows.c"
#include "shared/theme_dark.c"
#include "commit/message_default.c"
#include "shared/process.c"
#include "compare/tortoise.c"
#include "compare/file.c"
#include "commit/message_edit.c"
#include "tests/smoke.c"
#include "install/shell.c"
#include "clone/model.c"
#include "log/model.c"
#include "log/render.c"
#include "log/changes.c"
#include "log/window.c"
#include "compare/repo.c"
#include "log/context_menu.c"
#include "clone/window.c"
#include "commit/status.c"
#include "commit/collect.c"
#include "commit/stage.c"
#include "commit/execute.c"
#include "commit/actions.c"
#include "commit/context_menu.c"
#include "commit/window.c"
#include "compare/viewer.c"
#include "app/window_loop.c"
#include "app/window_show.c"
#include "app/commands.c"
#include "shared/explorer.c"
#include "bench/bench.c"
#include "app/entry.c"
