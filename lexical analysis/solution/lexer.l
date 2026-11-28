%{
    #include <stdio.h>
    #include <ctype.h>
    #include <iostream>
    #include <string>
    #include "SymbolTable.cpp"
    using namespace std;

    int line_count = 1;
    int error_count=0;

    FILE *tokenout;
    FILE *logout;
    SymbolTable *st;

    #define BUF_SIZE 8192
    char string_buf[BUF_SIZE];
    char raw_string_buf[BUF_SIZE];
    int string_ptr = 0;
    int raw_string_ptr = 0;
    int string_start_line = 1;

    char get_escape(char c) {
        switch(c) {
            case 'n': return '\n';
            case 't': return '\t';
            case '\\': return '\\';
            case '\'': return '\'';
            case 'a': return '\a';
            case 'f': return '\f';
            case 'r': return '\r';
            case 'b': return '\b';
            case 'v': return '\v';
            case '0': return '\0';
            case '"': return '"';
            default: return c;
        }
    }
%}

%option noyywrap noinput nounput

%x STR
%x Single_line_comment
%x Multi_line_comment

digits [0-9]

%%

"if"|"else"|"goto"|"for"|"while"|"long"|"do"|"break"|"short"|"int"|"char"|"static"|"float"|"double"|"unsigned"|"void"|"return"|"switch"|"case"|"default"|"continue" {
    char token[20];
    int i;
    for (i = 0; yytext[i] != '\0'; i++) {
        token[i] = toupper((unsigned char)yytext[i]);
    }
    token[i] = '\0';
    fprintf(tokenout, "<%s> ", token);
    fprintf(logout, "Line no %d: Token <%s> Lexeme %s found\n\n", line_count, token, yytext);
}

{digits}*\.{digits}+([eE][+-]?{digits}+)?   { 
    fprintf(tokenout, "<CONST_FLOAT, %s> ", yytext); 
    fprintf(logout, "Line no %d: Token <CONST_FLOAT> Lexeme %s found\n\n", line_count, yytext);
    fflush(logout);
    if(st->insert(yytext, "CONST_FLOAT", "")) st->print_all();
}
{digits}+[eE][+-]?{digits}+                 { 
    fprintf(tokenout, "<CONST_FLOAT, %s> ", yytext); 
    fprintf(logout, "Line no %d: Token <CONST_FLOAT> Lexeme %s found\n\n", line_count, yytext);
    fflush(logout);
    if(st->insert(yytext, "CONST_FLOAT", "")) st->print_all();
}

{digits}+                                   { 
    fprintf(tokenout, "<CONST_INT, %s> ", yytext); 
    fprintf(logout, "Line no %d: Token <CONST_INT> Lexeme %s found\n\n", line_count, yytext);
    fflush(logout);
    if(st->insert(yytext, "CONST_INT", "")) st->print_all();
}

"'\\n'"|"'\\t'"|"'\\\\'"|"'\\''"|"'\\a'"|"'\\f'"|"'\\r'"|"'\\b'"|"'\\v'"|"'\\0'" { 
    char c = get_escape(yytext[2]);
    fprintf(tokenout, "<CONST_CHAR, %c> ", c); 
    fprintf(logout, "Line no %d: Token <CONST_CHAR> Lexeme %s found --> <CONST_CHAR, %c>\n\n", line_count, yytext, c);
    fflush(logout);
    if(st->insert(yytext, "CONST_CHAR", "")) st->print_all();
}

'[^'\\\n]'            { 
    fprintf(tokenout, "<CONST_CHAR, %c> ", yytext[1]); 
    fprintf(logout, "Line no %d: Token <CONST_CHAR> Lexeme %s found --> <CONST_CHAR, %c>\n\n", line_count, yytext, yytext[1]);
    fflush(logout);
    if(st->insert(yytext, "CONST_CHAR", "")) st->print_all();
}
"+"|"-"             { fprintf(tokenout, "<ADDOP, %s> ", yytext); fprintf(logout, "Line no %d: Token <ADDOP> Lexeme %s found\n\n", line_count, yytext); }
"*"|"/"|"%"         { fprintf(tokenout, "<MULOP, %s> ", yytext); fprintf(logout, "Line no %d: Token <MULOP> Lexeme %s found\n\n", line_count, yytext); }
"++"|"--"           { fprintf(tokenout, "<INCOP, %s> ", yytext); fprintf(logout, "Line no %d: Token <INCOP> Lexeme %s found\n\n", line_count, yytext); }
"<"|"<="|">"|">="|"=="|"!=" { fprintf(tokenout, "<RELOP, %s> ", yytext); fprintf(logout, "Line no %d: Token <RELOP> Lexeme %s found\n\n", line_count, yytext); }
"="                 { fprintf(tokenout, "<ASSIGNOP, %s> ", yytext); fprintf(logout, "Line no %d: Token <ASSIGNOP> Lexeme %s found\n\n", line_count, yytext); }
"&&"|"||"           { fprintf(tokenout, "<LOGICOP, %s> ", yytext); fprintf(logout, "Line no %d: Token <LOGICOP> Lexeme %s found\n\n", line_count, yytext); }
"!"                 { fprintf(tokenout, "<NOT, %s> ", yytext); fprintf(logout, "Line no %d: Token <NOT> Lexeme %s found\n\n", line_count, yytext); }
"("                 { fprintf(tokenout, "<LPAREN, %s> ", yytext); fprintf(logout, "Line no %d: Token <LPAREN> Lexeme %s found\n\n", line_count, yytext); }
")"                 { fprintf(tokenout, "<RPAREN, %s> ", yytext); fprintf(logout, "Line no %d: Token <RPAREN> Lexeme %s found\n\n", line_count, yytext); }
"{"                 { fprintf(tokenout, "<LCURL, %s> ", yytext); fprintf(logout, "Line no %d: Token <LCURL> Lexeme %s found\n\n", line_count, yytext); fflush(logout); st->enter_scope(); }
"}"                 { fprintf(tokenout, "<RCURL, %s> ", yytext); fprintf(logout, "Line no %d: Token <RCURL> Lexeme %s found\n\n", line_count, yytext); fflush(logout); st->exit_scope(); }
"["                 { fprintf(tokenout, "<LTHIRD, %s> ", yytext); fprintf(logout, "Line no %d: Token <LTHIRD> Lexeme %s found\n\n", line_count, yytext); }
"]"                 { fprintf(tokenout, "<RTHIRD, %s> ", yytext); fprintf(logout, "Line no %d: Token <RTHIRD> Lexeme %s found\n\n", line_count, yytext); }
","                 { fprintf(tokenout, "<COMMA, %s> ", yytext); fprintf(logout, "Line no %d: Token <COMMA> Lexeme %s found\n\n", line_count, yytext); }
";"                 { fprintf(tokenout, "<SEMICOLON, %s> ", yytext); fprintf(logout, "Line no %d: Token <SEMICOLON> Lexeme %s found\n\n", line_count, yytext); }
[a-zA-Z_][a-zA-Z0-9_]*    { 
    fprintf(tokenout, "<ID, %s> ", yytext); 
    fprintf(logout, "Line no %d: Token <ID> Lexeme %s found\n\n", line_count, yytext);
    fflush(logout);
    if(st->insert(yytext, "ID", "")) st->print_all();
}

\"                  { BEGIN(STR); string_ptr = 0; raw_string_ptr = 0; string_start_line = line_count; raw_string_buf[raw_string_ptr++] = '"'; }
<STR>\"             { 
    BEGIN(INITIAL); 
    string_buf[string_ptr] = '\0'; 
    raw_string_buf[raw_string_ptr++] = '"';
    raw_string_buf[raw_string_ptr] = '\0';
    fprintf(tokenout, "<STRING, %s> ", string_buf); 
    fprintf(logout, "Line no %d: Token <STRING> Lexeme %s found --> <STRING, %s>\n\n", line_count, raw_string_buf, string_buf);
}
<STR>\\.            { 
    if(string_ptr < BUF_SIZE-1) string_buf[string_ptr++] = get_escape(yytext[1]); 
    if(raw_string_ptr < BUF_SIZE-2) { raw_string_buf[raw_string_ptr++] = yytext[0]; raw_string_buf[raw_string_ptr++] = yytext[1]; }
}
<STR>\\\r?\n        { 
    for(int i=0; i<yyleng && raw_string_ptr < BUF_SIZE-1; i++) raw_string_buf[raw_string_ptr++] = yytext[i];
    line_count++; 
}
<STR>\n             { 
    raw_string_buf[raw_string_ptr] = '\0';
    fprintf(logout, "Error at line no %d: Unterminated string %s\n\n", string_start_line, raw_string_buf); 
    error_count++; 
    line_count++; 
    BEGIN(INITIAL); 
}
<STR><<EOF>>        { 
    raw_string_buf[raw_string_ptr] = '\0';
    fprintf(logout, "Error at line no %d: Unterminated string %s\n\n", string_start_line, raw_string_buf); 
    error_count++; 
    BEGIN(INITIAL); 
    yyterminate();
}
<STR>.              { 
    if(string_ptr < BUF_SIZE-1) string_buf[string_ptr++] = yytext[0]; 
    if(raw_string_ptr < BUF_SIZE-1) raw_string_buf[raw_string_ptr++] = yytext[0];
}

"//"                             { BEGIN(Single_line_comment); string_ptr = 0; string_start_line = line_count; string_buf[string_ptr++]='/'; string_buf[string_ptr++]='/'; }
<Single_line_comment>\\\r?\n     { for(int i=0; i<yyleng && string_ptr < BUF_SIZE-1; i++) string_buf[string_ptr++] = yytext[i]; line_count++; }
<Single_line_comment>\n          { string_buf[string_ptr] = '\0'; fprintf(logout, "Line no %d: Token <COMMENT> Lexeme %s found\n\n", line_count, string_buf); line_count++; BEGIN(INITIAL); }
<Single_line_comment><<EOF>>     { string_buf[string_ptr] = '\0'; fprintf(logout, "Line no %d: Token <COMMENT> Lexeme %s found\n\n", line_count, string_buf); BEGIN(INITIAL); }
<Single_line_comment>.           { if(string_ptr < BUF_SIZE-1) string_buf[string_ptr++] = yytext[0]; }

"/*"                             { BEGIN(Multi_line_comment); string_ptr = 0; string_start_line = line_count; string_buf[string_ptr++]='/'; string_buf[string_ptr++]='*'; }
<Multi_line_comment>"*/"         { string_buf[string_ptr++]='*'; string_buf[string_ptr++]='/'; string_buf[string_ptr] = '\0'; fprintf(logout, "Line no %d: Token <COMMENT> Lexeme %s found\n\n", line_count, string_buf); BEGIN(INITIAL); }
<Multi_line_comment>\n           { if(string_ptr < BUF_SIZE-1) string_buf[string_ptr++] = yytext[0]; line_count++; }
<Multi_line_comment><<EOF>>      { string_buf[string_ptr] = '\0'; fprintf(logout, "Error at line no %d: Unterminated comment %s\n\n", string_start_line, string_buf); error_count++; BEGIN(INITIAL); yyterminate(); }
<Multi_line_comment>.            { if(string_ptr < BUF_SIZE-1) string_buf[string_ptr++] = yytext[0]; }

{digits}*\.{digits}*\.[0-9\.]* { fprintf(logout, "Error at line no %d: Too many decimal points %s\n\n\n", line_count, yytext); error_count++; }
{digits}+[eE][+-]?[0-9]*\.[0-9\.]* { fprintf(logout, "Error at line no %d: Ill formed number %s\n\n\n", line_count, yytext); error_count++; }
{digits}*\.{digits}+[eE][+-]?[0-9]*\.[0-9\.]* { fprintf(logout, "Error at line no %d: Ill formed number %s\n\n\n", line_count, yytext); error_count++; }
{digits}+[a-zA-Z_]+ { fprintf(logout, "Error at line no %d: Invalid prefix on ID or invalid suffix on Number %s\n\n", line_count, yytext); error_count++; }
{digits}*\.{digits}+([eE][+-]?{digits}+)?[a-zA-Z_]+ { fprintf(logout, "Error at line no %d: Invalid prefix on ID or invalid suffix on Number %s\n\n", line_count, yytext); error_count++; }
'([^\\'\n]|\\.)([^\\'\n]|\\.)+' { fprintf(logout, "Error at line no %d: Multi character constant error %s\n\n\n", line_count, yytext); error_count++; }
'([^\\' \t\n]|\\.)* { fprintf(logout, "Error at line no %d: Unterminated character %s\n\n\n", line_count, yytext); error_count++; }
'' { fprintf(logout, "Error at line no %d: Empty character constant error %s\n\n\n", line_count, yytext); error_count++; }

[ \t\r]+            { }
\n                  { line_count++; }
.                   { fprintf(logout, "Error at line no %d: Unrecognized character %s\n\n", line_count, yytext); error_count++; }

%%
int main(int argc, char *argv[]) {
    if (argc > 1) {
        yyin = fopen(argv[1], "r");
        if (yyin == NULL) {
            yyin=stdin;
        }
    }
    
    tokenout = fopen("2205139_token.txt", "w");
    logout = freopen("2205139_log.txt", "w", stdout);
    st = new SymbolTable(7);

    yylex();
    
    st->print_all();
    fprintf(logout, "Total lines: %d\n", line_count);
    fprintf(logout, "Total errors: %d\n", error_count);
    
    fclose(tokenout);
    fclose(yyin);
    freopen("/dev/null", "w", stdout);
    delete st;
    
    return 0;
}