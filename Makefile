
# VYSTUPNI VERZE

VYSTUP_OBJ = src/logger.o src/lexer.o src/semantic.o src/AST.o src/codeGen.o

STRUKT_OBJ = Src/Logger/logger.o Src/Lexer/lexer.o Src/Semantic/semantic.o Src/Common/AST/AST.o Src/CodeGen/codeGen.o Tests/test_logger.o
STRUKT_SRC = Src/Logger/logger.c Tests/test_logger.c Src/Logger/logger.h 

build: OBJECTS=$(VYSTUP_OBJ)
build: construct


# STRUKTUROVANA VERZE
build-check: OBJECTS=$(STRUKT_OBJ)
build-check: SOURCES=$(STRUKT_SRC)
build-check: check debug

# SPOLECNE
construct: $(OBJECTS) Src/Main.o
	$(CC) $(CFLAGS) $^ -o compiler

# Seznam testu (makefile target, ne soubory!)
TESTS = test_logger

check:
	clang-format -i --style=LLVM $(SOURCES)
	clang-tidy $(SOURCES)

debug: CFLAGS += '-DDEBUG' '-g'
debug: construct

test: CFLAGS += '-DDEBUG' '-g'
test: build-check

test: $(TESTS)
	./test_logger

test_logger: Src/Logger/logger.o Tests/test_logger.o
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) $^ -c -o $@


CLEANUP=$(VYSTUP_OBJ)
CLEANUP += $(STRUKT_OBJ)
clean:
	rm $(CLEANUP) compiler Src/Main.o test_logger Tests/test_logger.o
