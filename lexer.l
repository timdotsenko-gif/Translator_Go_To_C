%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.tab.h"

static char *unquote_string(const char *raw) {
    size_t n = strlen(raw);
    if (n < 2) return strdup("");
    char *out = malloc(n);
    size_t j = 0;
    for (size_t i = 1; i + 1 < n; i++) {
        if (raw[i] == '\\' && i + 1 < n) {
            i++;
            switch (raw[i]) {
                case 'n': out[j++] = '\n'; break;
                case 't': out[j++] = '\t'; break;
                case 'r': out[j++] = '\r'; break;
                case '\\': out[j++] = '\\'; break;
                case '"': out[j++] = '"'; break;
                default: out[j++] = raw[i]; break;
            }
        } else {
            out[j++] = raw[i];
        }
    }
    out[j] = '\0';
    return out;
}

/* Последний отданный парсеру токен — для «авто-;» на переводе строки */
static int yy_prev_token = 0;
#define RET(t) do { yy_prev_token = (t); return (t); } while (0)

static int lex_want_semi_after(int prev) {
    switch (prev) {
    case INT_LIT:
    case FLOAT_LIT:
    case TRUE_LIT:
    case FALSE_LIT:
    case STR_LIT:
    case PLUSPLUS:
    case MINUSMINUS:
    case RPAREN:
    case IDENT:
    case RETURN:
        return 1;
    default:
        return 0;
    }
}
%}

%option noyywrap
%option yylineno

%%

 /* UTF-8 BOM */
\xEF\xBB\xBF

[ \t\r]+

 /* не вставлять «виртуальный ;» перед «{» (if/for/func) и перед else */
\n/[ \t\r]*\{     { yylineno++; }
\n/[ \t\r]*else  { yylineno++; }

\n {
    yylineno++;
    if (lex_want_semi_after(yy_prev_token))
        RET(SEMI);
}

"package"   { RET(PACKAGE); }
"import"    { RET(IMPORT); }
"func"      { RET(FUNC); }
"var"       { RET(VAR); }
"return"    { RET(RETURN); }
"if"        { RET(IF); }
"else"      { RET(ELSE); }
"for"       { RET(FOR); }
"int"       { RET(T_INT); }
"float"     { RET(T_FLOAT); }
"bool"      { RET(T_BOOL); }
"string"    { RET(T_STRING); }
"true"      { RET(TRUE_LIT); }
"false"     { RET(FALSE_LIT); }
fmt\.Println { RET(FMT_PRINTLN); }

":="        { RET(COLONEQ); }
"=="        { RET(EQEQ); }
"!="        { RET(NE); }
"<="        { RET(LE); }
">="        { RET(GE); }
"&&"        { RET(ANDAND); }
"||"        { RET(OROR); }
"<"         { RET(LT); }
">"         { RET(GT); }
"++"        { RET(PLUSPLUS); }
"--"        { RET(MINUSMINUS); }
"+"         { RET(PLUS); }
"-"         { RET(MINUS); }
"*"         { RET(STAR); }
"/"         { RET(SLASH); }
"="         { RET(ASSIGN); }

"{"         { RET(LBRACE); }
"}"         { RET(RBRACE); }
"("         { RET(LPAREN); }
")"         { RET(RPAREN); }
","         { RET(COMMA); }
";"         { RET(SEMI); }

([0-9]+\.[0-9]*|[0-9]*\.[0-9]+) {
    yylval.fval = strtod(yytext, NULL);
    RET(FLOAT_LIT);
}

[0-9]+      { yylval.ival = atoi(yytext); RET(INT_LIT); }

\"([^\\"]|\\.)*\" {
    yylval.sval = unquote_string(yytext);
    RET(STR_LIT);
}

[a-zA-Z_][a-zA-Z0-9_]* {
    yylval.sval = strdup(yytext);
    RET(IDENT);
}

.           { fprintf(stderr, "Lex error at line %d: unexpected '%s'\n", yylineno, yytext); return YYUNDEF; }

%%
