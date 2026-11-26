//
// Created by hruza on 18.11.2026.
//

#include "test_BST.h"

#include <stdio.h>
#include <stdlib.h>

#include "../Src/Common/BST_ADT/BST.h"

int cmp(const void *a,const void *b) {
    return (int*)a - (int*)b;
}

int test_BST() {

    Bst *tree = BST_init(cmp);
    if (tree == NULL) return 1;

    int fails = 0;

    int* keys = (int*)malloc(sizeof(int)*3);
    keys[0] = 1;
    fails += BST_add(tree, &keys[0], NULL);
    keys[1] = 2;
    fails += BST_add(tree, &keys[1], NULL);
    keys[2] = 3;
    fails += BST_add(tree, &keys[2], NULL);

    BST_find(tree, &keys[0]);

    return fails;
}
