#include "Lexer/lexer.h"
#include <stdio.h>
#include <stdlib.h>
// TODO: parser.h
extern int parse(TokenStream *stream);

/**
 *  Main function
 *  - controlls data flow
 *  - calls functions
 *  - manage pipeline
 */

int main(int argc, char **argv) {
  TokenStream tokstr;
  (void)lexer(&tokstr); // Returns 0 or exits
  (void)parse(&tokstr);
  // TODO:
  printf("Source code is valid.\r\n");
}
