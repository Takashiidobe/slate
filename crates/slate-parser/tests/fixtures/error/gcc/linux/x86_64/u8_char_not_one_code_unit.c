// SLATE-FILECHECK-ARGS -std=c23
// SLATE-FILECHECK-ERROR PARSE

// gcc keeps the last unit of u'', U'' and L'' constants but rejects u8'' ones.
int not_encodable = u8'\u00e9';
int multi = u8'ab';

// SLATE-FILECHECK-BEGIN PARSE
// PARSE: Error:   × semantic analysis failed
// PARSE: Error:
// PARSE:   × Unicode character literals may not contain multiple characters
// PARSE:    ╭─[tests/fixtures/error/gcc/linux/x86_64/u8_char_not_one_code_unit.c:4:13]
// PARSE:  3 │ int not_encodable = u8'\u00e9';
// PARSE:  4 │ int multi = u8'ab';
// PARSE:    ·             ──────
// PARSE:  5 │
// PARSE:    ╰────
// SLATE-FILECHECK-END PARSE
