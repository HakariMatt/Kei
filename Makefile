target = kei
LDFLAGS=-I/opt/homebrew/opt/icu4c@79/include -I./include -L/opt/homebrew/opt/icu4c@79/lib -licuuc
CFLAGS=-Wall -Wextra
SRC=src/main.c

all:
	cc $(SRC) -o $(target) $(CFLAGS) $(LDFLAGS)
