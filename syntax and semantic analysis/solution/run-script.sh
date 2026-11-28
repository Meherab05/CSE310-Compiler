#!/bin/bash

if [ ! -f "venv/bin/antlr4" ]; then
    [ -d "venv" ] || python3 -m venv venv
    source venv/bin/activate
    pip install antlr4-tools
else
    source venv/bin/activate
fi
antlr4 -v 4.13.2 -Dlanguage=Cpp -visitor -no-listener CSubset.g4
g++ -std=c++17 -w -I/usr/local/include/antlr4-runtime *.cpp -L/usr/local/lib/ -lantlr4-runtime -pthread -o compiler.out
LD_LIBRARY_PATH=/usr/local/lib ./compiler.out "$1"
