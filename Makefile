# Makefile for the Mini Trading Platform
# Usage:
#   make            -> build both front-ends (terminal + web)
#   make terminal   -> build bin/trading       (console menu)
#   make web        -> build bin/trading_web    (browser UI)
#   make run        -> build then run the terminal app
#   make run-web    -> build then run the web server
#   make clean      -> remove build artifacts

CXX      := g++
CXXFLAGS := -std=c++17 -Wall -Wextra -Isrc
SRCDIR   := src
BINDIR   := bin
OBJDIR   := build

# Core classes shared by both front-ends (everything except the two mains).
CORE_SRC := $(filter-out $(SRCDIR)/main.cpp $(SRCDIR)/web_main.cpp,$(wildcard $(SRCDIR)/*.cpp))
CORE_OBJ := $(patsubst $(SRCDIR)/%.cpp,$(OBJDIR)/%.o,$(CORE_SRC))

TERMINAL := $(BINDIR)/trading
WEB      := $(BINDIR)/trading_web

all: terminal web

terminal: $(TERMINAL)
web: $(WEB)

$(TERMINAL): $(CORE_OBJ) $(OBJDIR)/main.o
	@mkdir -p $(BINDIR)
	$(CXX) $(CXXFLAGS) $^ -o $@

$(WEB): $(CORE_OBJ) $(OBJDIR)/web_main.o
	@mkdir -p $(BINDIR)
	$(CXX) $(CXXFLAGS) $^ -o $@ -lws2_32

$(OBJDIR)/%.o: $(SRCDIR)/%.cpp
	@mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: terminal
	./$(TERMINAL)

run-web: web
	./$(WEB)

clean:
	rm -rf $(OBJDIR) $(BINDIR)

.PHONY: all terminal web run run-web clean
