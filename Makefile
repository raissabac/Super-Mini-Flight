CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra

ifeq ($(OS),Windows_NT)
  LDFLAGS = -lglfw3 -lglu32 -lopengl32 -lgdi32
  EXT = .exe
else
  LDFLAGS = -lglfw -lGLU -lGL
  EXT =
endif

TARGETS = fase1$(EXT) fase2$(EXT)

all: $(TARGETS)

fase1$(EXT): fase1.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS)

fase2$(EXT): fase2.cpp
	$(CXX) $(CXXFLAGS) $< -o $@ $(LDFLAGS)

clean:
	rm -f $(TARGETS)

.PHONY: all clean