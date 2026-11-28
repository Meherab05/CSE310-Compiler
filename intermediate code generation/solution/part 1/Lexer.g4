lexer grammar Lexer;

// ------------------------------
// 1) Comments (skipped + logged)
// ------------------------------

// Single-line comments: '//' then anything except newline
LINE_COMMENT
    : '//' ~[\r\n]* -> channel(HIDDEN)
    ;

// Multi-line comments
BLOCK_COMMENT
  : '/*' ( . | '\r' | '\n' )*? '*/' 
    -> channel(HIDDEN)
  ;


// ------------------------------
// 2) String literals (skipped + logged)
// ------------------------------

// A basic string rule with escape support
STRING
    : '"' ( '\\' . | ~["\\\r\n] )* '"' -> channel(HIDDEN)
    ;

// ------------------------------
// 3) Whitespace & Newlines (hidden channel)
// ------------------------------

WS      : [ \t\f\r\n]+ -> channel(HIDDEN) ;

// ------------------------------
// 4) Keywords & Symbols
// ------------------------------

IF       : 'if';
ELSE     : 'else';
FOR      : 'for';
WHILE    : 'while';
PRINTLN  : 'println' | 'printf';
RETURN   : 'return';
INT      : 'int';
FLOAT    : 'float';
VOID     : 'void';

LPAREN   : '(';
RPAREN   : ')';
LCURL    : '{';
RCURL    : '}';
LTHIRD   : '[';
RTHIRD   : ']';
SEMICOLON: ';';
COMMA    : ',';


ADDOP    : [+\-];
MULOP    : [*/%];
INCOP    : '++';
DECOP    : '--';
NOT      : '!';
RELOP    : '<=' | '==' | '>=' | '>' | '<' | '!=';
LOGICOP  : '&&' | '||';
ASSIGNOP : '=';

// ------------------------------
// 5) Identifiers & Numbers
// ------------------------------

ID         : [A-Za-z_] [A-Za-z0-9_]*;
CONST_INT  : [0-9]+;
CONST_FLOAT
    : [0-9]+ ('.' [0-9]*)? ([Ee][+\-]? [0-9]+)?
    | '.' [0-9]+
    | [0-9]+ '.'
    ;
