//
// Created by hruza on 08.11.2026.
//

#include "BST.h"
#include "../../Logger/logger.h"

#include <stdio.h>
#include <stdlib.h>

typedef struct BST_Node {
    void* key;
    void* data;
    int height;
    struct BST_Node *left, *right;
}BST_Node;


struct BST {
    int (*compare)(const void* ,const void*);
    struct BST_Node* root;
};

//////////////////////////////////////////////////////////////
///                    inner functions                     ///
//////////////////////////////////////////////////////////////

static BST_Node* create_node(void* key, void* data) {
    if (key == NULL) {
        DEBUG_ERR("create_node: invalid key");
        return NULL;
    }

    BST_Node* new_node = (BST_Node*)malloc(sizeof(BST_Node));
    if (new_node == NULL) {
        DEBUG_ERR("create_node: malloc failed");
        return NULL;
    }

    new_node->key = key;
    new_node->data = data;
    new_node->height = 1;
    new_node->left = NULL;
    new_node->right = NULL;

    return new_node;
}


// recursive insert of node into existing tree.
//  root => tree with valid compare function pointer
//  node => node to be checked for insertion
//  key  => key of the new element
//  data => data of the new element
//
//  if element matching new elements key exists,
//  old elements data will be freed and replaced by new elements data!!!
//
static BST_Node* insert_node(const Bst* root, BST_Node* node, void* key, void* data) {
    if (root == NULL) {
        DEBUG_ERR("insert_node: no root");
        return NULL;
    }
    if (key == NULL) {
        DEBUG_ERR("insert_node: no key");
        return NULL;
    }

    if (node == NULL) {
        return create_node(key, data);
    }

    if (root->compare(key, node->key) < 0) {
        node->left = insert_node(root, node->left, key, data);
    } else {
        if (root->compare(key, node->key) > 0) {
            node->right = insert_node(root, node->right, key, data);
        } else {
            free(node->data);
            node->data = data;
        }
    }
    return node;
}





//////////////////////////////////////////////////////////////
///                         Init                           ///
//////////////////////////////////////////////////////////////

// Initializes your BST tree.
// int (*compare)(...) => function for comparing keys within this tree
//                      - if null init fails
Bst* BST_init(int (*compare)(const void* ,const void*)) {
    if (compare == NULL) {
        DEBUG_ERR("BST_init: missing compare function");
        return NULL;
    }

    Bst* bst;
    bst = (Bst*)malloc(sizeof(Bst));
    if (bst == NULL) {
        DEBUG_ERR("BST_init: malloc failed");
        return NULL;
    }
    bst->root = NULL;
    bst->compare = compare;

    return bst;
}

//////////////////////////////////////////////////////////////
///                 operational function                   ///
//////////////////////////////////////////////////////////////


// Adds new element to provided tree structure
//  tree => tree to which element should be added
//        - cannot be NULL
//  key => unique pointer to the key of the new element
//       - cannot be NULL
//       - if key value matches existing element, that elements data will be overwritten
//  data => pointer to data the element should store
int BST_add(Bst* tree, void* key, void* data) {
    if (tree == NULL) {
        DEBUG_ERR("BST_add: invalid tree");
        return -1;
    }
    if (key == NULL) {
        DEBUG_ERR("BST_add: no key");
        return -1;
    }
    if (tree->root == NULL) {
        tree->root = create_node(key, data);
        return 0;
    }
    tree->root = insert_node(tree, tree->root, key, data);
    return 0;
}

// Find element with specified key
//  tree => tree to be searched
//  key => elements key to find
//  return => pointer to found data/null if nothing found
void* BST_find(Bst* tree, void* key) {
    if (tree == NULL) {
        DEBUG_ERR("BST_find: invalid tree");
        return NULL;
    }
    if (key == NULL) {
        DEBUG_ERR("BST_find: no key");
        return NULL;
    }
    if (tree->root == NULL) {
        DEBUG_INFO("BST_find: no root node found");
        return NULL;
    }
    return NULL //TODO
}