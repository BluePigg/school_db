SRCS = main.c ds/*.c
main: $(SRCS)
	gcc -o main ${SRCS}
