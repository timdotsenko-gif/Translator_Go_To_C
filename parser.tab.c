/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison implementation for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30802

/* Bison version string.  */
#define YYBISON_VERSION "3.8.2"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1




/* First part of user prologue.  */
#line 1 "parser.y"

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
#define TY_FLOAT 2
#define TY_BOOL 3

static int ty_is_condition(int ty) {
    return ty == TY_INT || ty == TY_BOOL;
}

static int ty_is_arith(int ty) {
    return ty == TY_INT || ty == TY_FLOAT;
}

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
        else if (arg_ty[i] == TY_FLOAT) printf("%%g");
        else if (arg_ty[i] == TY_BOOL) printf("%%d");
        else printf("%%s");
    }
    printf("\\n\"");
    for (int i = 0; i < nargs_print; i++) {
        if (arg_ty[i] == TY_BOOL)
            printf(", (int)(%s)", arg_code[i]);
        else
            printf(", %s", arg_code[i]);
    }
    printf(");\n");
}

static const char *c_type(int ty) {
    switch (ty) {
    case TY_INT: return "int";
    case TY_FLOAT: return "double";
    case TY_BOOL: return "bool";
    default: return "const char *";
    }
}

#line 218 "parser.tab.c"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

#include "parser.tab.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_PACKAGE = 3,                    /* PACKAGE  */
  YYSYMBOL_IMPORT = 4,                     /* IMPORT  */
  YYSYMBOL_FUNC = 5,                       /* FUNC  */
  YYSYMBOL_VAR = 6,                        /* VAR  */
  YYSYMBOL_RETURN = 7,                     /* RETURN  */
  YYSYMBOL_IF = 8,                         /* IF  */
  YYSYMBOL_ELSE = 9,                       /* ELSE  */
  YYSYMBOL_FOR = 10,                       /* FOR  */
  YYSYMBOL_T_INT = 11,                     /* T_INT  */
  YYSYMBOL_T_FLOAT = 12,                   /* T_FLOAT  */
  YYSYMBOL_T_BOOL = 13,                    /* T_BOOL  */
  YYSYMBOL_T_STRING = 14,                  /* T_STRING  */
  YYSYMBOL_TRUE_LIT = 15,                  /* TRUE_LIT  */
  YYSYMBOL_FALSE_LIT = 16,                 /* FALSE_LIT  */
  YYSYMBOL_FMT_PRINTLN = 17,               /* FMT_PRINTLN  */
  YYSYMBOL_COLONEQ = 18,                   /* COLONEQ  */
  YYSYMBOL_EQEQ = 19,                      /* EQEQ  */
  YYSYMBOL_NE = 20,                        /* NE  */
  YYSYMBOL_LE = 21,                        /* LE  */
  YYSYMBOL_GE = 22,                        /* GE  */
  YYSYMBOL_ANDAND = 23,                    /* ANDAND  */
  YYSYMBOL_OROR = 24,                      /* OROR  */
  YYSYMBOL_LT = 25,                        /* LT  */
  YYSYMBOL_GT = 26,                        /* GT  */
  YYSYMBOL_PLUS = 27,                      /* PLUS  */
  YYSYMBOL_MINUS = 28,                     /* MINUS  */
  YYSYMBOL_STAR = 29,                      /* STAR  */
  YYSYMBOL_SLASH = 30,                     /* SLASH  */
  YYSYMBOL_ASSIGN = 31,                    /* ASSIGN  */
  YYSYMBOL_PLUSPLUS = 32,                  /* PLUSPLUS  */
  YYSYMBOL_MINUSMINUS = 33,                /* MINUSMINUS  */
  YYSYMBOL_LBRACE = 34,                    /* LBRACE  */
  YYSYMBOL_RBRACE = 35,                    /* RBRACE  */
  YYSYMBOL_LPAREN = 36,                    /* LPAREN  */
  YYSYMBOL_RPAREN = 37,                    /* RPAREN  */
  YYSYMBOL_COMMA = 38,                     /* COMMA  */
  YYSYMBOL_SEMI = 39,                      /* SEMI  */
  YYSYMBOL_INT_LIT = 40,                   /* INT_LIT  */
  YYSYMBOL_FLOAT_LIT = 41,                 /* FLOAT_LIT  */
  YYSYMBOL_IDENT = 42,                     /* IDENT  */
  YYSYMBOL_STR_LIT = 43,                   /* STR_LIT  */
  YYSYMBOL_UMINUS = 44,                    /* UMINUS  */
  YYSYMBOL_YYACCEPT = 45,                  /* $accept  */
  YYSYMBOL_program = 46,                   /* program  */
  YYSYMBOL_imports = 47,                   /* imports  */
  YYSYMBOL_opt_semi = 48,                  /* opt_semi  */
  YYSYMBOL_func_main = 49,                 /* func_main  */
  YYSYMBOL_block_open = 50,                /* block_open  */
  YYSYMBOL_stmt_list = 51,                 /* stmt_list  */
  YYSYMBOL_if_header = 52,                 /* if_header  */
  YYSYMBOL_stmt = 53,                      /* stmt  */
  YYSYMBOL_54_1 = 54,                      /* $@1  */
  YYSYMBOL_55_2 = 55,                      /* $@2  */
  YYSYMBOL_56_3 = 56,                      /* $@3  */
  YYSYMBOL_57_4 = 57,                      /* $@4  */
  YYSYMBOL_opt_expr = 58,                  /* opt_expr  */
  YYSYMBOL_arg_list_opt = 59,              /* arg_list_opt  */
  YYSYMBOL_arg_list = 60,                  /* arg_list  */
  YYSYMBOL_expr = 61                       /* expr  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

/* Work around bug in HP-UX 11.23, which defines these macros
   incorrectly for preprocessor constants.  This workaround can likely
   be removed in 2023, as HPE has promised support for HP-UX 11.23
   (aka HP-UX 11i v2) only through the end of 2022; see Table 2 of
   <https://h20195.www2.hpe.com/V2/getpdf.aspx/4AA4-7673ENW.pdf>.  */
#ifdef __hpux
# undef UINT_LEAST8_MAX
# undef UINT_LEAST16_MAX
# define UINT_LEAST8_MAX 255
# define UINT_LEAST16_MAX 65535
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_uint8 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E) /* empty */
#endif

/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
#if defined __GNUC__ && ! defined __ICC && 406 <= __GNUC__ * 100 + __GNUC_MINOR__
# if __GNUC__ * 100 + __GNUC_MINOR__ < 407
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")
# else
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# endif
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if 1

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* 1 */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  4
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   344

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  45
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  17
/* YYNRULES -- Number of rules.  */
#define YYNRULES  60
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  130

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   299


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   188,   188,   198,   208,   209,   213,   227,   238,   239,
     244,   257,   268,   285,   296,   313,   324,   341,   352,   369,
     382,   399,   413,   427,   441,   455,   455,   460,   459,   469,
     475,   474,   490,   489,   498,   509,   510,   514,   515,   519,
     520,   524,   531,   538,   543,   548,   554,   567,   568,   583,
     598,   613,   628,   643,   658,   673,   688,   703,   724,   745,
     760
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if 1
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "PACKAGE", "IMPORT",
  "FUNC", "VAR", "RETURN", "IF", "ELSE", "FOR", "T_INT", "T_FLOAT",
  "T_BOOL", "T_STRING", "TRUE_LIT", "FALSE_LIT", "FMT_PRINTLN", "COLONEQ",
  "EQEQ", "NE", "LE", "GE", "ANDAND", "OROR", "LT", "GT", "PLUS", "MINUS",
  "STAR", "SLASH", "ASSIGN", "PLUSPLUS", "MINUSMINUS", "LBRACE", "RBRACE",
  "LPAREN", "RPAREN", "COMMA", "SEMI", "INT_LIT", "FLOAT_LIT", "IDENT",
  "STR_LIT", "UMINUS", "$accept", "program", "imports", "opt_semi",
  "func_main", "block_open", "stmt_list", "if_header", "stmt", "$@1",
  "$@2", "$@3", "$@4", "opt_expr", "arg_list_opt", "arg_list", "expr", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-47)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-28)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
      -2,   -27,    16,   -22,   -47,   -47,    17,   -17,    22,   -22,
     -12,   -47,   -47,     0,     2,     3,   -47,   -47,    -4,    -1,
     110,   110,   110,     6,    18,    26,   -47,    -9,     3,   -47,
      71,   -47,   -47,   110,   110,   -47,   -47,   -47,   -47,    25,
     280,   280,     3,   280,   -47,    31,    35,   110,   110,    39,
      41,   -47,   -21,     1,     4,    27,   -47,   261,   -47,   110,
     110,   110,   110,   110,   110,   110,   110,   110,   110,   110,
     110,   -47,     3,   110,   -47,   -47,   135,   156,   -47,   -47,
      55,   110,   -47,   110,   -47,   110,   -47,   110,   -47,   -47,
     314,   314,    64,    64,   304,   292,    64,    64,   -18,   -18,
     -47,   -47,    69,   -47,    52,    57,   280,   -47,   -47,    87,
     177,   198,   219,   240,   -47,    99,    60,   110,    91,   -47,
     -47,   -47,   -47,   -47,   -47,   280,     3,   -47,   107,   -47
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int8 yydefact[] =
{
       0,     0,     0,     5,     1,     4,     0,     0,     0,     5,
       0,     2,     3,     0,     0,     0,     7,     9,     0,     0,
      36,     0,    32,     0,     0,     0,     6,     0,     0,     8,
       0,    43,    44,     0,     0,    41,    42,    46,    45,     0,
      35,    10,     0,    30,    25,     0,     0,     0,     0,     0,
       0,     9,     0,     0,     0,     0,    48,     0,    34,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     9,     0,    37,    23,    24,     0,     0,    21,    22,
       0,     0,    11,     0,    15,     0,    17,     0,    13,    47,
      57,    58,    55,    56,    59,    60,    53,    54,    49,    50,
      51,    52,     0,     9,     0,    38,    39,    19,    20,    29,
       0,     0,     0,     0,    33,     0,     0,     0,     0,    12,
      16,    18,    14,    31,    26,    40,     0,     9,     0,    28
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int8 yypgoto[] =
{
     -47,   -47,   -47,   101,   -47,   -28,   -46,   -47,   -47,   -47,
     -47,   -47,   -47,   -47,   -47,   -47,   -14
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int8 yydefgoto[] =
{
       0,     2,     8,     6,    11,    17,    18,    28,    29,    73,
     118,    72,    42,    39,   104,   105,    40
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      51,     1,    19,    20,    21,    80,    22,    41,    43,    47,
      81,    69,    70,    23,    71,     3,     4,     5,    82,    56,
      57,     7,    48,    49,    50,   102,     9,    10,    24,    25,
      13,    26,    83,    76,    77,    85,    14,    16,    27,    15,
      84,    30,    44,    86,   103,    90,    91,    92,    93,    94,
      95,    96,    97,    98,    99,   100,   101,   115,    87,   106,
      45,    19,    20,    21,    58,    22,    88,   110,    46,   111,
      74,   112,    23,   113,    75,    19,    20,    21,    78,    22,
      79,   128,    52,    53,    54,    55,    23,    24,    25,   116,
     109,    67,    68,    69,    70,   117,   -27,    27,   127,   124,
     126,    24,    25,   125,   114,    19,    20,    21,     0,    22,
      12,    27,     0,    19,    20,    21,    23,    22,     0,     0,
       0,     0,     0,     0,    23,    31,    32,     0,     0,     0,
       0,    24,    25,     0,   123,     0,     0,     0,    33,    24,
      25,    27,   129,     0,     0,     0,    34,     0,     0,    27,
      35,    36,    37,    38,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,     0,     0,     0,     0,
       0,     0,     0,     0,   107,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,     0,     0,     0,
       0,     0,     0,     0,     0,   108,    59,    60,    61,    62,
      63,    64,    65,    66,    67,    68,    69,    70,     0,     0,
       0,     0,     0,     0,     0,     0,   119,    59,    60,    61,
      62,    63,    64,    65,    66,    67,    68,    69,    70,     0,
       0,     0,     0,     0,     0,     0,     0,   120,    59,    60,
      61,    62,    63,    64,    65,    66,    67,    68,    69,    70,
       0,     0,     0,     0,     0,     0,     0,     0,   121,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,     0,     0,     0,     0,     0,     0,     0,     0,   122,
      59,    60,    61,    62,    63,    64,    65,    66,    67,    68,
      69,    70,     0,     0,     0,     0,     0,     0,    89,    59,
      60,    61,    62,    63,    64,    65,    66,    67,    68,    69,
      70,    59,    60,    61,    62,    63,     0,    65,    66,    67,
      68,    69,    70,    59,    60,    61,    62,     0,     0,    65,
      66,    67,    68,    69,    70,    61,    62,     0,     0,    65,
      66,    67,    68,    69,    70
};

static const yytype_int8 yycheck[] =
{
      28,     3,     6,     7,     8,    51,    10,    21,    22,    18,
      31,    29,    30,    17,    42,    42,     0,    39,    39,    33,
      34,     4,    31,    32,    33,    71,    43,     5,    32,    33,
      42,    35,    31,    47,    48,    31,    36,    34,    42,    37,
      39,    42,    36,    39,    72,    59,    60,    61,    62,    63,
      64,    65,    66,    67,    68,    69,    70,   103,    31,    73,
      42,     6,     7,     8,    39,    10,    39,    81,    42,    83,
      39,    85,    17,    87,    39,     6,     7,     8,    39,    10,
      39,   127,    11,    12,    13,    14,    17,    32,    33,    37,
      35,    27,    28,    29,    30,    38,     9,    42,   126,    39,
       9,    32,    33,   117,    35,     6,     7,     8,    -1,    10,
       9,    42,    -1,     6,     7,     8,    17,    10,    -1,    -1,
      -1,    -1,    -1,    -1,    17,    15,    16,    -1,    -1,    -1,
      -1,    32,    33,    -1,    35,    -1,    -1,    -1,    28,    32,
      33,    42,    35,    -1,    -1,    -1,    36,    -1,    -1,    42,
      40,    41,    42,    43,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    39,    19,    20,    21,    22,    23,
      24,    25,    26,    27,    28,    29,    30,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    39,    19,    20,    21,    22,
      23,    24,    25,    26,    27,    28,    29,    30,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    39,    19,    20,    21,
      22,    23,    24,    25,    26,    27,    28,    29,    30,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    39,    19,    20,
      21,    22,    23,    24,    25,    26,    27,    28,    29,    30,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    39,    19,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    39,
      19,    20,    21,    22,    23,    24,    25,    26,    27,    28,
      29,    30,    -1,    -1,    -1,    -1,    -1,    -1,    37,    19,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    19,    20,    21,    22,    23,    -1,    25,    26,    27,
      28,    29,    30,    19,    20,    21,    22,    -1,    -1,    25,
      26,    27,    28,    29,    30,    21,    22,    -1,    -1,    25,
      26,    27,    28,    29,    30
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int8 yystos[] =
{
       0,     3,    46,    42,     0,    39,    48,     4,    47,    43,
       5,    49,    48,    42,    36,    37,    34,    50,    51,     6,
       7,     8,    10,    17,    32,    33,    35,    42,    52,    53,
      42,    15,    16,    28,    36,    40,    41,    42,    43,    58,
      61,    61,    57,    61,    36,    42,    42,    18,    31,    32,
      33,    50,    11,    12,    13,    14,    61,    61,    39,    19,
      20,    21,    22,    23,    24,    25,    26,    27,    28,    29,
      30,    50,    56,    54,    39,    39,    61,    61,    39,    39,
      51,    31,    39,    31,    39,    31,    39,    31,    39,    37,
      61,    61,    61,    61,    61,    61,    61,    61,    61,    61,
      61,    61,    51,    50,    59,    60,    61,    39,    39,    35,
      61,    61,    61,    61,    35,    51,    37,    38,    55,    39,
      39,    39,    39,    35,    39,    61,     9,    50,    51,    35
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr1[] =
{
       0,    45,    46,    47,    48,    48,    49,    50,    51,    51,
      52,    53,    53,    53,    53,    53,    53,    53,    53,    53,
      53,    53,    53,    53,    53,    54,    53,    55,    53,    53,
      56,    53,    57,    53,    53,    58,    58,    59,    59,    60,
      60,    61,    61,    61,    61,    61,    61,    61,    61,    61,
      61,    61,    61,    61,    61,    61,    61,    61,    61,    61,
      61
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     5,     3,     1,     0,     7,     1,     2,     0,
       2,     4,     6,     4,     6,     4,     6,     4,     6,     4,
       4,     3,     3,     3,     3,     0,     6,     0,     9,     4,
       0,     6,     0,     5,     3,     1,     0,     0,     1,     1,
       3,     1,     1,     1,     1,     1,     1,     3,     2,     3,
       3,     3,     3,     3,     3,     3,     3,     3,     3,     3,
       3
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)




# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  if (!yyvaluep)
    return;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  yy_symbol_value_print (yyo, yykind, yyvaluep);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp,
                 int yyrule)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)]);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, Rule); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif


/* Context of a parse error.  */
typedef struct
{
  yy_state_t *yyssp;
  yysymbol_kind_t yytoken;
} yypcontext_t;

/* Put in YYARG at most YYARGN of the expected tokens given the
   current YYCTX, and return the number of tokens stored in YYARG.  If
   YYARG is null, return the number of expected tokens (guaranteed to
   be less than YYNTOKENS).  Return YYENOMEM on memory exhaustion.
   Return 0 if there are more than YYARGN expected tokens, yet fill
   YYARG up to YYARGN. */
static int
yypcontext_expected_tokens (const yypcontext_t *yyctx,
                            yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  int yyn = yypact[+*yyctx->yyssp];
  if (!yypact_value_is_default (yyn))
    {
      /* Start YYX at -YYN if negative to avoid negative indexes in
         YYCHECK.  In other words, skip the first -YYN actions for
         this state because they are default actions.  */
      int yyxbegin = yyn < 0 ? -yyn : 0;
      /* Stay within bounds of both yycheck and yytname.  */
      int yychecklim = YYLAST - yyn + 1;
      int yyxend = yychecklim < YYNTOKENS ? yychecklim : YYNTOKENS;
      int yyx;
      for (yyx = yyxbegin; yyx < yyxend; ++yyx)
        if (yycheck[yyx + yyn] == yyx && yyx != YYSYMBOL_YYerror
            && !yytable_value_is_error (yytable[yyx + yyn]))
          {
            if (!yyarg)
              ++yycount;
            else if (yycount == yyargn)
              return 0;
            else
              yyarg[yycount++] = YY_CAST (yysymbol_kind_t, yyx);
          }
    }
  if (yyarg && yycount == 0 && 0 < yyargn)
    yyarg[0] = YYSYMBOL_YYEMPTY;
  return yycount;
}




#ifndef yystrlen
# if defined __GLIBC__ && defined _STRING_H
#  define yystrlen(S) (YY_CAST (YYPTRDIFF_T, strlen (S)))
# else
/* Return the length of YYSTR.  */
static YYPTRDIFF_T
yystrlen (const char *yystr)
{
  YYPTRDIFF_T yylen;
  for (yylen = 0; yystr[yylen]; yylen++)
    continue;
  return yylen;
}
# endif
#endif

#ifndef yystpcpy
# if defined __GLIBC__ && defined _STRING_H && defined _GNU_SOURCE
#  define yystpcpy stpcpy
# else
/* Copy YYSRC to YYDEST, returning the address of the terminating '\0' in
   YYDEST.  */
static char *
yystpcpy (char *yydest, const char *yysrc)
{
  char *yyd = yydest;
  const char *yys = yysrc;

  while ((*yyd++ = *yys++) != '\0')
    continue;

  return yyd - 1;
}
# endif
#endif

#ifndef yytnamerr
/* Copy to YYRES the contents of YYSTR after stripping away unnecessary
   quotes and backslashes, so that it's suitable for yyerror.  The
   heuristic is that double-quoting is unnecessary unless the string
   contains an apostrophe, a comma, or backslash (other than
   backslash-backslash).  YYSTR is taken from yytname.  If YYRES is
   null, do not copy; instead, return the length of what the result
   would have been.  */
static YYPTRDIFF_T
yytnamerr (char *yyres, const char *yystr)
{
  if (*yystr == '"')
    {
      YYPTRDIFF_T yyn = 0;
      char const *yyp = yystr;
      for (;;)
        switch (*++yyp)
          {
          case '\'':
          case ',':
            goto do_not_strip_quotes;

          case '\\':
            if (*++yyp != '\\')
              goto do_not_strip_quotes;
            else
              goto append;

          append:
          default:
            if (yyres)
              yyres[yyn] = *yyp;
            yyn++;
            break;

          case '"':
            if (yyres)
              yyres[yyn] = '\0';
            return yyn;
          }
    do_not_strip_quotes: ;
    }

  if (yyres)
    return yystpcpy (yyres, yystr) - yyres;
  else
    return yystrlen (yystr);
}
#endif


static int
yy_syntax_error_arguments (const yypcontext_t *yyctx,
                           yysymbol_kind_t yyarg[], int yyargn)
{
  /* Actual size of YYARG. */
  int yycount = 0;
  /* There are many possibilities here to consider:
     - If this state is a consistent state with a default action, then
       the only way this function was invoked is if the default action
       is an error action.  In that case, don't check for expected
       tokens because there are none.
     - The only way there can be no lookahead present (in yychar) is if
       this state is a consistent state with a default action.  Thus,
       detecting the absence of a lookahead is sufficient to determine
       that there is no unexpected or expected token to report.  In that
       case, just report a simple "syntax error".
     - Don't assume there isn't a lookahead just because this state is a
       consistent state with a default action.  There might have been a
       previous inconsistent state, consistent state with a non-default
       action, or user semantic action that manipulated yychar.
     - Of course, the expected token list depends on states to have
       correct lookahead information, and it depends on the parser not
       to perform extra reductions after fetching a lookahead from the
       scanner and before detecting a syntax error.  Thus, state merging
       (from LALR or IELR) and default reductions corrupt the expected
       token list.  However, the list is correct for canonical LR with
       one exception: it will still contain any token that will not be
       accepted due to an error action in a later state.
  */
  if (yyctx->yytoken != YYSYMBOL_YYEMPTY)
    {
      int yyn;
      if (yyarg)
        yyarg[yycount] = yyctx->yytoken;
      ++yycount;
      yyn = yypcontext_expected_tokens (yyctx,
                                        yyarg ? yyarg + 1 : yyarg, yyargn - 1);
      if (yyn == YYENOMEM)
        return YYENOMEM;
      else
        yycount += yyn;
    }
  return yycount;
}

/* Copy into *YYMSG, which is of size *YYMSG_ALLOC, an error message
   about the unexpected token YYTOKEN for the state stack whose top is
   YYSSP.

   Return 0 if *YYMSG was successfully written.  Return -1 if *YYMSG is
   not large enough to hold the message.  In that case, also set
   *YYMSG_ALLOC to the required number of bytes.  Return YYENOMEM if the
   required number of bytes is too large to store.  */
static int
yysyntax_error (YYPTRDIFF_T *yymsg_alloc, char **yymsg,
                const yypcontext_t *yyctx)
{
  enum { YYARGS_MAX = 5 };
  /* Internationalized format string. */
  const char *yyformat = YY_NULLPTR;
  /* Arguments of yyformat: reported tokens (one for the "unexpected",
     one per "expected"). */
  yysymbol_kind_t yyarg[YYARGS_MAX];
  /* Cumulated lengths of YYARG.  */
  YYPTRDIFF_T yysize = 0;

  /* Actual size of YYARG. */
  int yycount = yy_syntax_error_arguments (yyctx, yyarg, YYARGS_MAX);
  if (yycount == YYENOMEM)
    return YYENOMEM;

  switch (yycount)
    {
#define YYCASE_(N, S)                       \
      case N:                               \
        yyformat = S;                       \
        break
    default: /* Avoid compiler warnings. */
      YYCASE_(0, YY_("syntax error"));
      YYCASE_(1, YY_("syntax error, unexpected %s"));
      YYCASE_(2, YY_("syntax error, unexpected %s, expecting %s"));
      YYCASE_(3, YY_("syntax error, unexpected %s, expecting %s or %s"));
      YYCASE_(4, YY_("syntax error, unexpected %s, expecting %s or %s or %s"));
      YYCASE_(5, YY_("syntax error, unexpected %s, expecting %s or %s or %s or %s"));
#undef YYCASE_
    }

  /* Compute error message size.  Don't count the "%s"s, but reserve
     room for the terminator.  */
  yysize = yystrlen (yyformat) - 2 * yycount + 1;
  {
    int yyi;
    for (yyi = 0; yyi < yycount; ++yyi)
      {
        YYPTRDIFF_T yysize1
          = yysize + yytnamerr (YY_NULLPTR, yytname[yyarg[yyi]]);
        if (yysize <= yysize1 && yysize1 <= YYSTACK_ALLOC_MAXIMUM)
          yysize = yysize1;
        else
          return YYENOMEM;
      }
  }

  if (*yymsg_alloc < yysize)
    {
      *yymsg_alloc = 2 * yysize;
      if (! (yysize <= *yymsg_alloc
             && *yymsg_alloc <= YYSTACK_ALLOC_MAXIMUM))
        *yymsg_alloc = YYSTACK_ALLOC_MAXIMUM;
      return -1;
    }

  /* Avoid sprintf, as that infringes on the user's name space.
     Don't have undefined behavior even if the translation
     produced a string with the wrong number of "%s"s.  */
  {
    char *yyp = *yymsg;
    int yyi = 0;
    while ((*yyp = *yyformat) != '\0')
      if (*yyp == '%' && yyformat[1] == 's' && yyi < yycount)
        {
          yyp += yytnamerr (yyp, yytname[yyarg[yyi++]]);
          yyformat += 2;
        }
      else
        {
          ++yyp;
          ++yyformat;
        }
  }
  return 0;
}


/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep)
{
  YY_USE (yyvaluep);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/* Lookahead token kind.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;
/* Number of syntax errors so far.  */
int yynerrs;




/*----------.
| yyparse.  |
`----------*/

int
yyparse (void)
{
    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;

  /* Buffer for error messages, and its allocated size.  */
  char yymsgbuf[128];
  char *yymsg = yymsgbuf;
  YYPTRDIFF_T yymsg_alloc = sizeof yymsgbuf;

#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    YYNOMEM;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        YYNOMEM;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          YYNOMEM;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex ();
    }

  if (yychar <= YYEOF)
    {
      yychar = YYEOF;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2: /* program: PACKAGE IDENT opt_semi imports func_main  */
#line 189 "parser.y"
    {
        if (strcmp((yyvsp[-3].sval), "main") != 0) {
            yyerror("subset: only 'package main' is allowed");
        }
        free((yyvsp[-3].sval));
    }
#line 1662 "parser.tab.c"
    break;

  case 3: /* imports: IMPORT STR_LIT opt_semi  */
#line 199 "parser.y"
    {
        if (strcmp((yyvsp[-1].sval), "fmt") != 0) {
            yyerror("subset: only import \"fmt\" is allowed");
        }
        free((yyvsp[-1].sval));
    }
#line 1673 "parser.tab.c"
    break;

  case 6: /* func_main: FUNC IDENT LPAREN RPAREN block_open stmt_list RBRACE  */
#line 214 "parser.y"
    {
        if (strcmp((yyvsp[-5].sval), "main") != 0) {
            yyerror("subset: only func main() is allowed");
        }
        free((yyvsp[-5].sval));
        sym_clear_to((Symbol *)(yyvsp[-2].sym_mark));
        printf("}\n");
        fflush(stdout);
        codegen_main_open = 0;
    }
#line 1688 "parser.tab.c"
    break;

  case 7: /* block_open: LBRACE  */
#line 228 "parser.y"
    {
        (yyval.sym_mark) = (void *)sym_stack;
        if (sym_stack == NULL) {
            printf("#include <stdio.h>\n#include <stdbool.h>\n\nint main(void) {\n");
            codegen_main_open = 1;
        }
    }
#line 1700 "parser.tab.c"
    break;

  case 10: /* if_header: IF expr  */
#line 245 "parser.y"
    {
        if (!ty_is_condition((yyvsp[0].expr).ty)) {
            yyerror("if condition must be int or bool");
            free((yyvsp[0].expr).code);
            YYERROR;
        }
        printf("    if (%s) {\n", (yyvsp[0].expr).code);
        free((yyvsp[0].expr).code);
    }
#line 1714 "parser.tab.c"
    break;

  case 11: /* stmt: VAR IDENT T_INT SEMI  */
#line 258 "parser.y"
    {
        if (sym_find((yyvsp[-2].sval), NULL)) {
            yyerror("duplicate variable");
            free((yyvsp[-2].sval));
        } else {
            sym_push((yyvsp[-2].sval), TY_INT);
            printf("    int %s;\n", (yyvsp[-2].sval));
            free((yyvsp[-2].sval));
        }
    }
#line 1729 "parser.tab.c"
    break;

  case 12: /* stmt: VAR IDENT T_INT ASSIGN expr SEMI  */
#line 269 "parser.y"
    {
        if (sym_find((yyvsp[-4].sval), NULL)) {
            yyerror("duplicate variable");
            free((yyvsp[-4].sval));
            free((yyvsp[-1].expr).code);
        } else if ((yyvsp[-1].expr).ty != TY_INT) {
            yyerror("type mismatch: int expected");
            free((yyvsp[-4].sval));
            free((yyvsp[-1].expr).code);
        } else {
            sym_push((yyvsp[-4].sval), TY_INT);
            printf("    int %s = %s;\n", (yyvsp[-4].sval), (yyvsp[-1].expr).code);
            free((yyvsp[-4].sval));
            free((yyvsp[-1].expr).code);
        }
    }
#line 1750 "parser.tab.c"
    break;

  case 13: /* stmt: VAR IDENT T_STRING SEMI  */
#line 286 "parser.y"
    {
        if (sym_find((yyvsp[-2].sval), NULL)) {
            yyerror("duplicate variable");
            free((yyvsp[-2].sval));
        } else {
            sym_push((yyvsp[-2].sval), TY_STRING);
            printf("    const char *%s;\n", (yyvsp[-2].sval));
            free((yyvsp[-2].sval));
        }
    }
#line 1765 "parser.tab.c"
    break;

  case 14: /* stmt: VAR IDENT T_STRING ASSIGN expr SEMI  */
#line 297 "parser.y"
    {
        if (sym_find((yyvsp[-4].sval), NULL)) {
            yyerror("duplicate variable");
            free((yyvsp[-4].sval));
            free((yyvsp[-1].expr).code);
        } else if ((yyvsp[-1].expr).ty != TY_STRING) {
            yyerror("type mismatch: string expected");
            free((yyvsp[-4].sval));
            free((yyvsp[-1].expr).code);
        } else {
            sym_push((yyvsp[-4].sval), TY_STRING);
            printf("    const char *%s = %s;\n", (yyvsp[-4].sval), (yyvsp[-1].expr).code);
            free((yyvsp[-4].sval));
            free((yyvsp[-1].expr).code);
        }
    }
#line 1786 "parser.tab.c"
    break;

  case 15: /* stmt: VAR IDENT T_FLOAT SEMI  */
#line 314 "parser.y"
    {
        if (sym_find((yyvsp[-2].sval), NULL)) {
            yyerror("duplicate variable");
            free((yyvsp[-2].sval));
        } else {
            sym_push((yyvsp[-2].sval), TY_FLOAT);
            printf("    double %s;\n", (yyvsp[-2].sval));
            free((yyvsp[-2].sval));
        }
    }
#line 1801 "parser.tab.c"
    break;

  case 16: /* stmt: VAR IDENT T_FLOAT ASSIGN expr SEMI  */
#line 325 "parser.y"
    {
        if (sym_find((yyvsp[-4].sval), NULL)) {
            yyerror("duplicate variable");
            free((yyvsp[-4].sval));
            free((yyvsp[-1].expr).code);
        } else if ((yyvsp[-1].expr).ty != TY_FLOAT) {
            yyerror("type mismatch: float expected");
            free((yyvsp[-4].sval));
            free((yyvsp[-1].expr).code);
        } else {
            sym_push((yyvsp[-4].sval), TY_FLOAT);
            printf("    double %s = %s;\n", (yyvsp[-4].sval), (yyvsp[-1].expr).code);
            free((yyvsp[-4].sval));
            free((yyvsp[-1].expr).code);
        }
    }
#line 1822 "parser.tab.c"
    break;

  case 17: /* stmt: VAR IDENT T_BOOL SEMI  */
#line 342 "parser.y"
    {
        if (sym_find((yyvsp[-2].sval), NULL)) {
            yyerror("duplicate variable");
            free((yyvsp[-2].sval));
        } else {
            sym_push((yyvsp[-2].sval), TY_BOOL);
            printf("    bool %s;\n", (yyvsp[-2].sval));
            free((yyvsp[-2].sval));
        }
    }
#line 1837 "parser.tab.c"
    break;

  case 18: /* stmt: VAR IDENT T_BOOL ASSIGN expr SEMI  */
#line 353 "parser.y"
    {
        if (sym_find((yyvsp[-4].sval), NULL)) {
            yyerror("duplicate variable");
            free((yyvsp[-4].sval));
            free((yyvsp[-1].expr).code);
        } else if ((yyvsp[-1].expr).ty != TY_BOOL) {
            yyerror("type mismatch: bool expected");
            free((yyvsp[-4].sval));
            free((yyvsp[-1].expr).code);
        } else {
            sym_push((yyvsp[-4].sval), TY_BOOL);
            printf("    bool %s = %s;\n", (yyvsp[-4].sval), (yyvsp[-1].expr).code);
            free((yyvsp[-4].sval));
            free((yyvsp[-1].expr).code);
        }
    }
#line 1858 "parser.tab.c"
    break;

  case 19: /* stmt: IDENT COLONEQ expr SEMI  */
#line 370 "parser.y"
    {
        if (sym_find((yyvsp[-3].sval), NULL)) {
            yyerror(":= requires new name");
            free((yyvsp[-3].sval));
            free((yyvsp[-1].expr).code);
        } else {
            sym_push((yyvsp[-3].sval), (yyvsp[-1].expr).ty);
            printf("    %s %s = %s;\n", c_type((yyvsp[-1].expr).ty), (yyvsp[-3].sval), (yyvsp[-1].expr).code);
            free((yyvsp[-3].sval));
            free((yyvsp[-1].expr).code);
        }
    }
#line 1875 "parser.tab.c"
    break;

  case 20: /* stmt: IDENT ASSIGN expr SEMI  */
#line 383 "parser.y"
    {
        int ty;
        if (!sym_find((yyvsp[-3].sval), &ty)) {
            yyerror("unknown variable");
            free((yyvsp[-3].sval));
            free((yyvsp[-1].expr).code);
        } else if (ty != (yyvsp[-1].expr).ty) {
            yyerror("assignment type mismatch");
            free((yyvsp[-3].sval));
            free((yyvsp[-1].expr).code);
        } else {
            printf("    %s = %s;\n", (yyvsp[-3].sval), (yyvsp[-1].expr).code);
            free((yyvsp[-3].sval));
            free((yyvsp[-1].expr).code);
        }
    }
#line 1896 "parser.tab.c"
    break;

  case 21: /* stmt: IDENT PLUSPLUS SEMI  */
#line 400 "parser.y"
    {
        int ty;
        if (!sym_find((yyvsp[-2].sval), &ty)) {
            yyerror("unknown variable");
            free((yyvsp[-2].sval));
        } else if (ty != TY_INT) {
            yyerror("++ only for int");
            free((yyvsp[-2].sval));
        } else {
            printf("    %s++;\n", (yyvsp[-2].sval));
            free((yyvsp[-2].sval));
        }
    }
#line 1914 "parser.tab.c"
    break;

  case 22: /* stmt: IDENT MINUSMINUS SEMI  */
#line 414 "parser.y"
    {
        int ty;
        if (!sym_find((yyvsp[-2].sval), &ty)) {
            yyerror("unknown variable");
            free((yyvsp[-2].sval));
        } else if (ty != TY_INT) {
            yyerror("-- only for int");
            free((yyvsp[-2].sval));
        } else {
            printf("    %s--;\n", (yyvsp[-2].sval));
            free((yyvsp[-2].sval));
        }
    }
#line 1932 "parser.tab.c"
    break;

  case 23: /* stmt: PLUSPLUS IDENT SEMI  */
#line 428 "parser.y"
    {
        int ty;
        if (!sym_find((yyvsp[-1].sval), &ty)) {
            yyerror("unknown variable");
            free((yyvsp[-1].sval));
        } else if (ty != TY_INT) {
            yyerror("++ only for int");
            free((yyvsp[-1].sval));
        } else {
            printf("    ++%s;\n", (yyvsp[-1].sval));
            free((yyvsp[-1].sval));
        }
    }
#line 1950 "parser.tab.c"
    break;

  case 24: /* stmt: MINUSMINUS IDENT SEMI  */
#line 442 "parser.y"
    {
        int ty;
        if (!sym_find((yyvsp[-1].sval), &ty)) {
            yyerror("unknown variable");
            free((yyvsp[-1].sval));
        } else if (ty != TY_INT) {
            yyerror("-- only for int");
            free((yyvsp[-1].sval));
        } else {
            printf("    --%s;\n", (yyvsp[-1].sval));
            free((yyvsp[-1].sval));
        }
    }
#line 1968 "parser.tab.c"
    break;

  case 25: /* $@1: %empty  */
#line 455 "parser.y"
                         { print_args_reset(); }
#line 1974 "parser.tab.c"
    break;

  case 26: /* stmt: FMT_PRINTLN LPAREN $@1 arg_list_opt RPAREN SEMI  */
#line 456 "parser.y"
    {
        emit_println();
    }
#line 1982 "parser.tab.c"
    break;

  case 27: /* $@2: %empty  */
#line 460 "parser.y"
    {
        sym_clear_to((Symbol *)(yyvsp[-2].sym_mark));
        printf("    } else {\n");
    }
#line 1991 "parser.tab.c"
    break;

  case 28: /* stmt: if_header block_open stmt_list RBRACE $@2 ELSE block_open stmt_list RBRACE  */
#line 465 "parser.y"
    {
        sym_clear_to((Symbol *)(yyvsp[-2].sym_mark));
        printf("    }\n");
    }
#line 2000 "parser.tab.c"
    break;

  case 29: /* stmt: if_header block_open stmt_list RBRACE  */
#line 470 "parser.y"
    {
        sym_clear_to((Symbol *)(yyvsp[-2].sym_mark));
        printf("    }\n");
    }
#line 2009 "parser.tab.c"
    break;

  case 30: /* $@3: %empty  */
#line 475 "parser.y"
    {
        if (!ty_is_condition((yyvsp[0].expr).ty)) {
            yyerror("for condition must be int or bool");
            free((yyvsp[0].expr).code);
            YYERROR;
        }
        printf("    while (%s) {\n", (yyvsp[0].expr).code);
        free((yyvsp[0].expr).code);
    }
#line 2023 "parser.tab.c"
    break;

  case 31: /* stmt: FOR expr $@3 block_open stmt_list RBRACE  */
#line 485 "parser.y"
    {
        sym_clear_to((Symbol *)(yyvsp[-2].sym_mark));
        printf("    }\n");
    }
#line 2032 "parser.tab.c"
    break;

  case 32: /* $@4: %empty  */
#line 490 "parser.y"
    {
        printf("    while (1) {\n");
    }
#line 2040 "parser.tab.c"
    break;

  case 33: /* stmt: FOR $@4 block_open stmt_list RBRACE  */
#line 494 "parser.y"
    {
        sym_clear_to((Symbol *)(yyvsp[-2].sym_mark));
        printf("    }\n");
    }
#line 2049 "parser.tab.c"
    break;

  case 34: /* stmt: RETURN opt_expr SEMI  */
#line 499 "parser.y"
    {
        if ((yyvsp[-1].expr).code) {
            printf("    return %s;\n", (yyvsp[-1].expr).code);
            free((yyvsp[-1].expr).code);
        } else
            printf("    return 0;\n");
    }
#line 2061 "parser.tab.c"
    break;

  case 35: /* opt_expr: expr  */
#line 509 "parser.y"
           { (yyval.expr) = (yyvsp[0].expr); }
#line 2067 "parser.tab.c"
    break;

  case 36: /* opt_expr: %empty  */
#line 510 "parser.y"
                  { (yyval.expr).code = NULL; (yyval.expr).ty = TY_INT; }
#line 2073 "parser.tab.c"
    break;

  case 39: /* arg_list: expr  */
#line 519 "parser.y"
           { print_args_add((yyvsp[0].expr).ty, (yyvsp[0].expr).code); }
#line 2079 "parser.tab.c"
    break;

  case 40: /* arg_list: arg_list COMMA expr  */
#line 520 "parser.y"
                          { print_args_add((yyvsp[0].expr).ty, (yyvsp[0].expr).code); }
#line 2085 "parser.tab.c"
    break;

  case 41: /* expr: INT_LIT  */
#line 525 "parser.y"
    {
        char buf[32];
        snprintf(buf, sizeof buf, "%d", (yyvsp[0].ival));
        (yyval.expr).ty = TY_INT;
        (yyval.expr).code = strdup(buf);
    }
#line 2096 "parser.tab.c"
    break;

  case 42: /* expr: FLOAT_LIT  */
#line 532 "parser.y"
    {
        char buf[64];
        snprintf(buf, sizeof buf, "%.17g", (yyvsp[0].fval));
        (yyval.expr).ty = TY_FLOAT;
        (yyval.expr).code = strdup(buf);
    }
#line 2107 "parser.tab.c"
    break;

  case 43: /* expr: TRUE_LIT  */
#line 539 "parser.y"
    {
        (yyval.expr).ty = TY_BOOL;
        (yyval.expr).code = strdup("true");
    }
#line 2116 "parser.tab.c"
    break;

  case 44: /* expr: FALSE_LIT  */
#line 544 "parser.y"
    {
        (yyval.expr).ty = TY_BOOL;
        (yyval.expr).code = strdup("false");
    }
#line 2125 "parser.tab.c"
    break;

  case 45: /* expr: STR_LIT  */
#line 549 "parser.y"
    {
        (yyval.expr).ty = TY_STRING;
        (yyval.expr).code = c_string_literal((yyvsp[0].sval));
        free((yyvsp[0].sval));
    }
#line 2135 "parser.tab.c"
    break;

  case 46: /* expr: IDENT  */
#line 555 "parser.y"
    {
        int ty;
        if (!sym_find((yyvsp[0].sval), &ty)) {
            yyerror("unknown variable in expression");
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = strdup("0");
            free((yyvsp[0].sval));
        } else {
            (yyval.expr).ty = ty;
            (yyval.expr).code = (yyvsp[0].sval);
        }
    }
#line 2152 "parser.tab.c"
    break;

  case 47: /* expr: LPAREN expr RPAREN  */
#line 567 "parser.y"
                         { (yyval.expr) = (yyvsp[-1].expr); }
#line 2158 "parser.tab.c"
    break;

  case 48: /* expr: MINUS expr  */
#line 569 "parser.y"
    {
        if (!ty_is_arith((yyvsp[0].expr).ty)) {
            yyerror("unary minus only for int or float");
            free((yyvsp[0].expr).code);
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = strdup("0");
        } else {
            (yyval.expr).ty = (yyvsp[0].expr).ty;
            char *u = malloc(strlen((yyvsp[0].expr).code) + 4);
            sprintf(u, "(-%s)", (yyvsp[0].expr).code);
            free((yyvsp[0].expr).code);
            (yyval.expr).code = u;
        }
    }
#line 2177 "parser.tab.c"
    break;

  case 49: /* expr: expr PLUS expr  */
#line 584 "parser.y"
    {
        if ((yyvsp[-2].expr).ty != (yyvsp[0].expr).ty || !ty_is_arith((yyvsp[-2].expr).ty)) {
            yyerror("+ requires matching int or matching float operands");
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = strdup("0");
        } else {
            (yyval.expr).ty = (yyvsp[-2].expr).ty;
            (yyval.expr).code = fmt_binary("+", (yyvsp[-2].expr).code, (yyvsp[0].expr).code);
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
        }
    }
#line 2196 "parser.tab.c"
    break;

  case 50: /* expr: expr MINUS expr  */
#line 599 "parser.y"
    {
        if ((yyvsp[-2].expr).ty != (yyvsp[0].expr).ty || !ty_is_arith((yyvsp[-2].expr).ty)) {
            yyerror("- requires matching int or matching float operands");
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = strdup("0");
        } else {
            (yyval.expr).ty = (yyvsp[-2].expr).ty;
            (yyval.expr).code = fmt_binary("-", (yyvsp[-2].expr).code, (yyvsp[0].expr).code);
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
        }
    }
#line 2215 "parser.tab.c"
    break;

  case 51: /* expr: expr STAR expr  */
#line 614 "parser.y"
    {
        if ((yyvsp[-2].expr).ty != (yyvsp[0].expr).ty || !ty_is_arith((yyvsp[-2].expr).ty)) {
            yyerror("* requires matching int or matching float operands");
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = strdup("0");
        } else {
            (yyval.expr).ty = (yyvsp[-2].expr).ty;
            (yyval.expr).code = fmt_binary("*", (yyvsp[-2].expr).code, (yyvsp[0].expr).code);
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
        }
    }
#line 2234 "parser.tab.c"
    break;

  case 52: /* expr: expr SLASH expr  */
#line 629 "parser.y"
    {
        if ((yyvsp[-2].expr).ty != (yyvsp[0].expr).ty || !ty_is_arith((yyvsp[-2].expr).ty)) {
            yyerror("/ requires matching int or matching float operands");
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = strdup("0");
        } else {
            (yyval.expr).ty = (yyvsp[-2].expr).ty;
            (yyval.expr).code = fmt_binary("/", (yyvsp[-2].expr).code, (yyvsp[0].expr).code);
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
        }
    }
#line 2253 "parser.tab.c"
    break;

  case 53: /* expr: expr LT expr  */
#line 644 "parser.y"
    {
        if ((yyvsp[-2].expr).ty != (yyvsp[0].expr).ty || !ty_is_arith((yyvsp[-2].expr).ty)) {
            yyerror("< requires matching int or matching float operands");
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = strdup("0");
        } else {
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = fmt_binary("<", (yyvsp[-2].expr).code, (yyvsp[0].expr).code);
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
        }
    }
#line 2272 "parser.tab.c"
    break;

  case 54: /* expr: expr GT expr  */
#line 659 "parser.y"
    {
        if ((yyvsp[-2].expr).ty != (yyvsp[0].expr).ty || !ty_is_arith((yyvsp[-2].expr).ty)) {
            yyerror("> requires matching int or matching float operands");
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = strdup("0");
        } else {
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = fmt_binary(">", (yyvsp[-2].expr).code, (yyvsp[0].expr).code);
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
        }
    }
#line 2291 "parser.tab.c"
    break;

  case 55: /* expr: expr LE expr  */
#line 674 "parser.y"
    {
        if ((yyvsp[-2].expr).ty != (yyvsp[0].expr).ty || !ty_is_arith((yyvsp[-2].expr).ty)) {
            yyerror("<= requires matching int or matching float operands");
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = strdup("0");
        } else {
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = fmt_binary("<=", (yyvsp[-2].expr).code, (yyvsp[0].expr).code);
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
        }
    }
#line 2310 "parser.tab.c"
    break;

  case 56: /* expr: expr GE expr  */
#line 689 "parser.y"
    {
        if ((yyvsp[-2].expr).ty != (yyvsp[0].expr).ty || !ty_is_arith((yyvsp[-2].expr).ty)) {
            yyerror(">= requires matching int or matching float operands");
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = strdup("0");
        } else {
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = fmt_binary(">=", (yyvsp[-2].expr).code, (yyvsp[0].expr).code);
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
        }
    }
#line 2329 "parser.tab.c"
    break;

  case 57: /* expr: expr EQEQ expr  */
#line 704 "parser.y"
    {
        if ((yyvsp[-2].expr).ty != (yyvsp[0].expr).ty) {
            yyerror("== operands type mismatch");
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = strdup("0");
        } else if (ty_is_arith((yyvsp[-2].expr).ty) || (yyvsp[-2].expr).ty == TY_BOOL) {
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = fmt_binary("==", (yyvsp[-2].expr).code, (yyvsp[0].expr).code);
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
        } else {
            yyerror("== not defined for this type");
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = strdup("0");
        }
    }
#line 2354 "parser.tab.c"
    break;

  case 58: /* expr: expr NE expr  */
#line 725 "parser.y"
    {
        if ((yyvsp[-2].expr).ty != (yyvsp[0].expr).ty) {
            yyerror("!= operands type mismatch");
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = strdup("0");
        } else if (ty_is_arith((yyvsp[-2].expr).ty) || (yyvsp[-2].expr).ty == TY_BOOL) {
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = fmt_binary("!=", (yyvsp[-2].expr).code, (yyvsp[0].expr).code);
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
        } else {
            yyerror("!= not defined for this type");
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = strdup("0");
        }
    }
#line 2379 "parser.tab.c"
    break;

  case 59: /* expr: expr ANDAND expr  */
#line 746 "parser.y"
    {
        if ((yyvsp[-2].expr).ty != (yyvsp[0].expr).ty || ((yyvsp[-2].expr).ty != TY_INT && (yyvsp[-2].expr).ty != TY_BOOL)) {
            yyerror("&& requires matching int or matching bool operands");
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = strdup("0");
        } else {
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = fmt_binary("&&", (yyvsp[-2].expr).code, (yyvsp[0].expr).code);
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
        }
    }
#line 2398 "parser.tab.c"
    break;

  case 60: /* expr: expr OROR expr  */
#line 761 "parser.y"
    {
        if ((yyvsp[-2].expr).ty != (yyvsp[0].expr).ty || ((yyvsp[-2].expr).ty != TY_INT && (yyvsp[-2].expr).ty != TY_BOOL)) {
            yyerror("|| requires matching int or matching bool operands");
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = strdup("0");
        } else {
            (yyval.expr).ty = TY_INT;
            (yyval.expr).code = fmt_binary("||", (yyvsp[-2].expr).code, (yyvsp[0].expr).code);
            free((yyvsp[-2].expr).code);
            free((yyvsp[0].expr).code);
        }
    }
#line 2417 "parser.tab.c"
    break;


#line 2421 "parser.tab.c"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      {
        yypcontext_t yyctx
          = {yyssp, yytoken};
        char const *yymsgp = YY_("syntax error");
        int yysyntax_error_status;
        yysyntax_error_status = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
        if (yysyntax_error_status == 0)
          yymsgp = yymsg;
        else if (yysyntax_error_status == -1)
          {
            if (yymsg != yymsgbuf)
              YYSTACK_FREE (yymsg);
            yymsg = YY_CAST (char *,
                             YYSTACK_ALLOC (YY_CAST (YYSIZE_T, yymsg_alloc)));
            if (yymsg)
              {
                yysyntax_error_status
                  = yysyntax_error (&yymsg_alloc, &yymsg, &yyctx);
                yymsgp = yymsg;
              }
            else
              {
                yymsg = yymsgbuf;
                yymsg_alloc = sizeof yymsgbuf;
                yysyntax_error_status = YYENOMEM;
              }
          }
        yyerror (yymsgp);
        if (yysyntax_error_status == YYENOMEM)
          YYNOMEM;
      }
    }

  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= YYEOF)
        {
          /* Return failure if at end of input.  */
          if (yychar == YYEOF)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;
  ++yynerrs;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;


      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END


  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturnlab;


/*-----------------------------------------------------------.
| yyexhaustedlab -- YYNOMEM (memory exhaustion) comes here.  |
`-----------------------------------------------------------*/
yyexhaustedlab:
  yyerror (YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif
  if (yymsg != yymsgbuf)
    YYSTACK_FREE (yymsg);
  return yyresult;
}

#line 777 "parser.y"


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
