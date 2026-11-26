#include "lexer.h"
#include "AST.h"
#include "Semantic/semantic.h"
#include "parser.h"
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
  ASTNode * nd = parse(&tokstr);
  checkSemantics(nd);
  // TODO:
  printf("Source code is valid.\r\n");
}
