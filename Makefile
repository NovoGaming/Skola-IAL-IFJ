
build: # TODO


debug: CFLAGS += '-DDEBUG'
debug: build

test: CFLAGS += '-DDEBUG'
test: test_logger
	./test/test_logger

test_logger: test_logger.o logger.o
	$(CC) $(CFLAGS) $(LDFLAGS) $^ -o $@

%.o: %.c
	$(CC) $(CFLAGS) $^ -c -o $@


clean:
	rm test_logger logger.o test_logger.o

SOURCES = Src/Logger/logger.c Tests/test_logger.c

tidy:
	clang-format -i --style=LLVM $(SOURCES)
	clang-tidy $(SOURCES)
