#include <iostream>
#include <fstream>
#include <string>
#include "antlr4-runtime.h"
#include "CSubsetLexer.h"
#include "CSubsetParser.h"
#include "CSubset.h"
#include "Optimizer.h"


using namespace antlr4;
using namespace std;

ofstream errorfile;
ofstream codefile;
ofstream optimized_codefile;
int main(int argc, const char* argv[]) {
    if (argc < 2) {
        cerr << "Usage: " << argv[0] << " <input_file>" << endl;
        return 1;
    }

    ifstream inputFile(argv[1]);
    if (!inputFile.is_open()) {
        cerr << "Error opening input file: " << argv[1] << endl;
        return 1;
    }
    

    ANTLRInputStream input(inputFile);
    CSubsetLexer lexer(&input);
    CommonTokenStream tokens(&lexer);
    CSubsetParser parser(&tokens);

    errorfile.open("error.txt");
    codefile.open("code.asm");
    codefile<<"format ELF executable 3\nentry main\nsegment readable writeable\n";


    CSubsetParser::StartContext* tree = parser.start();

    if (parser.getNumberOfSyntaxErrors() > 0) {
        cerr << "Syntax error(s) found. Aborting code generation." << endl;
        return 1;
    }

    CSubset visitor(&tokens);
    visitor.visitStart(tree);

    errorfile.close();
    codefile.close();

    optimizeAssembly("code.asm", "optimized_code.asm");

    cout << "Code generation completed." << endl;

    inputFile.close();
    return 0;
}
