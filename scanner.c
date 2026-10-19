#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "scanner.h"

//structura pro n-dlouhý string
typedef struct{
    char *str;
    int length;
    int capacity;
}DynamicString;

//vytvoření stringu
int string_init(DynamicString *s){
    s->str = malloc(4);
    if(s->str == 0)
        return -1;  //kontrola mallocu

    s->capacity=4;
    s->str[0]='\0';
    s->length=0;        //vytvoření prázdného stringu

    return 0;
}

//přidání znaku do stringu
int string_add_character(DynamicString *s, char c){
    if(s->capacity <= s->length+1){  //kontrola dostatečné kapacity
        s->capacity = s->capacity*2;    //zvětšní kapacity v případě nedostatku
        char *string_temp = realloc(s->str, s->capacity);
        if (string_temp==NULL) {
            return -1;
        }
        s->str=string_temp;
    }

    s->str[s->length]=c;
    s->length++;        //přidání znaku
    s->str[s->length]='\0';     

    return 0;
}
