#include <iso646.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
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

TokenType is_token_kw(char* str){   //funkce kontrolující zda se jedná o keyword
    if (strcmp(str,"def")==0) return TOKEN_KW_DEF;
    if (strcmp(str,"do")==0) return TOKEN_KW_DO;
    if (strcmp(str,"else")==0) return TOKEN_KW_ELSE;
    if (strcmp(str,"if")==0) return TOKEN_KW_IF;
    if (strcmp(str,"import")==0) return TOKEN_KW_IMPORT;
    if (strcmp(str,"return")==0) return TOKEN_KW_RETURN;
    if (strcmp(str,"then")==0) return TOKEN_KW_THEN;
    if (strcmp(str,"var")==0) return TOKEN_KW_VAR;
    if (strcmp(str,"val")==0) return TOKEN_KW_VAL;
    if (strcmp(str,"while")==0) return TOKEN_KW_WHILE;
    return TOKEN_IDENTIFIER;
}

Token get_next_token(){
    int c = fgetc(stdin);
    static int bracket = 0;
    static int start_of_line = 1;
    static int block_stack[100];
    static int block_top = 0;
    static int space_count = 0;

   if (start_of_line > 0 && bracket == 0) {
        
        if (start_of_line == 1) {
            space_count = 0;
            while (c == ' ') {
                space_count++;
                c = fgetc(stdin);
            }
            
            if (c == '\t') {
                fprintf(stderr, "Lexikalni chyba 1: Tabulator v odsazeni\n");
                exit(1);
            }

            if (c != '\n' && c != EOF && c != '/') {

                if (space_count < block_stack[block_top]) {
                    int valid = 0;
                    for (int i = 0; i <= block_top; i++) {
                        if (block_stack[i] == space_count) valid = 1;
                    }
                    if (!valid) {
                        fprintf(stderr, "Lexikalni chyba 1: Neplatna uroven odsazeni\n");
                        exit(1);
                    }
                }
                start_of_line = 2; 
            }
        }

        if (start_of_line == 2) {
            if (space_count > block_stack[block_top]) {
                block_top++;
                block_stack[block_top] = space_count;
                start_of_line = 0;
                ungetc(c, stdin);
                
                Token token;
                token.type = TOKEN_BLOCK_START;
                return token;
                
            } else if (space_count < block_stack[block_top]) {
                block_top--;
                ungetc(c, stdin);
            
                Token token;
                token.type = TOKEN_BLOCK_END;
                return token; 
                
            } else {
                start_of_line = 0; 
            }
        }

    } else {          
        while (isspace(c) && c != '\n') {            
            c = fgetc(stdin);
        }
    }
    if (isalpha(c) || c == '_') {
        DynamicString word;
        if (string_init(&word)!=0) {
            fprintf(stderr, "Cyba 99:Chyba alkoace paměti");
            exit(99);
        }

        while (isalnum(c) || c == '_') {
            string_add_character(&word, c);
            c=fgetc(stdin);
        }ungetc(c, stdin);
        Token token;
        token.type = is_token_kw(word.str);
        token.attribute.s_val = word.str;
        return token;
        
    
    }else if (isdigit(c)) {         //čtení čísla
        int is_double = 0;
        DynamicString word;
        if (string_init(&word)!=0) {
            fprintf(stderr, "Cyba 99:Chyba alkoace paměti");
            exit(99);
        }

        while (isdigit(c) || c =='.' || c=='_' || c=='e' || c=='E') {
            
            if (c=='_') {
                c = fgetc(stdin);
                continue;
            }

            if (c=='.' && is_double != 0) {
                ungetc(c, stdin);
                Token token;
                token.type = TOKEN_TYPE_DOUBLE;
                char* end;
                token.attribute.d_val=strtod(word.str, &end);
                return token;
            }

            if (c=='.') {
                is_double++;
            }

            if (c=='e' || c=='E') {
                is_double = 1;
                string_add_character(&word, c);
                c=fgetc(stdin);

                if (c=='+' || c=='-') {
                    string_add_character(&word, c);
                    c=fgetc(stdin);
                }

                if (!isdigit(c)) {
                    fprintf(stderr,"Lexikální chyba 1:nepllatný exponent \n");   
                    exit(1);
                }
                continue;
            }

            string_add_character(&word, c);
            c=fgetc(stdin);
        }ungetc(c, stdin);

        if (is_double !=0) {
                Token token;
                token.type = TOKEN_TYPE_DOUBLE;
                char* end;
                token.attribute.d_val=strtod(word.str, &end);
                return token;
        }

        Token token;
        token.type = TOKEN_TYPE_INT;
        token.attribute.i_val = atoi(word.str);
        return token;



    }else if (c == '"') {           //čtení stringů
        DynamicString word;
        if (string_init(&word)!=0) {
            fprintf(stderr, "Cyba 99: Chyba alkoace paměti");
            exit(99);
        }

        c = fgetc(stdin);

        if (c == '"') {             
            c = fgetc(stdin);
            if (c != '"') {         //větev pro prázdný string
                ungetc(c, stdin);
                Token token;
                token.type = TOKEN_TYPE_STRING;
                token.attribute.s_val=word.str;
                return token;
            }

            c = fgetc(stdin);
            int quot=0;
            while (1) {
                if (c=='"') {       //větev pro víceřádkový string
                    quot++;

                    if (quot>2) {
                        Token token;
                        token.type = TOKEN_TYPE_STRING;
                        token.attribute.s_val=word.str;
                        return token;
                    }

                }else {
                    for (int i = 0; i<quot; i++) {
                        string_add_character(&word, '"');
                    }
                    quot = 0;
                    string_add_character(&word, c);
                }
                c=fgetc(stdin);
            }

        }else {
            while (c!='"') {       //Větev pro jednořádkový string
                if (c=='\n'||c==EOF) {
                    fprintf(stderr, "Lexikální chyba 1: Jednořádkový string obsahuje EOL/EOF\n");
                    exit(1);
                }
                if (c=='\\') {
                    c=fgetc(stdin);
                    switch (c) {
                        case '\\':
                            string_add_character(&word, '\\');
                            break;
                        case '"':
                            string_add_character(&word, '"');
                            break;
                        case 'n':
                            string_add_character(&word, '\n');
                            break;
                        case 'r':
                            string_add_character(&word, '\r');
                            break;
                        case 't':
                            string_add_character(&word, '\t');
                            break;
                        default:
                            fprintf(stderr, "Lexikální chyba 1: Nepodporovaná escape sekvence\n");
                            exit(1);
                            break;
                    }
                }else {
                    string_add_character(&word, c);
                }
                c=fgetc(stdin);
            }
            Token token;
            token.type = TOKEN_TYPE_STRING;
            token.attribute.s_val=word.str;
            return token;
        }



    }else {                         //speciální znaky
        Token token;
        switch (c) {
            case '=':
                c = fgetc(stdin);

                if (c=='=') {
                    token.type = TOKEN_EQ;
                    return token;
                }
                ungetc(c, stdin);
                token.type = TOKEN_OP_ASSIGN;
                return token;

            case '+':
                token.type = TOKEN_OP_PLUS;
                return token;

            case '-':
                token.type = TOKEN_OP_MINUS;
                return token;

            case '*':
                token.type = TOKEN_OP_MUL;
                return token;

            case '/':
                c = fgetc(stdin);
                int star = 0;
                int new_line = 0;

                if (c=='/') {
                    while (c!='\n' && c!=EOF) {
                        c = fgetc(stdin);
                    }
                    start_of_line = 1;
                    token.type = TOKEN_EOL;
                    return token;
                }else if (c=='*') {
                    star++;
                    while (star>0) {
                        c = fgetc(stdin);
                        switch (c) {

                            case '/':
                                c = fgetc(stdin);
                                if (c=='*') {
                                    star++;
                                }else {
                                    ungetc(c, stdin);
                                }
                                break;

                            case '*':
                                c = fgetc(stdin);
                                if (c=='/') {
                                    star--;
                                }else {
                                    ungetc(c, stdin);
                                }
                                break;

                            case '\n':
                                new_line++;
                                break;

                            case EOF:
                                fprintf(stderr, "Lexikalni chyba 1: Neukonceny blokovy komentar\n");
                                exit(1);
                        }
                    }
                    if (new_line > 0) {
                        start_of_line = 1;
                        token.type = TOKEN_EOL;
                        return token;
                    }else {
                        return get_next_token();
                    }
                }
                ungetc(c, stdin);
                token.type = TOKEN_OP_DIV;
                return token;

            case '<':
                c = fgetc(stdin);
                if (c=='=') {
                    token.type = TOKEN_LTE;
                    return token;
                }ungetc(c, stdin);
                token.type = TOKEN_LT;
                return token;

            case '>':
                c = fgetc(stdin);
                if (c=='=') {
                    token.type = TOKEN_GTE;
                    return token;
                }ungetc(c, stdin);
                token.type = TOKEN_GT;
                return token;

            case '(':
                bracket++;
                token.type = TOKEN_LBRAC;
                return token;
            
            case ')':
                bracket--;
                token.type = TOKEN_RBRAC;
                return token;
            
            case ':':
                token.type = TOKEN_COLON;
                return token;
            
            case ',':
                token.type = TOKEN_COMMA;
                return token;
            
            case '.':
                token.type = TOKEN_DOT;
                return token;
            
            case '!':
                c = fgetc(stdin);
                if (c=='=') {
                    token.type = TOKEN_NEQ;
                    return token;
                }ungetc(c, stdin);
                    fprintf(stderr, "Lexikální chyba 1:Neplatný znak\n");
                    exit(1);

            case EOF:
                token.type = TOKEN_EOF;
                return token;
            
                case '\n':
                start_of_line = 1;
                token.type = TOKEN_EOL;
                return token;
            
                default:
                fprintf(stderr, "Lexikalni chyba 1: Neznamy znak '%c'\n", c);
                exit(1);
        }
    
    }
    Token end;
    end.type = TOKEN_EOF;
    return end;
}
