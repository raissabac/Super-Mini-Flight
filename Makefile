CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra

ifeq ($(OS),Windows_NT)
  LDFLAGS = -lglfw3 -lglu32 -lopengl32 -lgdi32
  EXT = .exe
else
  LDFLAGS = -lglfw -lGLU -lGL
  EXT =
endif

SRCS = src/main.cpp src/Aviao.cpp src/Camera.cpp src/Planeta.cpp src/MapaAltura.cpp src/Cenario.cpp src/Textura.cpp src/Simulador.cpp
HDRS = src/Vec3.hpp src/Aviao.hpp src/Camera.hpp src/Planeta.hpp src/MapaAltura.hpp src/Cenario.hpp src/Textura.hpp src/Simulador.hpp
TARGET = simulador$(EXT)

all: $(TARGET)

$(TARGET): $(SRCS) $(HDRS)
	$(CXX) $(CXXFLAGS) -Isrc $(SRCS) -o $@ $(LDFLAGS)

clean:
	rm -f $(TARGET)

.PHONY: all clean
