#ifndef SC_SYNTAX_TOK_H
#define SC_SYNTAX_TOK_H

#include "base.h"
#include "intern.h"
#include "srcmap.h"

typedef struct Ast Ast;

typedef enum TokKind {
    TK_EOF, TK_IDENT, TK_KW, TK_INT, TK_FLOAT, TK_DURATION, TK_CHAR, TK_STRING,
    TK_FSTRING,         /* f"..." / rf"...": raw span, parser desugars */
    TK_SPLICE,          /* $name: sym = name */
    TK_PUNCT, TK_UNDERSCORE             /* "_" alone */
} TokKind;

/* the 39 reserved words, alphabetical; KW_NONE = 0 */
#define KEYWORDS(X) \
    X(KW_ALIGNOF,"alignof") X(KW_AS,"as") X(KW_ASM,"asm") X(KW_BREAK,"break") X(KW_CONST,"const") \
    X(KW_CONTINUE,"continue") X(KW_DEFER,"defer") X(KW_ELSE,"else") \
    X(KW_ENUM,"enum") X(KW_EXTERN,"extern") X(KW_FALSE,"false") X(KW_FN,"fn") X(KW_FOR,"for") \
    X(KW_GOTO,"goto") X(KW_IF,"if") X(KW_IN,"in") X(KW_MATCH,"match") X(KW_NULL,"null") \
    X(KW_OR,"or") X(KW_PUB,"pub") X(KW_QUOTE,"quote") X(KW_RETURN,"return") X(KW_SCOPE,"scope") \
    X(KW_SIZEOF,"sizeof") X(KW_SPAWN,"spawn") X(KW_START,"start") X(KW_STATIC,"static") \
    X(KW_STRUCT,"struct") X(KW_TEST,"test") X(KW_TRUE,"true") \
    X(KW_TYPE,"type") X(KW_UNION,"union") X(KW_UNSAFE,"unsafe") X(KW_USE,"use") X(KW_VAR,"var") \
    X(KW_WHEN,"when") X(KW_WHILE,"while")

#define PUNCTS(X) \
    X(P_LPAREN,"(") X(P_RPAREN,")") X(P_LBRACK,"[") X(P_RBRACK,"]") X(P_LBRACE,"{") X(P_RBRACE,"}") \
    X(P_COMMA,",") X(P_SEMI,";") X(P_COLON,":") X(P_DOT,".") X(P_DOTDOT,"..") X(P_DOTDOTEQ,"..=") \
    X(P_ELLIPSIS,"...") X(P_ARROW,"->") X(P_FATARROW,"=>") X(P_QUESTION,"?") \
    X(P_PLUS,"+") X(P_MINUS,"-") X(P_STAR,"*") X(P_SLASH,"/") X(P_PERCENT,"%") X(P_AMP,"&") \
    X(P_PIPE,"|") X(P_CARET,"^") X(P_TILDE,"~") X(P_BANG,"!") X(P_SHL,"<<") X(P_SHR,">>") \
    X(P_LT,"<") X(P_LE,"<=") X(P_GT,">") X(P_GE,">=") X(P_EQEQ,"==") X(P_NE,"!=") \
    X(P_ANDAND,"&&") X(P_OROR,"||") X(P_ASSIGN,"=") X(P_PLUSEQ,"+=") X(P_MINUSEQ,"-=") \
    X(P_STAREQ,"*=") X(P_SLASHEQ,"/=") X(P_PERCENTEQ,"%=") X(P_AMPEQ,"&=") X(P_PIPEEQ,"|=") \
    X(P_CARETEQ,"^=") X(P_SHLEQ,"<<=") X(P_SHREQ,">>=")

typedef enum Kw { KW_NONE = 0,
#define X(e, s) e,
    KEYWORDS(X)
#undef X
    KW_COUNT } Kw;
typedef enum Punct { P_NONE = 0,
#define X(e, s) e,
    PUNCTS(X)
#undef X
    TK_PUNCT_COUNT } Punct;

enum { TF_SPACE_BEFORE = 1, TF_RAW = 2, TF_BIGINT = 4 /* int literal exceeds u64 */ };

typedef struct Token Token;
struct Token {
    uint8_t  kind;      /* TokKind */
    uint8_t  id;        /* Kw or Punct, by kind */
    uint16_t flags;     /* TF_* */
    Sym      sym;       /* ident text; splice name; int/float source text without '_'; decoded string bytes */
    uint32_t lo, hi;    /* byte offsets in the file text */
    FileId   file;
    uint64_t val;       /* int value (saturated, TF_BIGINT), duration in ms, char scalar */
};

const char *kw_name(Kw k);
const char *punct_name(Punct p);
Kw kw_lookup(const char *s, size_t n);          /* KW_NONE if not reserved */
size_t tok_dump(FILE *out, const Ast *ast, const Token *v, size_t n);   /* --tokens text, one per line; returns n */

#endif
