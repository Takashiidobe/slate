int f(void) { goto label; while (({ label: 0; })) {} return 0; }

// LIFT: // @f: not lifted: label inside loop evaluation
