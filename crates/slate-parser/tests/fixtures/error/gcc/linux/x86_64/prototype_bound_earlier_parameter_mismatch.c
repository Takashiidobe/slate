// SLATE-FILECHECK-ERROR PARSE
// SLATE-FILECHECK-ARGS -std=gnu2y

void by_count(char (*a)[3][5], int (*x)[_Countof(*a)]);

void call(void) {
  char c35[3][5];
  int i5[5];
  by_count(&c35, &i5);
}

// SLATE-FILECHECK-BEGIN PARSE
// PARSE: Error:   × semantic analysis failed
// PARSE: Error: -Wincompatible-pointer-types
// PARSE:   × incompatible pointer types
// PARSE:    ╭─[tests/fixtures/error/gcc/linux/x86_64/prototype_bound_earlier_parameter_mismatch.c:7:18]
// PARSE:  6 │   int i5[5];
// PARSE:  7 │   by_count(&c35, &i5);
// PARSE:    ·                  ───
// PARSE:  8 │ }
// PARSE:    ╰────
// SLATE-FILECHECK-END PARSE
