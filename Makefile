CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -Werror -pedantic -O2 -MMD -MP

SRC_DIR = src
BIN_DIR = bin
TARGET = $(BIN_DIR)/ifj26

SRCS = $(wildcard $(SRC_DIR)/*.c)
OBJS = $(patsubst $(SRC_DIR)/%.c, $(BIN_DIR)/%.o, $(SRCS))
DEPS = $(OBJS:.o=.d)

.PHONY: all build run test clean

all: build

build: $(TARGET)

run: build
	./$(TARGET) $(ARGS)

$(TARGET): $(OBJS) | $(BIN_DIR)
ifeq ($(strip $(SRCS)),)
	@echo "V adresáři $(SRC_DIR)/ zatím nebyly nalezeny žádné zdrojové soubory (*.c)."
else
	$(CC) $(CFLAGS) $^ -o $@ -lm
endif

$(BIN_DIR)/%.o: $(SRC_DIR)/%.c | $(BIN_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

# Automatické načtení závislostí z .d souborů (pro hlavičkové soubory)
-include $(DEPS)

test: build
	@if [ -f tests/test.sh ]; then \
		chmod +x tests/test.sh && ./tests/test.sh; \
	else \
		echo "Testovací skript tests/test.sh zatím nebyl nalezen."; \
	fi

clean:
	rm -rf $(BIN_DIR)
