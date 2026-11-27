/*
 * Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Soubor:  BST.h
 * Autor:   Radovan Hrůza (xhruzar00)
 */

#ifndef SKOLA_IAL_IFJ_BST_H
#define SKOLA_IAL_IFJ_BST_H

#endif // SKOLA_IAL_IFJ_BST_H

// tree header, no data shown/needed to the user
typedef struct BST Bst;

///////////////////////////////////
///         Functions           ///
///////////////////////////////////

// Initializes your BST tree.
// int (*compare)(...) => function for comparing keys within this tree
//                      - if null init fails
Bst *BST_init(int (*compare)(const void *, const void *),
              void (*entry_destructor)(void *entry),
              void (*key_destructor)(void *entry));

// Adds new element to provided tree structure
//  tree => tree to which element should be added
//        - cannot be NULL
//  key => unique pointer to the key of the new element
//       - cannot be NULL
//       - if key value matches existing element, that elements data will be
//       overwritten
//  data => pointer to data the element should store
int BST_add(Bst *tree, void *key, void *data);

// Find element with specified key
//  tree => tree to be searched
//  key => elements key to find
//  return => pointer to found data/null if nothing found
void *BST_find(Bst *tree, void *key);

// remove element with specified key
//  tree => tree in which element should be removed
//  key => elements key to be removed
//  return => pointer to removed elements data/null if nothing found/remove.
void *BST_remove(Bst *tree, void *key);

// Find element with specified key
//  tree => tree to be destroyed
void BST_destroy(Bst *tree);
