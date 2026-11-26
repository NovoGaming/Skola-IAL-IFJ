/*
 * Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Autor:   Samuel Zubák (xzubaks00)
 * AI: Při implementaci byla využita AI, a to Gemini pro (moduly pro/neon)
 * Využita byla především na code review a debugging, dále na pochopení zadání
 */
#ifndef EXPRESSION_H
#define EXPRESSION_H

#include "AST.h"
#include "lexer.h"

// Typ položky uložené na zásobníku precedenčního analyzátoru
typedef enum {
  ITEM_TERMINAL,     // Terminální symbol (token: operátor, operand, závorka,
                     // zarážka $)
  ITEM_NON_TERMINAL, // Zredukovaný výraz (E)
  ITEM_STOP_MARK     // Redukční zarážka (<) vložená při operaci SHIFT
} StackItemType;

// Samotná položka na zásobníku
typedef struct {
  StackItemType type; // Rozlišení terminál / neterminál / zarážka
  Token token;        // Token uložený v položce (pro ITEM_TERMINAL)
  int IsUnary;   // Příznak 1, pokud je token unárním operátorem (+/-), jinak 0
  ASTNode *node; // Podstrom výrazu (pouze pro non-terminál)
} StackItem;

// Dynamický zásobník pro výrazy
typedef struct {
  StackItem *items; // Dynamicky alokované pole položek
  int capacity;     // Aktuální kapacita zásobníku
  int top_index;    // Index vrcholového prvku (-1 značí prázdný zásobník)
} ExprStack;

/*
 * Inicializuje zásobník výrazů s počáteční kapacitou 16 položek.
 * Parametr s -> Ukazatel na ExprStack.
 */
void expr_stack_init(ExprStack *s);

/*
 * Vloží novou položku na vrchol zásobníku (při zaplnění zdvojnásobí kapacitu).
 * parametr s -> Ukazatel na zásobník.
 * parametr type -> Typ vkládané položky (terminál, neterminál, zarážka).
 * parametr token -> Hodnota tokenu (relevantní pro ITEM_TERMINAL).
 * parametr isUnary -> Příznak unárního operátoru (1 = unární, 0 = ostatní).
 * parametr *node -> odkaz na uzel
 */
void expr_stack_push(ExprStack *s, StackItemType type, Token token, int isUnary,
                     ASTNode *node);

/*
 * Odstraní vrcholovou položku ze zásobníku.
 * parametr s -> Ukazatel na zásobník.
 */
void expr_stack_pop(ExprStack *s);

/*
 * Uvolní alokovanou paměť zásobníku a vynuluje jeho stav.
 * parametr s -> Ukazatel na zásobník.
 */
void expr_stack_free(ExprStack *s);

/*
 * Posune proud tokenů v parseru o jeden prvek a vrátí nový aktuální token.
 * (advance) Implementováno v parser.c. Vrací nový aktuální token z proudu
 * tokenů.
 */
Token expr_get_next_token(void);

/*
 * Vrátí ukazatel na vrcholovou položku zásobníku LIBOVOLNÉHO typu.
 * parametr s -> Ukazatel na zásobník.
 * Vrací Ukazatel na vrcholový StackItem
 */
StackItem *expr_stack_top(ExprStack *s);

/*
 * Vyhledá a vrátí nejvyšší TERMINÁLNÍ symbol na zásobníku.
 * parametr s -> Ukazatel na zásobník.
 * Vrací ukazatel na nejvyšší TERMINÁLNÍ StackItem
 */
StackItem *expr_stack_top_terminal(ExprStack *s);

/*
 * Provede syntaktickou analýzu výrazu.
 * Čte tokeny z parseru až po dosažení tokenu nepatřícího do výrazu (např. EOL,
 * then, do....). parametr current_token -> Ukazatel na aktuální token parseru
 * Vrací odkaz na head node AST
 */
ASTNode *parse_expression(Token *current_token);

/*
 * Uvolní zbývající alokované zdroje a ukočí pomocí exit(num)
 * Implementováno v parser.c.
 * parametr num -> Návratový kód chyby
 */
_Noreturn void error_exit(int num);

/*
 * Funkce zkonteoluje typ dalšího token (bez sežrání)
 * Vrací typ přístího tokenu
 */
TokenType expr_peek_next_token(void);

/*
 * Zpracuje volání funkce ve tvaru id(arg1, arg2, ...) (volaná z expression.c).
 * Vrací ukazatel na nový uzel AST (AST_FUNC_CALL).
 */
ASTNode *parse_func_call(void);

#endif
