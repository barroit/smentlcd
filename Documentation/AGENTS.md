# Documentation Guidelines

## Scope and Boundaries

- Edit existing files in place; preserve section hierarchy, title casing, definition lists, examples, and cross-references. Modify only where code has diverged, and add subsections only for new functionality.
- Before editing, inspect `Documentation/index.rst` and sibling files in the same directory to establish document boundaries.
- Enforce single-source-of-truth scope:
  - Keep references to topics owned by another document high-level; reference the owning document by path (for `automarkup`) or `:ref:` for section anchors.
  - Keep per-symbol API details in C doc comments; don't duplicate parameter or return-value docs in `.rst` prose.
- Keep daemon, controller, protocol, and user docs Linux-only; cover non-Linux branches (e.g., Darwin/macOS) only in general-purpose docs (`build-system/`, `core-api/`) where the code actually handles them.
- Match the document's abstraction level: omit internal plumbing (guard/dispatch variables, scratch/state files) unless it forms an explicit cross-stage interface.
- Keep abstract examples as-is instead of hardcoding current repository values.
- If a design decision, behavior, or rationale isn't clear from the code, stop and ask instead of guessing.

## Writing Style

- Write prose in a plain, dry, declarative style like Linux `Documentation/kbuild/`. State mechanics directly; avoid imperative instructions, rhetorical emphasis, and filler.
- Keep sentences short and scannable: don't stack qualifiers before a noun or pack multiple conditions into one clause. Split dense phrasing across separate sentences.
- Use parallel grammar across sibling list and definition-list entries.
- End lead-in sentences for lists and code blocks with a colon (`:`).
- Refer to external commands in manpage notation (`gmake(1)`), never literal markup.
- Use uppercase for macro, environment, and Makefile placeholders (`NAME=y`); lowercase for mathematical or descriptive ones (`major * 1000 + minor`).
- Hard-wrap prose at 80 columns; break lines only when exceeding 80 columns.
- Always use contractions (e.g., don't, that's, isn't).

## RST Formatting

- Keep markup minimal. Leave file paths, C symbols (`func()`, `struct foo`), and manpage references as plain text for Sphinx `automarkup`. Use ``literal`` only for command invocations (``make bootstrap``), flags, targets, and ambiguous literal values.
- No `**bold**` in prose; avoid gratuitous `.. note::`, `.. tip::`, or `.. important::` directives.
- Preserve tab indentation in definition lists and code blocks.
- Match RST heading underline lengths to titles: overline/underline `=` for document title, `=` for chapters, `-` for sections, `~` for subsections.

## Header Doc Comments

- Use `/** ... */` doc comments; separate blocks from preceding declarations with a blank line.
- Use standard headers: `func() - brief` for functions, `macro NAME - brief` for macros, `struct|union|enum|typedef name - brief` for types, and `DOC: title` for overview blocks.
- Use imperative verb phrases for function and macro brief lines (`Mark a function...`), noun phrases for types (`Exit routine type.`), and declarative prose for the body.
- Use doc-comment inline markup, not RST literals: `@arg` for parameters, `%CONST` for constants, `&struct name` for types, `func()` for functions.
- Document every parameter with `@name:`, every non-void function return value with `Return:`, and expression-like macros with `Return:` only when the evaluated result is not obvious from the brief line. Add `Context:` only when locking, sleep, or thread-safety constraints apply.
- Omit the detailed body when the brief line and `@arg:`/`Return:` already cover the behavior; never restate the brief line.
