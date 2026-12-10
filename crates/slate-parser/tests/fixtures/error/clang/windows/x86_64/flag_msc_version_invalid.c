int value;

// SLATE-FILECHECK-DEFINES BOTH
// SLATE-FILECHECK-ERROR BOTH
// SLATE-FILECHECK-PREFIX-ARGS BOTH -fmsc-version=1938 -fms-compatibility-version=19.20
// SLATE-FILECHECK-DEFINES MSC
// SLATE-FILECHECK-ERROR MSC
// SLATE-FILECHECK-PREFIX-ARGS MSC -fmsc-version=abc
// SLATE-FILECHECK-DEFINES COMPAT
// SLATE-FILECHECK-ERROR COMPAT
// SLATE-FILECHECK-PREFIX-ARGS COMPAT -fms-compatibility-version=x

// SLATE-FILECHECK-BEGIN BOTH
// BOTH: Error:   × invalid compiler argument `-fms-compatibility-version=19.20`: -fmsc-
// SLATE-FILECHECK-END BOTH
// SLATE-FILECHECK-BEGIN MSC
// MSC: Error:   × invalid compiler argument `-fmsc-version=abc`: invalid version
// SLATE-FILECHECK-END MSC
// SLATE-FILECHECK-BEGIN COMPAT
// COMPAT: Error:   × invalid compiler argument `-fms-compatibility-version=x`: invalid version
// SLATE-FILECHECK-END COMPAT
