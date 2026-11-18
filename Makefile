
# Seznam objektu, ktere se behem sestavy prekladace pouziji
OBJECTS=Src/Lexer/lexer.o Src/Semantic/semantic.o Src/Common/AST/AST.o Src/CodeGen/codeGen.o

# Seznam zdrojovych souboru, ktere se maji prohnat clang-format
SOURCES = Src/Logger/logger.c Tests/test_logger.c Src/Logger/logger.h 

# Seznam testu (makefile target, ne soubory!)
TESTS = test_logger

CC=gcc

build: $(OBJECTS) Src/Main.o
	$(CC) $(CFLAGS) $^ -o compiler

build-check: check build

check:
	clang-format -i --style=LLVM $(SOURCES)
	clang-tidy $(SOURCES)

debug: CFLAGS += '-DDEBUG'
debug: build

test: CFLAGS += '-DDEBUG'
test: $(TESTS)
	./test/test_logger

test_logger: test_logger.o logger.o
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) $^ -c -o $@


clean:
	rm $(OBJECTS) $(TESTS) compiler Src/Main.o


