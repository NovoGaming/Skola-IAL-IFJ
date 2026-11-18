//
// Created by hruza on 18.11.2026.
//


#include "../Tests/test_logger.h"
#include "../Tests/test_BST.h"

int main () {
    int fails = 0;
    fails += test_logger();
    fails += test_BST();
    return fails;
}
