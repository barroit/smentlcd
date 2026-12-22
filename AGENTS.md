# General

- Target Linux, 64-bit CPUs, and GNU C17 only.
- Put platform-specific code under `systemd/`.
- Don't call `die*()` functions in daemon code.
- Don't add device-enabled checks when modifying `lib/device.c`.
- Don't nest function calls (including inside macros). Assign the result of the inner call to a variable before passing it to another call.
- Declare one variable per line (don't write `int a, b;`).
- Use `uint64_t` for all flags.
- Don't add `break;` at the end of the last branch of a `switch` statement.
- Don't compile any program or documentation.
- Don't stage or unstage changes in the Git index.

# Code Changes

Make the smallest possible change to the existing code:

- Modify only the code necessary to fulfill the request.
- Preserve the existing structure and control flow as much as possible.
- Prefer simple, direct conditions over refactoring or alternative algorithms.
- Avoid clever idioms, tricks, or workarounds when a straightforward change is sufficient.
- Don't introduce additional loops, comprehensions, data structures, or helper functions unless strictly necessary.

# Commit Messages

- Identify the primary purpose of the entire changes before committing.
- Write a commit subject only. Don't include a body.
- Follow the commit subject style used in this repository's history.
- Don't use contractions or articles in commit subjects.
- Don't join separate changes with "and" or "or" in commit subjects.
- Don't invent subject prefixes; reuse ones from git log or omit.

# Python

- Use single quotes for string literals.
- Use double quotes for f-strings.
- Use `from X import Y, Z, ...` instead of `import X`.
- Don't use `with` statements.
- Don't use `pathlib.Path`.
- Don't use `os.path.join`. Format paths with f-strings.
- Don't close any file streams.
- Don't pass `exist_ok=True` to `os.makedirs`.
- Declare variables at the beginning of their enclosing block (script, function, loop, or conditional branch).
