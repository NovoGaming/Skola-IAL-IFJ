/*
 * Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Soubor:  AST.c
 * Autor:   Samuel Zubák (xzubaks00)
 */
#include "AST.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * Alokuje a vynuluje nový uzel AST a nastaví jeho typ
 * Parametr type -> typ vytvářeného uzlu
 * Vrací ukazatel na nový uzel, nebo NULL při chybě alokace
 */
static ASTNode *ast_alloc_node(ASTNodeType type) {
  ASTNode *node = calloc(1, sizeof(ASTNode));
  if (node == NULL)
    return NULL;

  node->type = type;
  return node;
}

/*
- Vytvoří kopii řetězce
- Parametr *str -> řetězec ke zkopírování
- Vrací ukazatel na kopii, nebo NULL při chybě
 */
static char *ast_strdup(const char *str) {
    if (str == NULL) {
        return NULL;
    }
    int len = strlen(str) + 1;  //+1 za '\0'
    char *copy = malloc(sizeof(char) * len);

    if (copy == NULL) {
        return NULL;
    }
    memcpy(copy, str, len);

    return copy;
}
