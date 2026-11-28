#!/bin/bash

INPUT_FILE="${1:-test.c}"

if [ ! -f "venv/bin/antlr4" ]; then
    [ -d "venv" ] || python3 -m venv venv
    source venv/bin/activate
    pip install antlr4-tools
else
    source venv/bin/activate
fi

antlr4 -v 4.13.2 -Dlanguage=Cpp -visitor -no-listener CSubset.g4
g++ -std=c++17 -w -I/usr/local/include/antlr4-runtime *.cpp -L/usr/local/lib/ -lantlr4-runtime -pthread -o compiler.out
LD_LIBRARY_PATH=/usr/local/lib ./compiler.out "$INPUT_FILE"

# Find fasm executable
if command -v fasm &> /dev/null; then
    FASM_BIN="fasm"
elif [ -f "../fasm/fasm" ]; then
    FASM_BIN="../fasm/fasm"
elif [ -f "../fasm" ]; then
    FASM_BIN="../fasm"
elif [ -f "./fasm" ]; then
    FASM_BIN="./fasm"
else
    FASM_BIN="fasm"
fi

echo ""
echo "=== Assembling optimized_code.asm with FASM ==="
$FASM_BIN optimized_code.asm code

echo ""
echo "=== Output of Executable ==="
if [ -f "code" ]; then
    chmod +x code
    ./code || true
else
    echo "Assembly compilation failed or fasm was not found."
fi
