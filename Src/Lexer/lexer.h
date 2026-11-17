#ifndef SCANNER_H
#define SCANNER_H

typedef enum {
//klíčová slova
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

//klíčová slova - datové typy
    TOKEN_KW_TYPE_DOUBLE,
    TOKEN_KW_TYPE_INT,
    TOKEN_KW_TYPE_STRING,
    TOKEN_KW_TYPE_UNIT,

//Identifikátory
    TOKEN_IDENTIFIER,
    TOKEN_LIT_INT,
    TOKEN_LIT_STRING,
    TOKEN_LIT_DOUBLE,
    TOKEN_LIT_UNIT,

//Matematické operátory
    TOKEN_OP_ASSIGN,
    TOKEN_OP_PLUS,
    TOKEN_OP_MINUS,
    TOKEN_OP_MUL,
    TOKEN_OP_DIV,
    
//relační
    TOKEN_EQ,   // ==
    TOKEN_NEQ,  // !=
    TOKEN_LT,   // < 
    TOKEN_GT,   // >
    TOKEN_LTE,  // <=
    TOKEN_GTE,  // >=

//odělovače
    TOKEN_LBRAC,    // (
    TOKEN_RBRAC,    // )
    TOKEN_COLON,    // : (PRO URČENÍ TYPU)
    TOKEN_COMMA,    // ,
    TOKEN_DOT,      // .
    TOKEN_SEMICOLON,// ;

//řídíci znaky
    TOKEN_EOL,          //KONE ŘÁDKU
    TOKEN_EOF,          //KONEC SOUBORU
    TOKEN_ERROR,        //CHYBA
    TOKEN_BLOCK_START,  //VSTUP DO BLOKU
    TOKEN_BLOCK_END,    //VÝSTUP Z BLOKU

    TOKEN_AT,           //@
}TokenType;

typedef struct{
    TokenType type; //typ tokenu
    union{
        int i_val;
        double d_val;       //název tokenu (v případě potřeby)
        char *s_val;
    }attribute;
} Token;

//struktura pro TokenStream
typedef struct{
    Token *tokens;
    int length;
    int capacity;
} TokenStream;

Token get_next_token();
int lexer(TokenStream* stream);

#endif