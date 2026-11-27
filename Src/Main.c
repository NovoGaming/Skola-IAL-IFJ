/*
* Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Autor:   Michal holoubek (x247006)
 */

#include "AST.h"
#include "codeGen.h"
#include "lexer.h"
#include "parser.h"
#include "semantic.h"
#include <stdio.h>
#include <stdlib.h>
// TODO: parser.h
/**
 *  Main function
 *  - controlls data flow
 *  - calls functions
 *  - manage pipeline
 */

int main(int argc, char **argv) {
  TokenStream tokstr;
  (void)lexer(&tokstr); // Returns 0 or exits
  ASTNode *nd = parse(&tokstr);
  char *mainfunc = checkSemantics(nd);
  generate_code(nd, mainfunc);
  ast_free(nd);
}
