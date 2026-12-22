# Unit Test Guidelines

## Test Points

- Use one `TEST_DEFINE_POINT` per distinct behavior (e.g., chopping zero bytes, part of a buffer, or the full buffer).
- Group inputs or loop iterations that test the same behavior in one case (e.g., looping over a byte range for `uc_ismb1()` or checking several malformed strings for `strtox_ull()`).
- Don't add a `TEST_DEFINE_POINT` just for setup or cleanup; put it inside the case or in `test_init()` and `test_exit()`.
- Keep each `TEST_DEFINE_POINT` self-contained; don't depend on state from other cases.
- Test realistic edge cases and documented error paths; don't test API contract violations or undefined behavior (e.g., passing `NULL` to non-null parameters or `len > sb->len` to `sb_chop()`).

## TAP Metadata

- Set `tap->description` before the first `ASSERT_*`.
- Write `tap->description` as a short, single-line declarative statement, without `#`, trailing periods, or pass/fail wording (e.g., `sb_chop leaves buffer unchanged on zero length`, `sb_chop clears buffer at full length`).
- Use plain wording and the API's own terms in `tap->description`; avoid stiff or invented phrasing (e.g., `maxima`/`minima`, `lead pattern`, or `prefix`/`suffix` for `strbuf`).
- Don't print to `stdout` directly; use `tap->comment` only for details `ASSERT_*` doesn't already print.
- Set `tap->directive.type` to `TAP_SKIP` with a `tap->directive.reason` when skipping; don't use `TAP_TODO` unless requested.
- Use `tap->bailout` only for unrecoverable failures that should abort the test program.

## Test Code

- Use `BUF_SIZE` for local storage buffers instead of arbitrary sizes, unless testing a specific capacity boundary.
- Use `attr_cleanup()` for local resource cleanup wherever possible (e.g., `attr_cleanup(sb_destroy)`).
