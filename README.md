# CSE 310 - Compiler Sessional

Lab assignments for CSE 310 (Compiler Sessional). Together they build up a compiler for a subset of C, from symbol table management to x86 assembly generation.

Each folder contains a `spec` and a `solution` directory.

## Assignments

- **[symbol table](symbol%20table/)** — Hash-based symbol table with nested scopes in [C++](symbol%20table/solution/main.cpp) ([spec](symbol%20table/spec/SymbolTableSpec.pdf)).
- **[lexical analysis](lexical%20analysis/)** — Flex-based [lexical analyzer](lexical%20analysis/solution/lexer.l) integrated with the [symbol table](lexical%20analysis/solution/SymbolTable.cpp) ([spec](lexical%20analysis/spec/Assignment%20on%20Lexical%20Analysis.pdf)).
- **[syntax and semantic analysis](syntax%20and%20semantic%20analysis/)** — Parser and semantic analyzer using [ANTLR4](syntax%20and%20semantic%20analysis/solution/CSubset.g4) and [C++](syntax%20and%20semantic%20analysis/solution/CSubset.h) ([spec](syntax%20and%20semantic%20analysis/spec/AntlrSpec.pdf)).
- **[intermediate code generation](intermediate%20code%20generation/)** — 8086/x86 assembly code generator and peephole optimizer, split into [part 1](intermediate%20code%20generation/solution/part%201/) and [final](intermediate%20code%20generation/solution/final/) ([spec](intermediate%20code%20generation/spec/CSE_310_Januay_2026_ICG_Spec.pdf)).
