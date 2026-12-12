CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c11 -I. -IC:/raylib/raylib/src
LDFLAGS_EXTRA = -LC:/raylib/raylib/src

SRC = $(wildcard *.c)
TARGET = penitencia

ifeq ($(OS),Windows_NT)
	EXT = .exe
	LIBS = -lraylib -lopengl32 -lgdi32 -lwinmm
	CLEAN_CMD = if exist $(TARGET)$(EXT) del /Q $(TARGET)$(EXT)
else
	EXT =
	LIBS = -lraylib -lGL -lm -lpthread -ldl -lrt -lX11
	CLEAN_CMD = rm -f $(TARGET)$(EXT)
endif

OUT = $(TARGET)$(EXT)

all: $(OUT)

$(OUT): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(OUT) $(LDFLAGS_EXTRA) $(LIBS)

run: $(OUT)
	./$(OUT)

clean:
	$(CLEAN_CMD)

.PHONY: all run clean