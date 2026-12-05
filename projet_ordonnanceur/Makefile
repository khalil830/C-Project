CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -g
TARGET  = ordonnanceur
OBJS    = main.o process.o scheduler.o memory.o storage.o input.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $<

main.o:      main.c process.h scheduler.h memory.h storage.h input.h
process.o:   process.c process.h
scheduler.o: scheduler.c scheduler.h process.h
memory.o:    memory.c memory.h
storage.o:   storage.c storage.h process.h scheduler.h
input.o:     input.c input.h

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
