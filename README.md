# CSE 310 - Compiler Sessional

Lab assignments for CSE 310 (Compiler Sessional). Together they build up a compiler for a subset of C, from symbol table management to x86 assembly generation.


## Assignments

- **[symbol table](symbol%20table/)** — Hash-based symbol table with nested scopes.
- **[lexical analysis](lexical%20analysis/)** — Flex-based [lexical analyzer](lexical%20analysis/solution/lexer.l) integrated with the [symbol table](lexical%20analysis/solution/SymbolTable.cpp).
- **[syntax and semantic analysis](syntax%20and%20semantic%20analysis/)** — Parser and semantic analyzer using [ANTLR4](syntax%20and%20semantic%20analysis/solution/CSubset.g4) and [C++](syntax%20and%20semantic%20analysis/solution/CSubset.h).
- **[intermediate code generation](intermediate%20code%20generation/)** — x86 assembly code generator and peephole optimizer.
