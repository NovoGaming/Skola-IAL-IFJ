/*
 * Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Soubor:  BST.c
 * Autor:   Radovan Hrůza (xhruzar00)
 */

#include "BST.h"
#include "../../Logger/logger.h"

#include <stdio.h>
#include <stdlib.h>

// tree node structure
typedef struct BST_Node {
    void* key;
    void* data;
    int height;
    struct BST_Node *left, *right;
}BST_Node;

// tree header structure, it is exposed in BST.h
struct BST {
    int (*compare)(const void* ,const void*);
    void (*data_destructor)(void* entry);
    void (*key_destructor)(void* key);
    struct BST_Node* root;
};

//////////////////////////////////////////////////////////////
///                    inner functions                     ///
//////////////////////////////////////////////////////////////

// guess what! It creates a new node. Or terminates the whole program.
static BST_Node* create_node(void* key, void* data) {
    if (key == NULL) {
        DEBUG_ERR("create_node: invalid key");
        return NULL;
    }

    BST_Node* new_node = (BST_Node*)malloc(sizeof(BST_Node));
    if (new_node == NULL) {
        error_compilation("BST malloc failed");
    }

    new_node->key = key;
    new_node->data = data;
    new_node->height = 1;
    new_node->left = NULL;
    new_node->right = NULL;

    return new_node;
}

// returns nodes height
static int get_node_height(BST_Node* node) {
    return node == NULL ? 0 : node->height;
}

// Updates nodes height
static void balance_node_height(BST_Node* node) {
    int hl = get_node_height(node->left);
    int hr = get_node_height(node->right);
    if (hl > hr) {
        node->height = hl + 1;
    } else {
        node->height = hr + 1;
    }
}


// handle LL in balance (right rotation)
static BST_Node* LL_node_rotate(BST_Node* node) {
    BST_Node* child = node->left;
    BST_Node* leaf = child->right;

    child->right = node;
    node->left = leaf;

    balance_node_height(node);
    balance_node_height(child);

    return child;
}
// handle RR in balance (right rotation)
static BST_Node* RR_node_rotate(BST_Node* node) {
    BST_Node* child = node->right;
    BST_Node* leaf = child->left;

    child->left = node;
    node->right = leaf;

    balance_node_height(node);
    balance_node_height(child);

    return child;
}

// handle LR in balance (left-right rotation)
static BST_Node* LR_node_rotate(BST_Node* node) {
    node->left = RR_node_rotate(node->left);
    return LL_node_rotate(node);
}
// handle RL in balance (right-left rotation)
static BST_Node* RL_node_rotate(BST_Node* node) {
    node->right = LL_node_rotate(node->right);
    return RR_node_rotate(node);
}

//Balance function, takes subtree and balances it.
//return subtrees new root node
// REQUIRES subtrees height updated before running
static BST_Node* balance_node(BST_Node* node) {

    int balance = get_node_height(node->right) - get_node_height(node->left);
    if (balance > 1) {
        balance = get_node_height(node->right->right) - get_node_height(node->right->left);
        if (balance >= 0) {
            return RR_node_rotate(node);
        }else {
            return RL_node_rotate(node);
        }
    }
    if (balance < -1) {
        balance = get_node_height(node->left->right) - get_node_height(node->left->left);
        if (balance > 0) {
            return LR_node_rotate(node);
        }else {
            return LL_node_rotate(node);
        }
    }

    return node;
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

    if (node == NULL) {
        return create_node(key, data);
    }

    if (root->compare(key, node->key) < 0) {
        node->left = insert_node(root, node->left, key, data);
    } else {
        if (root->compare(key, node->key) > 0) {
            node->right = insert_node(root, node->right, key, data);
        } else {
            root->data_destructor(data);
            node->data = data;
        }
    }
    balance_node_height(node);
    return balance_node(node);
}

static BST_Node* find_node(const Bst* tree, BST_Node* node, void* key) {
    if (node == NULL) {
        return NULL;
    }
    const int cmp = tree->compare(key, node->key);
    if (cmp == 0) {
        return node;
    }
    if (cmp < 0) {
        return find_node(tree, node->left, key);
    }else {
        return find_node(tree, node->right, key);
    }
}

//Detaches minimum node
static BST_Node* detach_min_node(BST_Node* node, BST_Node** min_node)
{
    if (node->left == NULL) {
        *min_node = node;
        return node->right;
    }

    node->left = detach_min_node(node->left, min_node);

    balance_node_height(node);
    return balance_node(node);
}

static BST_Node* remove_node(const Bst* tree, BST_Node* node, void** data, void* key) {
    if (node == NULL) {
        return NULL;
    }
    const int cmp = tree->compare(key, node->key);
    if (cmp == 0) {
        *data = node->data;

        if (node->left == NULL && node->right == NULL) {
            tree->key_destructor(node->key);
            free(node);
            return NULL;
        }

        if (node->left == NULL || node->right == NULL) {
            BST_Node* child = (node->left != NULL) ? node->left : node->right;
            tree->key_destructor(node->key);
            free(node);
            return child;
        }

        BST_Node* donor_node = NULL;

        node->right = detach_min_node(node->right, &donor_node);

        tree->key_destructor(node->key);
        node->key = donor_node->key;
        node->data=donor_node->data;

        free(donor_node);
    }
    if (cmp < 0) {
        node->left = remove_node(tree, node->left, data, key);
    }
    if (cmp > 0) {
        node->right = remove_node(tree, node->right, data, key);
    }

    balance_node_height(node);
    return balance_node(node);
}

//destroy node, leave nothing behind
static void destroy_node(Bst* tree, BST_Node* node) {
    if (node == NULL) {
        return;
    }

    destroy_node(tree, node->left);
    destroy_node(tree, node->right);
    tree->key_destructor(node->key);
    tree->data_destructor(node->data);
    free(node);
}

//////////////////////////////////////////////////////////////
///                         Init                           ///
//////////////////////////////////////////////////////////////

// Initializes your BST tree.
// int (*compare)(...) => function for comparing keys within this tree
//                      - if null init fails
Bst* BST_init(int (*compare)(const void* ,const void*), void (*data_destructor)(void* entry), void (*key_destructor)(void* entry)) {
    if (compare == NULL) {
        DEBUG_ERR("BST_init: missing compare function");
        return NULL;
    }
    if (data_destructor == NULL) {
        DEBUG_ERR("BST_init: missing destructor");
        return NULL;
    }
    if (key_destructor == NULL) {
        DEBUG_ERR("BST_init: missing destructor");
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
    bst->data_destructor =  data_destructor;
    bst->key_destructor = key_destructor;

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

    BST_Node* node = find_node(tree, tree->root, key);

    return node == NULL ? NULL : node->data;
}

// Find element with specified key and remove it
//  tree => tree to be searched
//  key => elements key to find
//  return => pointer to removed elements data/null if nothing found/removed
void* BST_remove(Bst* tree, void* key) {
    if (tree == NULL) {
        DEBUG_ERR("BST_remove: invalid tree");
        return NULL;
    }
    if (key == NULL) {
        DEBUG_ERR("BST_remove: no key");
        return NULL;
    }
    if (tree->root == NULL) {
        DEBUG_INFO("BST_remove: no root node found");
        return NULL;
    }
    void* data = NULL;

    tree->root = remove_node(tree, tree->root, &data, key);

    return data;
}

void BST_destory(Bst* tree) {
    if (tree == NULL) {
        return;
    }

    destroy_node(tree, tree->root);
    free(tree);
}