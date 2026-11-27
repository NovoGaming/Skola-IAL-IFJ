#include "Common/SymTable/symtable.h"
#include "semantic.h"
#define MAX_NESTING 1024
typedef struct {
  int level;
  Symtab *symtabs[MAX_NESTING];
} symbol_vstack;

int vst_push(symbol_vstack *C);

void vst_restore(symbol_vstack *C, int lv);
// Operace nad symboly
// se = NULL: rezim hledani
// 	Najdi hodnotu v tabulkach (nejhlubsi nejdriv) a vrat hodnotu
// 	Pokud nenajdes, selzi
// se != NULL: rezim ukladani
// 	Pokud jiz existuje, selzi
// 	Pokud ne, uloz do nejhlubsi urovne

SymtabEntry *vst_operate(symbol_vstack *ctx, char *name, ASTNode *node,
                         char *newName);
