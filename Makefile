# STRUKTUROVANA VERZE
# NEZAPOMEN PRED ODEVZDANIM NAHRADIT VYSTUPNI VERZI!

OBJECTS = Src/logger.o Src/lexer.o Src/semantic.o  Src/codeGen.o Src/parser.o Src/expression.o Src/AST.o Src/sym_vstack.o Src/Common/SymTable/symtable.o Src/Common/BST_ADT/BST.o

SOURCES = Src/codeGen.c Src/codeGen.h Src/semantic.h Src/semantic.c Src/Common/BST_ADT/BST.h Src/Common/BST_ADT/BST.c Src/lexer.h Src/parser.h Src/logger.c Src/logger.h Src/Common/types.h Src/Common/tokens.h Src/Main.c Src/AST.h Src/AST.c Src/sym_vstack.c Src/sym_vstack.h

#SOURCES = Src/CodeGen/codeGen.c Src/CodeGen/codeGen.h Src/Semantic/semantic.h Src/Semantic/semantic.c Src/Semantic/BST_ADT/BST.h Src/Semantic/BST_ADT/BST.c Src/expression.h Src/parser.c Src/parser.h Src/Logger/logger.c Src/Logger/logger.h Src/lexer.c Src/lexer.h Src/Common/AST/AST.h Src/Common/AST/AST.c Src/Common/types.h Src/Common/tokens.h Src/expression.c Src/Main.c Src/AST.h Src/AST.c
CFLAGS += '-DIMMEDIATE_ABORT' '-ISrc'

build: $(OBJECTS) Src/Main.o
	$(CC) $(CFLAGS) $^ -o compiler

debug: CFLAGS += '-DDEBUG' '-g'
debug: build

build-check: check debug

# Seznam testu (makefile target, ne soubory!)
TESTS = test_logger

check:
	clang-format -i --style=LLVM $(SOURCES)
	clang-tidy $(SOURCES)


test: check
test: CFLAGS += '-DDEBUG' '-g'
test: $(TESTS)
	valgrind ./test_logger

test_logger: Src/Logger/logger.o Tests/test_logger.o
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) $^ -c -o $@


clean:
	rm $(OBJECTS) compiler Src/Main.o test_logger Tests/test_logger.o
