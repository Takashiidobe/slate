int value;

// SLATE-FILECHECK-ARGS -finput-charset=klingon
// SLATE-FILECHECK-ERROR PARSE

// SLATE-FILECHECK-BEGIN PARSE
// PARSE: Error:   × invalid compiler argument `-finput-charset=klingon`: character set
// SLATE-FILECHECK-END PARSE
