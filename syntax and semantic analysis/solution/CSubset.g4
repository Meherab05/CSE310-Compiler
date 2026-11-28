grammar CSubset;
import Lexer;

start : program ;

program
    : program unit #program1
    | unit #program2
    ;

unit
    : var_declaration #unit1
    | func_declaration #unit2
    | func_definition #unit3
    ;

func_declaration
    : type_specifier ID LPAREN parameter_list RPAREN SEMICOLON #func_declaration1
    | type_specifier ID LPAREN RPAREN SEMICOLON #func_declaration2
    ;

func_definition
    : type_specifier ID LPAREN parameter_list RPAREN compound_statement #func_definition1
    | type_specifier ID LPAREN RPAREN compound_statement #func_definition2
    ;

parameter_list
    : parameter_list COMMA type_specifier ID #parameter_list1
    | parameter_list COMMA type_specifier #parameter_list2
    | type_specifier ID #parameter_list3
    | type_specifier #parameter_list4
    | parameter_list COMMA type_specifier? id=ID? op=(ADDOP | MULOP | RELOP | LOGICOP | ASSIGNOP | INCOP | DECOP | NOT) ID? #parameter_list5
    | type_specifier? id=ID? op=(ADDOP | MULOP | RELOP | LOGICOP | ASSIGNOP | INCOP | DECOP | NOT) ID? #parameter_list6
    ;

compound_statement
    : LCURL statements RCURL #compound_statement1
    | LCURL RCURL #compound_statement2
    ;

var_declaration
    : type_specifier declaration_list SEMICOLON
    ;

type_specifier
    : INT #type_specifier1
    | FLOAT #type_specifier2
    | VOID #type_specifier3
    ;

declaration_list
    : declaration_list COMMA ID #declaration_list1
    | declaration_list COMMA ID LTHIRD CONST_INT RTHIRD #declaration_list2
    | ID #declaration_list3
    | ID LTHIRD CONST_INT RTHIRD #declaration_list4
    | declaration_list COMMA id1=ID? op=(ADDOP | MULOP | RELOP | LOGICOP | ASSIGNOP) id2=ID? #declaration_list5
    | id1=ID? op=(ADDOP | MULOP | RELOP | LOGICOP | ASSIGNOP) id2=ID? #declaration_list6
    ;

statements
    : statement #statements1
    | statements statement #statements2
    ;

statement
    : var_declaration #statement1
    | expression_statement #statement2
    | compound_statement #statement3
    | FOR LPAREN expression_statement expression_statement expression RPAREN statement #statement4
    | IF LPAREN expression RPAREN statement ELSE statement #statement6
    | IF LPAREN expression RPAREN statement #statement5
    | WHILE LPAREN expression RPAREN statement #statement7
    | PRINTLN LPAREN ID RPAREN SEMICOLON #statement8
    | RETURN expression SEMICOLON #statement9
    ;

expression_statement
    : SEMICOLON #expression_statement1
    | expression SEMICOLON #expression_statement2
    | expression #expression_statement3
    ;

variable
    : ID #variable1
    | ID LTHIRD expression RTHIRD #variable2
    ;

expression
    : logic_expression #expression1
    | variable ASSIGNOP logic_expression #expression2
    ;

logic_expression
    : rel_expression #logic_expression1
    | rel_expression LOGICOP rel_expression #logic_expression2
    ;

rel_expression
    : simple_expression #rel_expression1
    | simple_expression RELOP simple_expression #rel_expression2
    ;

simple_expression
    : term #simple_expression1
    | simple_expression ADDOP term #simple_expression2
    | simple_expression op=(ADDOP | MULOP | RELOP | LOGICOP) ASSIGNOP #simple_expression3
    ;

term
    : unary_expression #term1
    | term MULOP unary_expression #term2
    ;

unary_expression
    : ADDOP unary_expression #unary_expression1
    | NOT unary_expression #unary_expression2
    | factor #unary_expression3
    ;

factor
    : variable #factor1
    | ID LPAREN argument_list RPAREN #factor2
    | LPAREN expression RPAREN #factor3
    | CONST_INT #factor4
    | CONST_FLOAT #factor5
    | variable INCOP #factor6
    | variable DECOP #factor7
    ;

argument_list
    : arguments #argument_list1
    | #argument_list2
    ;

arguments
    : arguments COMMA logic_expression #arguments1
    | logic_expression #arguments2
    ;
