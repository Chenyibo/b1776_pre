CC = clang
CFLAGS = -Wall -Wextra
SRC = $(wildcard *.c)
OBJ = $(SRC:.c=.o)
BIN = lofi

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f $(BIN) $(OBJ)
