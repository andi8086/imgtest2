all: test

CFLAGS += $(shell pkg-config --cflags gtk4)
LDFLAGS += $(shell pkg-config --libs gtk4)
LDFLAGS += -lm -g
CFLAGS += -g


%.o: %.c
	gcc -c $(CFLAGS) -o $@ $<

test: main.o bitmap.o poly.o
	gcc $(LDFLAGS) -o $@ $^
