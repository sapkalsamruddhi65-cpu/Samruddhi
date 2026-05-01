# ── Makefile for Hybrid Inventory Manager ────────────────────
CXX     = g++
CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11
CXXFLAGS= -Wall -Wextra -std=c++17
TARGET  = inventory_manager

all: $(TARGET)

$(TARGET): main.cpp inventory.c inventory.h
	$(CXX) $(CXXFLAGS) -o $(TARGET) main.cpp inventory.c

clean:
	rm -f $(TARGET) inventory.dat

.PHONY: all clean
