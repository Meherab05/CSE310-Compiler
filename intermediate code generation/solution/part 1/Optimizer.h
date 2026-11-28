#pragma once
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>

using namespace std;

// Peephole optimizer to clean up redundant assembly instructions
inline void optimizeAssembly(const string& inputFile, const string& outputFile) {
    ifstream inFile(inputFile);
    if (!inFile.is_open()) return;

    vector<string> lines;
    string line;
    while (getline(inFile, line)) lines.push_back(line);
    inFile.close();

    // Helper: extracts instruction mnemonic and operands from a line
    auto parse = [](const string& line, string& mnemonic, string& op1, string& op2) {
        mnemonic = op1 = op2 = "";
        stringstream ss(line);
        ss >> mnemonic;

        string rest;
        getline(ss, rest);
        size_t commentPos = rest.find(';');
        if (commentPos != string::npos) rest = rest.substr(0, commentPos);

        size_t commaPos = rest.find(',');
        if (commaPos != string::npos) {
            stringstream s1(rest.substr(0, commaPos)), s2(rest.substr(commaPos + 1));
            s1 >> op1;
            s2 >> op2;
        } else {
            stringstream s1(rest);
            s1 >> op1;
        }
    };

    // Helper: returns label name if the line is a label definition (e.g. L0:)
    auto getLabelName = [](const string& line) -> string {
        stringstream ss(line);
        string token;
        ss >> token;
        if (!token.empty() && token.back() == ':') {
            return token.substr(0, token.size() - 1);
        }
        return "";
    };

    // Pass 1: Merge redundant consecutive labels (e.g., L1: L2:)
    for (size_t i = 0; i + 1 < lines.size(); i++) {
        string firstLabel = getLabelName(lines[i]);
        if (firstLabel.empty()) continue;

        for (size_t j = i + 1; j < lines.size() && !getLabelName(lines[j]).empty(); j++) {
            string aliasLabel = getLabelName(lines[j]);
            
            // Replace all references to aliasLabel with firstLabel
            for (auto& currentLine : lines) {
                string mnemonic, op1, op2;
                parse(currentLine, mnemonic, op1, op2);
                if (op1 == aliasLabel) {
                    size_t pos = currentLine.find(aliasLabel);
                    if (pos != string::npos) {
                        currentLine.replace(pos, aliasLabel.length(), firstLabel);
                    }
                }
            }
            // Comment out the redundant label
            lines[j] = "; " + lines[j];
        }
    }

    // Pass 2: Two-line sliding window peephole optimization
    ofstream outFile(outputFile);
    for (size_t i = 0; i < lines.size(); i++) {
        string mnemonic1, op1_line1, op2_line1;
        parse(lines[i], mnemonic1, op1_line1, op2_line1);

        // Pattern 2: ADD/SUB 0
        if ((mnemonic1 == "ADD" || mnemonic1 == "SUB") && op2_line1 == "0") {
            outFile << "; " << lines[i] << "\n";
            continue;
        }

        if (i + 1 < lines.size()) {
            string mnemonic2, op1_line2, op2_line2;
            parse(lines[i + 1], mnemonic2, op1_line2, op2_line2);

            // Pattern 1: PUSH and POP of same register
            if (mnemonic1 == "PUSH" && mnemonic2 == "POP" && op1_line1 == op1_line2 && !op1_line1.empty()) {
                outFile << "; " << lines[i] << "\n";
                outFile << "; " << lines[i + 1] << "\n";
                i++;
                continue;
            }

            // Pattern 3: Redundant MOV back and forth (MOV A, B followed by MOV B, A)
            if (mnemonic1 == "MOV" && mnemonic2 == "MOV" && op1_line1 == op2_line2 && op2_line1 == op1_line2 && !op1_line1.empty()) {
                outFile << lines[i] << "\n";
                outFile << "; " << lines[i + 1] << "\n";
                i++;
                continue;
            }

            // Pattern 4: Multiplying by 1 (MOV reg, 1 followed by MUL/IMUL reg)
            if (mnemonic1 == "MOV" && (mnemonic2 == "MUL" || mnemonic2 == "IMUL") && op2_line1 == "1" && op1_line1 == op1_line2) {
                outFile << "; " << lines[i] << "\n";
                outFile << "; " << lines[i + 1] << "\n";
                i++;
                continue;
            }
        }

        outFile << lines[i] << "\n";
    }
    outFile.close();
}
