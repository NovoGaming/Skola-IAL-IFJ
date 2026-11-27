<<<<<<< HEAD
#include "AST.h"
#if 0
typedef ASTNode SymtabEntry;

struct symtab;
//	Najdi leaf uzel stromu.
//	Pokud existuje, vrat ho.
//	Pokud neexistuje a "entry" != NULL,
//		uloz ho. // vrat NULL
//	Pokud neexistuje a "entry" == NULL,
//		vrat NULL.
SymtabEntry *symtab_access(struct symtab *table, char *name,
                           SymtabEntry *entry);

struct symtab *symtab_alloc();

//	Najdi uzel stromu, odstran ho a vrat jeho predchozi hodnotu (pro
// uvolneni)
SymtabEntry *symtab_remove(struct symtab *table, char *name);

// Uvolni vsechny uzly v tabulce; na polozky zavolej "entry_destructor"
void symtab_destruct(struct symtab *st,
                     void (*entry_destructor)(SymtabEntry *));
#endif

// Over obsah nebo spadni
char *checkSemantics(ASTNode *node);
=======
#include "../Common/AST/AST.h"


// Check AST tree and crash on fault
void checkSemantics(ASTNode *node);
>>>>>>> 120727975e8f914095faea471ee7e3c79d202724
