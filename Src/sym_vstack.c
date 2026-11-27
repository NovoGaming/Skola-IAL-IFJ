#include "sym_vstack.h"
#include "logger.h"
#include "semantic.h"
#include <stdlib.h>
#include <string.h>

// Destruktor VStack polozek
void SE_destruct(SymtabEntry *se) {
  free(se->name);
  free(se);
}

// Udelej dalsi virtualni uroven
int vst_push(symbol_vstack *C) {
  int lv = C->level++;
  C->symtabs[lv] = symtab_init((void (*)(void *))SE_destruct);
  return lv;
}

// Obnov uroven a uvolni prvky
void vst_restore(symbol_vstack *C, int lv) {
  DEBUG_INFO("restoring to level %i", lv);
  while (C->level > lv) {
    C->level--;
    DEBUG_INFO("restoring at %i:%p", C->level, C->symtabs[C->level]);
    symtab_destruct(C->symtabs[C->level]);
  }
}
// Operace nad symboly
// se = NULL: rezim hledani
// 	Najdi hodnotu v tabulkach (nejhlubsi nejdriv) a vrat hodnotu
// 	Pokud nenajdes, selzi
// se != NULL: rezim ukladani
// 	Pokud jiz existuje, selzi
// 	Pokud ne, uloz do nejhlubsi urovne

SymtabEntry *vst_operate(symbol_vstack *ctx, char *name, ASTNode *node,
                         char *newName) {
  DEBUG_INFO("operating over %s", name);
  SymtabEntry *e;
  for (int i = ctx->level - 1; i >= 0; i--) {
    e = symtab_access(ctx->symtabs[i], name, NULL);
    if (e != NULL) {
      if (node == NULL)
        return e;
      else
        error_redefined_symbol("symbol", name);
    }
  }
  if (node == NULL)
    error_missing_symbol("symbol", name);
  if (ctx->level <= 0) {
    error_compilation("Podtekl zasobnik symbolovych");
    return NULL;
  }
  e = malloc(sizeof(SymtabEntry));
  e->name = strdup(newName == NULL ? name : newName);
  e->node = node;
  symtab_access(ctx->symtabs[ctx->level - 1], name, e);
  return NULL;
}
