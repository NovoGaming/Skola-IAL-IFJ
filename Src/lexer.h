/*
 * Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Autor:   Samuel Zubák (xzubaks00)
 * AI: Při implementaci byla využita AI, a to Gemini pro (moduly pro/neon)
 * Využita byla především na code review a debugging, dále na pochopení zadání
 */
#ifndef SCANNER_H
#define SCANNER_H

typedef enum {
  // klíčová slova
  TOKEN_KW_DEF,
  TOKEN_KW_DO,
  TOKEN_KW_ELSE,
  TOKEN_KW_IF,
  TOKEN_KW_IMPORT,
  TOKEN_KW_RETURN,
  TOKEN_KW_THEN,
  TOKEN_KW_VAL,
  TOKEN_KW_VAR,
  TOKEN_KW_WHILE,
  TOKEN_KW_TRUE,
  TOKEN_KW_FALSE,
  TOKEN_KW_BOOLEAN,

  // klíčová slova - datové typy
  TOKEN_KW_TYPE_DOUBLE,
  TOKEN_KW_TYPE_INT,
  TOKEN_KW_TYPE_STRING,
  TOKEN_KW_TYPE_UNIT,

  // Identifikátory
  TOKEN_IDENTIFIER,
  TOKEN_LIT_INT,
  TOKEN_LIT_STRING,
  TOKEN_LIT_DOUBLE,

  // Matematické operátory
  TOKEN_OP_ASSIGN,
  TOKEN_OP_PLUS,
  TOKEN_OP_MINUS,
  TOKEN_OP_MUL,
  TOKEN_OP_DIV,
  TOKEN_OP_AND,
  TOKEN_OP_OR,

  // relační
  TOKEN_EQ,  // ==
  TOKEN_NEQ, // !=
  TOKEN_NOT,
  TOKEN_LT,  // <
  TOKEN_GT,  // >
  TOKEN_LTE, // <=
  TOKEN_GTE, // >=

  // odělovače
  TOKEN_LBRAC,     // (
  TOKEN_RBRAC,     // )
  TOKEN_COLON,     // : (PRO URČENÍ TYPU)
  TOKEN_COMMA,     // ,
  TOKEN_DOT,       // .
  TOKEN_SEMICOLON, // ;

  // řídíci znaky
  TOKEN_EOL,         // KONE ŘÁDKU
  TOKEN_EOF,         // KONEC SOUBORU
  TOKEN_ERROR,       // CHYBA
  TOKEN_BLOCK_START, // VSTUP DO BLOKU
  TOKEN_BLOCK_END,   // VÝSTUP Z BLOKU

  TOKEN_AT, //@
} TokenType;

typedef struct {
  TokenType type; // Typ tokenu
  union {
    int i_val;    // Hodnota celočíselného literálu (TOKEN_LIT_INT)
    double d_val; // Hodnota desetinného literálu (TOKEN_LIT_DOUBLE)
    char *s_val;  // Dynamický řetězec (TOKEN_IDENTIFIER, TOKEN_LIT_STRING)
  } attribute;
} Token;

// struktura pro TokenStream, který se předává parseru
typedef struct {
  Token *tokens; // Ukazatel na pole tokenů
  int length;    // Aktuální počet uložených tokenů
  int capacity;  // Alokovaná kapacita pole
} TokenStream;

// Načte a vrací následující token ze vstupu
Token get_next_token(void);

// Opakovaně volá get_next_token dokud nenarazí na TOKEN_EOF
int lexer(TokenStream *stream);

#endif