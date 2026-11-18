CC = gcc

CFLAGS = -Wall -Wextra -std=c11
CPPFLAGS = -ISrc/Logger
LDFLAGS =

TEST = Tests/test_logger

.PHONY: build debug test clean

build:
	@echo "Build target not configured yet"

debug: CFLAGS += -DDEBUG
debug: build

test: CFLAGS += -DDEBUG
test: $(TEST)
	./$(TEST)

$(TEST): Tests/test_logger.o Src/Logger/logger.o
	$(CC) $(LDFLAGS) $^ -o $@

Tests/%.o: Tests/%.c Src/Logger/logger.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

Src/Logger/%.o: Src/Logger/%.c Src/Logger/logger.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(TEST) Tests/*.o Src/Logger/*.o