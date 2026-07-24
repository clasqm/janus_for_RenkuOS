CXX = g++
QT_CFLAGS = $(shell pkg-config --cflags Qt6Widgets)
QT_LIBS = $(shell pkg-config --libs Qt6Widgets)

CXXFLAGS = -O3 -march=native -Wall -Wextra -std=c++20 -Iinclude -fPIC $(QT_CFLAGS)
LDFLAGS = $(QT_LIBS)

TARGET = janus_c

OBJS = src/main.o src/janus_scanner.o src/janus_phash.o src/janus_linker.o src/janus_gui.o moc_janus_gui.o

all: $(TARGET)

moc_janus_gui.cpp: include/janus_gui.h
	/usr/lib/qt6/moc include/janus_gui.h -o moc_janus_gui.cpp

moc_janus_gui.o: moc_janus_gui.cpp
	$(CXX) $(CXXFLAGS) -c moc_janus_gui.cpp -o moc_janus_gui.o

src/%.o: src/%.cpp
	@mkdir -p src
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(TARGET) $(LDFLAGS)

clean:
	rm -f src/*.o moc_janus_gui.cpp moc_janus_gui.o $(TARGET)

.PHONY: all clean
