/*
 * Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Soubor:  parser.h
 * Autor:   Samuel Zubák (xzubaks00)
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

ASTNode *parse_block(void);

#endif