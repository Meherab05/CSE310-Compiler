#!/bin/bash
flex lexer.l
g++ -g -Wall -std=c++17 -fsanitize=address lex.yy.c -o scanner
