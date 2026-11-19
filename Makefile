# STRUKTUROVANA VERZE
# NEZAPOMEN PRED ODEVZDANIM NAHRADIT VYSTUPNI VERZI!

OBJECTS = Src/Logger/logger.o Src/Lexer/lexer.o Src/Semantic/semantic.o Src/Common/AST/AST.o Src/CodeGen/codeGen.o Tests/test_logger.o Src/parser.o Src/expression.o
SOURCES = Src/Logger/logger.c Tests/test_logger.c Src/Logger/logger.h 

CFLAGS += '-DIMMEDIATE_ABORT'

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
