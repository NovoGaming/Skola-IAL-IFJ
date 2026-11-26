/*
 * Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Autor:   Samuel Zubák (xzubaks00)
 * AI: Při implementaci byla využita AI, a to Gemini pro (moduly pro/neon)
 * Využita byla především na code review a debugging, dále na pochopení zadání
 */

#ifndef PARSER_H
#define PARSER_H

#include "AST.h"
#include "lexer.h"

/*
 * Spustí syntaktickou analýzu a sestaví AST.
 * Parametr stream -> Ukazatel na naplněný TokenStream z lexeru.
 * Vrací ukazatel na kořen  (AST_PROGRAM)
 */
ASTNode *parse(TokenStream *stream);

/*
 * Zpracuje odsazený blok příkazů
 * Cyklus běží, dokud nenarazí na konec bloku nebo konec souboru
 */
ASTNode *parse_block(void);

#endif