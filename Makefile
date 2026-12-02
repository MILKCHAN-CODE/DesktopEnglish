.PHONY: all clean run

CC      = gcc
CXX     = g++
# Old MinGW.org headers hide ListView styles unless _WIN32_IE is set.
WINFLAGS = -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0601 -DWINVER=0x0601 -D_WIN32_IE=0x0600
CFLAGS  = -Wall -O2 -mwindows $(WINFLAGS) -I.
CXXFLAGS = -Wall -O2 -mwindows $(WINFLAGS) -I.
LDFLAGS = -mwindows -lgdi32 -lgdiplus -lcomctl32 -lcomdlg32 -lshell32 -ladvapi32 -lole32 -lstdc++ -luxtheme

SRCS   = helpers.c word_store.c scheduler.c desktop_embed.c render.c tray.c settings.c word_bank.c darkmode.c main.c
OBJS   = $(SRCS:%.c=build/%.o) build/bg_image.o build/resources.o
TARGET = DesktopWord.exe

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(OBJS) -o $(TARGET) $(LDFLAGS)

build/%.o: %.c main.h bg_image.h darkmode.h | build
	$(CC) -c $< -o $@ $(CFLAGS)

build/bg_image.o: bg_image.cpp bg_image.h | build
	$(CXX) -c $< -o $@ $(CXXFLAGS)

build/resources.o: resources.rc DesktopWord.exe.manifest | build
	windres $< build/resources.o

build:
ifeq ($(OS),Windows_NT)
	cmd /c if not exist build mkdir build
else
	mkdir -p build
endif

clean:
ifeq ($(OS),Windows_NT)
	cmd /c if exist build rmdir /s /q build
	cmd /c if exist $(TARGET) del /f /q $(TARGET)
else
	rm -rf build $(TARGET)
endif

run: $(TARGET)
	./$(TARGET)
