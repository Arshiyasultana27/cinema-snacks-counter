CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra
SRCS = src/server.c src/billing.c src/json_util.c

ifeq ($(OS),Windows_NT)
	TARGET = cinema_server.exe
	LDFLAGS = -lws2_32
else
	TARGET = cinema_server
	LDFLAGS =
endif

all: $(TARGET)

$(TARGET): $(SRCS) src/billing.h src/json_util.h
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET) 8080

cli: $(TARGET)
	./$(TARGET) --cli

clean:
	rm -f $(TARGET) *.obj *.o
