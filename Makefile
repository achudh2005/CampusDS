# CampusDS Makefile (MinGW-w64 GCC on Windows)

CC = gcc
CFLAGS = -Wall -Wextra -O2 -Iconfig -Ibackend
LDFLAGS = -lws2_32

VENDOR_OBJS = build/sqlite3.o build/cJSON.o

APP_SRCS = \
	backend/main.c \
	backend/server/server.c \
	backend/common/database.c \
	backend/common/utils.c \
	backend/student/student.c \
	backend/student/linkedlist.c \
	backend/student/hashtable.c \
	backend/booking/booking.c \
	backend/booking/queue.c \
	backend/service/service.c \
	backend/service/priorityqueue.c

TARGET = campusds.exe

all: dirs $(TARGET)

dirs:
	if not exist build mkdir build
	if not exist database mkdir database

build/sqlite3.o: backend/vendor/sqlite3.c backend/vendor/sqlite3.h
	$(CC) -c -O2 backend/vendor/sqlite3.c -o build/sqlite3.o

build/cJSON.o: backend/vendor/cJSON.c backend/vendor/cJSON.h
	$(CC) -c -O2 backend/vendor/cJSON.c -o build/cJSON.o

$(TARGET): $(VENDOR_OBJS) $(APP_SRCS)
	$(CC) $(CFLAGS) $(APP_SRCS) $(VENDOR_OBJS) -o $(TARGET) $(LDFLAGS)

test: dirs
	$(CC) $(CFLAGS) tests/test_linkedlist.c backend/student/linkedlist.c -o build/test_linkedlist.exe
	$(CC) $(CFLAGS) tests/test_hashtable.c backend/student/hashtable.c -o build/test_hashtable.exe
	$(CC) $(CFLAGS) tests/test_queue.c backend/booking/queue.c -o build/test_queue.exe
	$(CC) $(CFLAGS) tests/test_priorityqueue.c backend/service/priorityqueue.c -o build/test_priorityqueue.exe
	build/test_linkedlist.exe
	build/test_hashtable.exe
	build/test_queue.exe
	build/test_priorityqueue.exe

clean:
	if exist build rmdir /s /q build
	if exist $(TARGET) del /q $(TARGET)
	if exist campusds.pid del /q campusds.pid
