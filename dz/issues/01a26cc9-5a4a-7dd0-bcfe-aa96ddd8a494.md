---
id: 01a26cc9-5a4a-7dd0-bcfe-aa96ddd8a494
title: "PP: give context to an error the lexer reports while re-lexing the
  result of ##"
type: feature
status: open
resolution: null
component: PP
assignee: null
created: 2026-12-13T00:24:24.906Z
creator: Tzvetan Mikov <tmikov@gmail.com>
---

When the preprocessor pastes two tokens it re-lexes the result, and an error the lexer reports there has no context: it is not followed by a note naming the macro whose ## produced the text. Report it with the same 'expanded from macro' notes as the other preprocessor errors.

Left out of the macro expansion diagnostics work on purpose; see "Non-goals" in doc/superpowers/specs/2026-12-12-macro-expansion-diagnostics-design.md.

## Log

- 2026-12-13T00:24:24.906Z  Tzvetan Mikov <tmikov@gmail.com>  created
