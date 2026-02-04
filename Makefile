CC = clang
CFLAGS = -Wall -Wextra
SRC = $(wildcard *.c)
OBJ = $(SRC:.c=.o)
BIN = lofi
LDFLAGS = -lcurl -lncurses

all: $(BIN)

$(BIN): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	rm -f $(BIN) $(OBJ)
