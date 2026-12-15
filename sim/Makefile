CXX ?= g++
FW_DIR = ../赛博鱼缸-S3-Zero-N8R8-离线烧录包-v0.19(1)/source/firmware/CyberAquariumC3
CXXFLAGS = -O3 -std=c++17 -Wall -Wextra -DAQUARIUM_HOST_SIM -I"$(FW_DIR)"

.PHONY: all test sdl clean

all: headless_regression

headless_regression: headless_regression.cpp
	$(CXX) $(CXXFLAGS) -o $@ $<

test: headless_regression
	./headless_regression

sdl: sdl2_viewer
	./sdl2_viewer

sdl2_viewer: sdl2_viewer.cpp
	$(CXX) $(CXXFLAGS) $$(sdl2-config --cflags) -o $@ $< $$(sdl2-config --libs)

clean:
	rm -f headless_regression sdl2_viewer
