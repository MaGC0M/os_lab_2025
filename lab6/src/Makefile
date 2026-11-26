.RECIPEPREFIX := >

CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -O2 -pthread

.PHONY: all clean

all: client server

client: client.o liblab6.a
>$(CC) $(CFLAGS) client.o liblab6.a -o client

server: server.o liblab6.a
>$(CC) $(CFLAGS) server.o liblab6.a -o server

liblab6.a: lab6lib.o
>ar rcs liblab6.a lab6lib.o

client.o: client.c lab6lib.h
>$(CC) $(CFLAGS) -c client.c -o client.o

server.o: server.c lab6lib.h
>$(CC) $(CFLAGS) -c server.c -o server.o

lab6lib.o: lab6lib.c lab6lib.h
>$(CC) $(CFLAGS) -c lab6lib.c -o lab6lib.o

clean:
>rm -f client server client.o server.o lab6lib.o liblab6.a