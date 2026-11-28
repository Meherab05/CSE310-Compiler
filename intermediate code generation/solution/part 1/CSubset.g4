grammar CSubset;
import Lexer;

start : program ;

program
    : program unit #program1
    | unit #program2
    ;

unit
    : var_declaration #unit1
    | func_definition #unit3
    ;

func_definition
    : type_specifier ID LPAREN RPAREN compound_statement #func_definition2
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
    | VOID #type_specifier2
    ;

declaration_list
    : declaration_list COMMA ID #declaration_list1
     | ID #declaration_list3
       ;

statements
    : statement #statements1
    | statements statement #statements2
    ;

statement
    : var_declaration #statement1
    | expression_statement #statement2
    | compound_statement #statement3
   | PRINTLN LPAREN ID RPAREN SEMICOLON #statement8
    | RETURN expression SEMICOLON #statement9
    ;

expression_statement
    : SEMICOLON #expression_statement1
    | expression SEMICOLON #expression_statement2
    ;

variable
    : ID #variable1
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
    | LPAREN expression RPAREN #factor3
    | CONST_INT #factor4
    | CONST_FLOAT #factor5
    | variable INCOP #factor6
    | variable DECOP #factor7
    ;

