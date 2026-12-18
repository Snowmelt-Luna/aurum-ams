CC = gcc
CFLAGS = -std=c11 -Wall -O2
OBJS = main.o cjson.o storage.o entities.o db.o account.o business.o http_server.o
TARGET = ams.exe

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS) -lws2_32

%.o: %.c common.h cjson.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

run: $(TARGET)
	./$(TARGET)
