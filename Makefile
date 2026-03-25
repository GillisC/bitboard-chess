
CC = gcc
FLAGS =

all:
	$(CC) $(FLAGS) main.c -o main
	./main
