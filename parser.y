%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

extern int yylineno;
void yyerror(const char *s);
int yylex(void);

#define TY_INT 0
#define TY_STRING 1

typedef struct Symbol {
    char *name;
    int ty;
    struct Symbol *next;
} Symbol;

static Symbol *sym_stack = NULL;
/* 1 после printf "int main(void) {", 0 после закрывающей } у main — для допечатывания при обрыве разбора */
static int codegen_main_open = 0;

static void sym_push(const char *name, int ty) {
    Symbol *s = malloc(sizeof *s);
    s->name = strdup(name);
    s->ty = ty;
    s->next = sym_stack;
    sym_stack = s;
}

static int sym_find(const char *name, int *out_ty) {
    for (Symbol *p = sym_stack; p; p = p->next) {
        if (strcmp(p->name, name) == 0) {
            if (out_ty) *out_ty = p->ty;
            return 1;
        }
    }
    return 0;
}

static void sym_clear_to(Symbol *mark) {
    while (sym_stack != mark) {
        Symbol *t = sym_stack;
        sym_stack = sym_stack->next;
        free(t->name);
        free(t);
    }
}

static char *c_string_literal(const char *inner) {
    size_t cap = strlen(inner) * 4 + 3;
    char *out = malloc(cap);
    size_t j = 0;
    out[j++] = '"';
    for (const unsigned char *p = (const unsigned char *)inner; *p; p++) {
        if (*p == '"' || *p == '\\') {
            out[j++] = '\\';
            out[j++] = (char)*p;
        } else if (*p == '\n') {
            out[j++] = '\\';
            out[j++] = 'n';
        } else if (*p == '\t') {
            out[j++] = '\\';
            out[j++] = 't';
        } else if (*p >= 32 && *p < 127) {
            out[j++] = (char)*p;
        } else {
            j += (size_t)snprintf(out + j, cap - j, "\\x%02x", *p);
        }
    }
    out[j++] = '"';
    out[j] = '\0';
    return out;
}

static char *fmt_binary(const char *op, const char *l, const char *r) {
    /* "(" + l + " " + op + " " + r + ")" + '\0' = len(l)+len(r)+len(op)+5 */
    char *r2 = malloc(strlen(l) + strlen(r) + strlen(op) + 8);
    sprintf(r2, "(%s %s %s)", l, op, r);
    return r2;
}

static int nargs_print;
static int arg_ty[64];
static char *arg_code[64];

static void print_args_reset(void) {
    nargs_print = 0;
}

static void print_args_add(int ty, char *code) {
    if (nargs_print >= 64) {
        yyerror("too many arguments to fmt.Println");
        return;
    }
    arg_ty[nargs_print] = ty;
    arg_code[nargs_print++] = code;
}

static void emit_println(void) {
    printf("    ");
    if (nargs_print == 0) {
        printf("printf(\"\\n\");\n");
        return;
    }
    printf("printf(\"");
    for (int i = 0; i < nargs_print; i++) {
        if (i) printf(" ");
        if (arg_ty[i] == TY_INT) printf("%%d");
        else printf("%%s");
    }
    printf("\\n\"");
    for (int i = 0; i < nargs_print; i++)
        printf(", %s", arg_code[i]);
    printf(");\n");
}

static const char *c_type(int ty) {
    return ty == TY_INT ? "int" : "const char *";
}
%}

%define parse.error verbose

%union {
    int ival;
    char *sval;
    struct {
        int ty;
        char *code;
    } expr;
    void *sym_mark;
}

%token PACKAGE IMPORT FUNC VAR RETURN IF ELSE FOR
%token T_INT T_STRING
%token FMT_PRINTLN
%token COLONEQ EQEQ NE LE GE ANDAND OROR
%token LT GT PLUS MINUS STAR SLASH ASSIGN PLUSPLUS MINUSMINUS
%token LBRACE RBRACE LPAREN RPAREN COMMA SEMI
%token <ival> INT_LIT
%token <sval> IDENT STR_LIT

%type <expr> expr opt_expr
%type <sym_mark> block_open

%left OROR
%left ANDAND
%left EQEQ NE
%left LT GT LE GE
%left PLUS MINUS
%left STAR SLASH
%right UMINUS

%start program

%%

program
    : PACKAGE IDENT opt_semi imports func_main
    {
        if (strcmp($2, "main") != 0) {
            yyerror("subset: only 'package main' is allowed");
        }
        free($2);
    }
    ;

imports
    : IMPORT STR_LIT opt_semi
    {
        if (strcmp($2, "fmt") != 0) {
            yyerror("subset: only import \"fmt\" is allowed");
        }
        free($2);
    }
    ;

opt_semi
    : SEMI
    | /* empty */
    ;

func_main
    : FUNC IDENT LPAREN RPAREN block_open stmt_list RBRACE
    {
        if (strcmp($2, "main") != 0) {
            yyerror("subset: only func main() is allowed");
        }
        free($2);
        sym_clear_to((Symbol *)$5);
        printf("}\n");
        fflush(stdout);
        codegen_main_open = 0;
    }
    ;

block_open
    : LBRACE
    {
        $$ = (void *)sym_stack;
        if (sym_stack == NULL) {
            printf("#include <stdio.h>\n\nint main(void) {\n");
            codegen_main_open = 1;
        }
    }
    ;

stmt_list
    : stmt_list stmt
    | /* empty */
    ;

/* Одно правило: и «if a < b», и «if (a < b)» — скобки это просто expr ( ... ) */
if_header
    : IF expr
    {
        if ($2.ty != TY_INT) {
            yyerror("if condition must be int (arithmetic / logical expression)");
            free($2.code);
            YYERROR;
        }
        printf("    if (%s) {\n", $2.code);
        free($2.code);
    }
    ;

stmt
    : VAR IDENT T_INT SEMI
    {
        if (sym_find($2, NULL)) {
            yyerror("duplicate variable");
            free($2);
        } else {
            sym_push($2, TY_INT);
            printf("    int %s;\n", $2);
            free($2);
        }
    }
    | VAR IDENT T_INT ASSIGN expr SEMI
    {
        if (sym_find($2, NULL)) {
            yyerror("duplicate variable");
            free($2);
            free($5.code);
        } else if ($5.ty != TY_INT) {
            yyerror("type mismatch: int expected");
            free($2);
            free($5.code);
        } else {
            sym_push($2, TY_INT);
            printf("    int %s = %s;\n", $2, $5.code);
            free($2);
            free($5.code);
        }
    }
    | VAR IDENT T_STRING SEMI
    {
        if (sym_find($2, NULL)) {
            yyerror("duplicate variable");
            free($2);
        } else {
            sym_push($2, TY_STRING);
            printf("    const char *%s;\n", $2);
            free($2);
        }
    }
    | VAR IDENT T_STRING ASSIGN expr SEMI
    {
        if (sym_find($2, NULL)) {
            yyerror("duplicate variable");
            free($2);
            free($5.code);
        } else if ($5.ty != TY_STRING) {
            yyerror("type mismatch: string expected");
            free($2);
            free($5.code);
        } else {
            sym_push($2, TY_STRING);
            printf("    const char *%s = %s;\n", $2, $5.code);
            free($2);
            free($5.code);
        }
    }
    | IDENT COLONEQ expr SEMI
    {
        if (sym_find($1, NULL)) {
            yyerror(":= requires new name");
            free($1);
            free($3.code);
        } else {
            sym_push($1, $3.ty);
            printf("    %s %s = %s;\n", c_type($3.ty), $1, $3.code);
            free($1);
            free($3.code);
        }
    }
    | IDENT ASSIGN expr SEMI
    {
        int ty;
        if (!sym_find($1, &ty)) {
            yyerror("unknown variable");
            free($1);
            free($3.code);
        } else if (ty != $3.ty) {
            yyerror("assignment type mismatch");
            free($1);
            free($3.code);
        } else {
            printf("    %s = %s;\n", $1, $3.code);
            free($1);
            free($3.code);
        }
    }
    | IDENT PLUSPLUS SEMI
    {
        int ty;
        if (!sym_find($1, &ty)) {
            yyerror("unknown variable");
            free($1);
        } else if (ty != TY_INT) {
            yyerror("++ only for int");
            free($1);
        } else {
            printf("    %s++;\n", $1);
            free($1);
        }
    }
    | IDENT MINUSMINUS SEMI
    {
        int ty;
        if (!sym_find($1, &ty)) {
            yyerror("unknown variable");
            free($1);
        } else if (ty != TY_INT) {
            yyerror("-- only for int");
            free($1);
        } else {
            printf("    %s--;\n", $1);
            free($1);
        }
    }
    | PLUSPLUS IDENT SEMI
    {
        int ty;
        if (!sym_find($2, &ty)) {
            yyerror("unknown variable");
            free($2);
        } else if (ty != TY_INT) {
            yyerror("++ only for int");
            free($2);
        } else {
            printf("    ++%s;\n", $2);
            free($2);
        }
    }
    | MINUSMINUS IDENT SEMI
    {
        int ty;
        if (!sym_find($2, &ty)) {
            yyerror("unknown variable");
            free($2);
        } else if (ty != TY_INT) {
            yyerror("-- only for int");
            free($2);
        } else {
            printf("    --%s;\n", $2);
            free($2);
        }
    }
    | FMT_PRINTLN LPAREN { print_args_reset(); } arg_list_opt RPAREN SEMI
    {
        emit_println();
    }
    | if_header block_open stmt_list RBRACE
    {
        sym_clear_to((Symbol *)$2);
        printf("    } else {\n");
    }
      ELSE block_open stmt_list RBRACE
    {
        sym_clear_to((Symbol *)$7);
        printf("    }\n");
    }
    | if_header block_open stmt_list RBRACE
    {
        sym_clear_to((Symbol *)$2);
        printf("    }\n");
    }
    | FOR expr
    {
        if ($2.ty != TY_INT) {
            yyerror("for condition must be int (arithmetic / logical expression)");
            free($2.code);
            YYERROR;
        }
        printf("    while (%s) {\n", $2.code);
        free($2.code);
    }
      block_open stmt_list RBRACE
    {
        sym_clear_to((Symbol *)$4);
        printf("    }\n");
    }
    | FOR
    {
        printf("    while (1) {\n");
    }
      block_open stmt_list RBRACE
    {
        sym_clear_to((Symbol *)$3);
        printf("    }\n");
    }
    | RETURN opt_expr SEMI
    {
        if ($2.code) {
            printf("    return %s;\n", $2.code);
            free($2.code);
        } else
            printf("    return 0;\n");
    }
    ;

opt_expr
    : expr { $$ = $1; }
    | /* empty */ { $$.code = NULL; $$.ty = TY_INT; }
    ;

arg_list_opt
    : /* empty */
    | arg_list
    ;

arg_list
    : expr { print_args_add($1.ty, $1.code); }
    | arg_list COMMA expr { print_args_add($3.ty, $3.code); }
    ;

expr
    : INT_LIT
    {
        char buf[32];
        snprintf(buf, sizeof buf, "%d", $1);
        $$.ty = TY_INT;
        $$.code = strdup(buf);
    }
    | STR_LIT
    {
        $$.ty = TY_STRING;
        $$.code = c_string_literal($1);
        free($1);
    }
    | IDENT
    {
        int ty;
        if (!sym_find($1, &ty)) {
            yyerror("unknown variable in expression");
            $$.ty = TY_INT;
            $$.code = strdup("0");
            free($1);
        } else {
            $$.ty = ty;
            $$.code = $1;
        }
    }
    | LPAREN expr RPAREN { $$ = $2; }
    | MINUS expr %prec UMINUS
    {
        if ($2.ty != TY_INT) {
            yyerror("unary minus on non-int");
            free($2.code);
            $$.ty = TY_INT;
            $$.code = strdup("0");
        } else {
            $$.ty = TY_INT;
            char *u = malloc(strlen($2.code) + 4);
            sprintf(u, "(-%s)", $2.code);
            free($2.code);
            $$.code = u;
        }
    }
    | expr PLUS expr
    {
        if ($1.ty != TY_INT || $3.ty != TY_INT) {
            yyerror("+ only for int");
            free($1.code);
            free($3.code);
            $$.ty = TY_INT;
            $$.code = strdup("0");
        } else {
            $$.ty = TY_INT;
            $$.code = fmt_binary("+", $1.code, $3.code);
            free($1.code);
            free($3.code);
        }
    }
    | expr MINUS expr
    {
        if ($1.ty != TY_INT || $3.ty != TY_INT) {
            yyerror("- only for int");
            free($1.code);
            free($3.code);
            $$.ty = TY_INT;
            $$.code = strdup("0");
        } else {
            $$.ty = TY_INT;
            $$.code = fmt_binary("-", $1.code, $3.code);
            free($1.code);
            free($3.code);
        }
    }
    | expr STAR expr
    {
        if ($1.ty != TY_INT || $3.ty != TY_INT) {
            yyerror("* only for int");
            free($1.code);
            free($3.code);
            $$.ty = TY_INT;
            $$.code = strdup("0");
        } else {
            $$.ty = TY_INT;
            $$.code = fmt_binary("*", $1.code, $3.code);
            free($1.code);
            free($3.code);
        }
    }
    | expr SLASH expr
    {
        if ($1.ty != TY_INT || $3.ty != TY_INT) {
            yyerror("/ only for int");
            free($1.code);
            free($3.code);
            $$.ty = TY_INT;
            $$.code = strdup("0");
        } else {
            $$.ty = TY_INT;
            $$.code = fmt_binary("/", $1.code, $3.code);
            free($1.code);
            free($3.code);
        }
    }
    | expr LT expr
    {
        if ($1.ty != TY_INT || $3.ty != TY_INT) {
            yyerror("comparison only for int");
            free($1.code);
            free($3.code);
            $$.ty = TY_INT;
            $$.code = strdup("0");
        } else {
            $$.ty = TY_INT;
            $$.code = fmt_binary("<", $1.code, $3.code);
            free($1.code);
            free($3.code);
        }
    }
    | expr GT expr
    {
        if ($1.ty != TY_INT || $3.ty != TY_INT) {
            yyerror("comparison only for int");
            free($1.code);
            free($3.code);
            $$.ty = TY_INT;
            $$.code = strdup("0");
        } else {
            $$.ty = TY_INT;
            $$.code = fmt_binary(">", $1.code, $3.code);
            free($1.code);
            free($3.code);
        }
    }
    | expr LE expr
    {
        if ($1.ty != TY_INT || $3.ty != TY_INT) {
            yyerror("comparison only for int");
            free($1.code);
            free($3.code);
            $$.ty = TY_INT;
            $$.code = strdup("0");
        } else {
            $$.ty = TY_INT;
            $$.code = fmt_binary("<=", $1.code, $3.code);
            free($1.code);
            free($3.code);
        }
    }
    | expr GE expr
    {
        if ($1.ty != TY_INT || $3.ty != TY_INT) {
            yyerror("comparison only for int");
            free($1.code);
            free($3.code);
            $$.ty = TY_INT;
            $$.code = strdup("0");
        } else {
            $$.ty = TY_INT;
            $$.code = fmt_binary(">=", $1.code, $3.code);
            free($1.code);
            free($3.code);
        }
    }
    | expr EQEQ expr
    {
        if ($1.ty != TY_INT || $3.ty != TY_INT) {
            yyerror("== only for int");
            free($1.code);
            free($3.code);
            $$.ty = TY_INT;
            $$.code = strdup("0");
        } else {
            $$.ty = TY_INT;
            $$.code = fmt_binary("==", $1.code, $3.code);
            free($1.code);
            free($3.code);
        }
    }
    | expr NE expr
    {
        if ($1.ty != TY_INT || $3.ty != TY_INT) {
            yyerror("!= only for int");
            free($1.code);
            free($3.code);
            $$.ty = TY_INT;
            $$.code = strdup("0");
        } else {
            $$.ty = TY_INT;
            $$.code = fmt_binary("!=", $1.code, $3.code);
            free($1.code);
            free($3.code);
        }
    }
    | expr ANDAND expr
    {
        if ($1.ty != TY_INT || $3.ty != TY_INT) {
            yyerror("&& only for int");
            free($1.code);
            free($3.code);
            $$.ty = TY_INT;
            $$.code = strdup("0");
        } else {
            $$.ty = TY_INT;
            $$.code = fmt_binary("&&", $1.code, $3.code);
            free($1.code);
            free($3.code);
        }
    }
    | expr OROR expr
    {
        if ($1.ty != TY_INT || $3.ty != TY_INT) {
            yyerror("|| only for int");
            free($1.code);
            free($3.code);
            $$.ty = TY_INT;
            $$.code = strdup("0");
        } else {
            $$.ty = TY_INT;
            $$.code = fmt_binary("||", $1.code, $3.code);
            free($1.code);
            free($3.code);
        }
    }
    ;

%%

void yyerror(const char *s) {
    fprintf(stderr, "Parse error at line %d: %s\n", yylineno, s);
}

static void ensure_main_closed(void) {
    if (codegen_main_open) {
        fputs("}\n", stdout);
        fflush(stdout);
        codegen_main_open = 0;
    }
}

int main(int argc, char **argv) {
    extern FILE *yyin;
    int close_in = 0;

    atexit(ensure_main_closed);

    if (argc >= 2) {
        yyin = fopen(argv[1], "r");
        if (!yyin) {
            perror(argv[1]);
            return 1;
        }
        close_in = 1;
    } else {
        yyin = stdin;
#ifdef _WIN32
        /* из pipe в PowerShell без лишнего «раннего EOF» из-за текстового режима */
        _setmode(_fileno(stdin), _O_BINARY);
#endif
    }

    /* при перенаправлении stdout в файл на Windows буфер полный — при сбое out.c бывает 0 байт */
    setvbuf(stdout, NULL, _IONBF, 0);

    if (yyparse() != 0) {
        fflush(stdout);
        if (close_in)
            fclose(yyin);
        return 1;
    }
    fflush(stdout);
    if (close_in)
        fclose(yyin);
    fflush(stdout);
    return 0;
}
