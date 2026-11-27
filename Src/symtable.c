/*
* Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Soubor:  BST.c
 * Autor:   Radovan Hrůza (xhruzar00)
 * IA: Pri implementaci byla použita IA pro objasnění zadání a specifických vlastností C kódu
 */

#include "symtable.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "BST.h"
#include "logger.h"


struct SYMTAB {
    Bst *symtab;
};

static void key_destructor(void* entry) {
    entry = NULL;
    return;
}

static int compare(const void* a, const void* b) {
    return strcmp((char*)a, (char*)b);
}

// Initializes symtables symtab structure for use
Symtab* symtab_init(void (*entry_destructor)(void*)) {
    Symtab* symtab = (Symtab*)malloc(sizeof(Symtab));
    if(symtab == NULL) {
        error_compilation("Symtab init: malloc failed");
    }
    symtab->symtab = BST_init(compare, entry_destructor, key_destructor);
    return symtab;
}

//	Najdi leaf uzel stromu.
//	Pokud existuje, vrat ho.
//	Pokud neexistuje a "entry" != NULL,
//		uloz ho.
//	Pokud neexistuje a "entry" == NULL,
//		vrat NULL.
SymtabEntry* symtab_access(Symtab* table,char* name,SymtabEntry* entry) {

    SymtabEntry* symtab_entry = (SymtabEntry*)BST_find(table->symtab, name);
    if (symtab_entry == NULL && entry != NULL) {
        BST_add(table->symtab, name, entry);
        return NULL;
    }
    return symtab_entry;
}


//	Najdi uzel stromu, odstran ho a vrat jeho predchozi hodnotu (pro uvolneni)
SymtabEntry* symtab_remove(Symtab *table, char* name) {
    return (SymtabEntry*) BST_remove(table->symtab, name);
}

// Uvolni vsechny uzly v tabulce; na polozky zavolej "entry_destructor"
// Use as free, remember to set Symtab to NULL after running this
void symtab_destruct(Symtab *table) {
    BST_destroy(table->symtab);
    free(table);
}
