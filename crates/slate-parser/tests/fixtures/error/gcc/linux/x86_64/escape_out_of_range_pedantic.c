// SLATE-FILECHECK-ARGS -std=c17 -pedantic-errors
// SLATE-FILECHECK-ERROR PARSE

// gcc's out-of-range escape warning is a pedwarn: -pedantic-errors rejects it.
int value = u'\x10ffff';

// SLATE-FILECHECK-BEGIN PARSE
// PARSE: Error:   × semantic analysis failed
// PARSE: Error: -Wescape-out-of-range
// PARSE:   × hex escape sequence out of range
// PARSE:    ╭─[tests/fixtures/error/gcc/linux/x86_64/escape_out_of_range_pedantic.c:3:13]
// PARSE:  2 │ // gcc's out-of-range escape warning is a pedwarn: -pedantic-errors rejects it.
// PARSE:  3 │ int value = u'\x10ffff';
// PARSE:    ·             ───────────
// PARSE:    ╰────
// SLATE-FILECHECK-END PARSE
