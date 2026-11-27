# VYSTUPNI VERZE

OBJECTS = src/logger.o src/lexer.o src/semantic.o src/AST.o src/codeGen.o src/parser.o src/expression.o src/BST.o src/codeGen.o src/semantic.o src/sym_vstack.o src/symtable.o
SOURCES = src/logger.c Tests/test_logger.c src/logger.h 


build: CFLAGS += '-DIMMEDIATE_ABORT'
build: $(OBJECTS) src/Main.o
	$(CC) $(CFLAGS) $^ -o compiler

debug: CFLAGS += '-DDEBUG' '-g'
debug: build

build-check: check debug
# Seznam testu (makefile target, ne soubory!)
TESTS = test_logger

check:
	clang-format -i --style=LLVM $(SOURCES)
	clang-tidy $(SOURCES)


test: build-check
test: $(TESTS)
	valgrind ./test_logger

test_logger: Src/Logger/logger.o Tests/test_logger.o
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) $^ -c -o $@


clean:
	rm $(OBJECTS) compiler Src/Main.o test_logger Tests/test_logger.o
