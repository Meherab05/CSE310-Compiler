#pragma once
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>

using namespace std;

struct Instruction {
    string raw;
    string mnemonic;
    string op1;
    string op2;
};

inline bool isRegister(const string& s) {
    return s == "EAX" || s == "EBX" || s == "ECX" || s == "EDX" ||
           s == "ESI" || s == "EDI" || s == "ESP" || s == "EBP";
}

inline bool isImmediateOrReg(const string& s) {
    if (s.empty()) return false;
    if (isRegister(s)) return true;
    return s.find('[') == string::npos;
}

inline bool isInstructionLine(const string& l) {
    size_t first = l.find_first_not_of(" \t");
    if (first == string::npos) return false;
    string s = l.substr(first);
    return !s.empty() && s[0] != ';' && s.back() != ':';
}

inline Instruction parseLine(const string& l) {
    Instruction inst;
    inst.raw = l;
    stringstream ss(l);
    ss >> inst.mnemonic;

    string rest;
    getline(ss, rest);
    size_t commentPos = rest.find(';');
    if (commentPos != string::npos) rest = rest.substr(0, commentPos);

    size_t commaPos = rest.find(',');
    if (commaPos != string::npos) {
        stringstream s1(rest.substr(0, commaPos)), s2(rest.substr(commaPos + 1));
        s1 >> inst.op1;
        s2 >> inst.op2;
    } else {
        stringstream s1(rest);
        s1 >> inst.op1;
    }
    return inst;
}

inline string getLabelName(const string& l) {
    stringstream ss(l);
    string token;
    ss >> token;
    if (!token.empty() && token.back() == ':') {
        return token.substr(0, token.size() - 1);
    }
    return "";
}

inline int findNextInstruction(const vector<string>& lines, size_t start) {
    for (size_t k = start; k < lines.size(); k++) {
        size_t first = lines[k].find_first_not_of(" \t");
        if (first == string::npos) continue;
        string s = lines[k].substr(first);
        if (s.empty() || s[0] == ';') continue;
        if (s.back() == ':') return -1;
        return static_cast<int>(k);
    }
    return -1;
}

inline vector<int> getNextInstructions(const vector<string>& lines, size_t start, int count) {
    vector<int> indices;
    int current = static_cast<int>(start);
    for (int k = 0; k < count; k++) {
        int nextIdx = findNextInstruction(lines, current + 1);
        if (nextIdx == -1) return {};
        indices.push_back(nextIdx);
        current = nextIdx;
    }
    return indices;
}

inline void commentOut(vector<string>& lines, const vector<int>& indices) {
    for (int idx : indices) {
        if (idx >= 0 && static_cast<size_t>(idx) < lines.size()) {
            lines[idx] = "; " + lines[idx];
        }
    }
}

inline void mergeRedundantLabels(vector<string>& lines) {
    for (size_t i = 0; i + 1 < lines.size(); i++) {
        string firstLabel = getLabelName(lines[i]);
        if (firstLabel.empty() || firstLabel[0] != 'L') continue;

        for (size_t j = i + 1; j < lines.size(); j++) {
            if (isInstructionLine(lines[j])) break;

            string aliasLabel = getLabelName(lines[j]);
            if (aliasLabel.empty() || aliasLabel[0] != 'L') continue;

            for (auto& line : lines) {
                Instruction inst = parseLine(line);
                if (inst.op1 == aliasLabel) {
                    size_t pos = line.find(aliasLabel);
                    if (pos != string::npos) {
                        line.replace(pos, aliasLabel.length(), firstLabel);
                    }
                }
            }
            lines[j] = "; " + lines[j];
        }
    }
}

inline bool runPeepholePass(vector<string>& lines) {
    bool changed = false;

    for (size_t i = 0; i < lines.size(); i++) {
        if (!isInstructionLine(lines[i])) continue;

        Instruction inst1 = parseLine(lines[i]);

        if ((inst1.mnemonic == "ADD" || inst1.mnemonic == "SUB") && inst1.op2 == "0") {
            commentOut(lines, {static_cast<int>(i)});
            changed = true;
            continue;
        }

        if (inst1.mnemonic == "IMUL" && inst1.op2 == "1") {
            commentOut(lines, {static_cast<int>(i)});
            changed = true;
            continue;
        }

        auto next1 = getNextInstructions(lines, i, 1);
        if (next1.empty()) continue;
        int idx2 = next1[0];
        Instruction inst2 = parseLine(lines[idx2]);

        if (inst1.mnemonic == "SUB" && inst1.op1 == "ESP" &&
            inst2.mnemonic == "ADD" && inst2.op1 == "ESP" && inst1.op2 == inst2.op2) {
            commentOut(lines, {static_cast<int>(i), idx2});
            changed = true;
            continue;
        }

        if (inst1.mnemonic == "PUSH" && inst2.mnemonic == "POP" &&
            inst1.op1 == inst2.op1 && !inst1.op1.empty()) {
            commentOut(lines, {static_cast<int>(i), idx2});
            changed = true;
            continue;
        }

        if (inst1.mnemonic == "MOV" && inst2.mnemonic == "MOV" &&
            inst1.op1 == inst2.op2 && isRegister(inst1.op1) && isRegister(inst2.op1) &&
            inst1.op1 != inst2.op1 && isImmediateOrReg(inst1.op2)) {
            lines[idx2] = "\tMOV " + inst2.op1 + ", " + inst1.op2;
            changed = true;
            continue;
        }

        if (inst1.mnemonic == "MOV" && inst2.mnemonic == "MOV" &&
            inst1.op1 == inst2.op2 && inst1.op2 == inst2.op1 && !inst1.op1.empty()) {
            commentOut(lines, {idx2});
            changed = true;
            continue;
        }

        if (inst1.mnemonic == "MOV" && (inst2.mnemonic == "ADD" || inst2.mnemonic == "SUB") &&
            inst1.op2 == "0" && inst2.op2 == inst1.op1) {
            commentOut(lines, {static_cast<int>(i), idx2});
            changed = true;
            continue;
        }

        if (inst1.mnemonic == "MOV" && inst2.mnemonic == "IMUL" &&
            inst1.op2 == "1" && inst2.op2 == inst1.op1) {
            commentOut(lines, {static_cast<int>(i), idx2});
            changed = true;
            continue;
        }

        auto next4 = getNextInstructions(lines, i, 4);
        if (next4.size() == 4) {
            Instruction inst3 = parseLine(lines[next4[1]]);
            Instruction inst4 = parseLine(lines[next4[2]]);
            Instruction inst5 = parseLine(lines[next4[3]]);

            if (inst1.mnemonic == "PUSH" && inst1.op1 == "EAX" &&
                inst2.mnemonic == "MOV" && inst2.op1 == "EAX" && (inst2.op2 == "0" || inst2.op2 == "0.0") &&
                inst3.mnemonic == "MOV" && inst3.op1 == "EBX" &&
                inst4.mnemonic == "POP" && inst4.op1 == "EAX" &&
                (inst5.mnemonic == "ADD" || inst5.mnemonic == "SUB") && inst5.op1 == "EAX" && inst5.op2 == "EBX") {
                commentOut(lines, {static_cast<int>(i), next4[0], next4[1], next4[2], next4[3]});
                changed = true;
                continue;
            }

            if (inst1.mnemonic == "PUSH" && inst1.op1 == "EAX" &&
                inst2.mnemonic == "MOV" && inst2.op1 == "EAX" && inst2.op2 == "1" &&
                inst3.mnemonic == "MOV" && inst3.op1 == "EBX" &&
                inst4.mnemonic == "POP" && inst4.op1 == "EAX" &&
                inst5.mnemonic == "IMUL" && inst5.op1 == "EAX" && inst5.op2 == "EBX") {
                commentOut(lines, {static_cast<int>(i), next4[0], next4[1], next4[2], next4[3]});
                changed = true;
                continue;
            }
        }

        auto next5 = getNextInstructions(lines, i, 5);
        if (next5.size() == 5) {
            Instruction inst3 = parseLine(lines[next5[1]]);
            Instruction inst4 = parseLine(lines[next5[2]]);
            Instruction inst5 = parseLine(lines[next5[3]]);
            Instruction inst6 = parseLine(lines[next5[4]]);

            if (inst1.mnemonic == "MOV" && inst1.op1 == "EAX" && inst1.op2 == "0" &&
                inst2.mnemonic == "PUSH" && inst2.op1 == "EAX" &&
                inst3.mnemonic == "MOV" && inst3.op1 == "EAX" &&
                inst4.mnemonic == "MOV" && inst4.op1 == "EBX" &&
                inst5.mnemonic == "POP" && inst5.op1 == "EAX" &&
                inst6.mnemonic == "ADD" && inst6.op1 == "EAX" && inst6.op2 == "EBX") {
                commentOut(lines, {static_cast<int>(i), next5[0], next5[2], next5[3], next5[4]});
                lines[next5[1]] = "\tMOV EAX, " + inst3.op2;
                changed = true;
                continue;
            }

            if (inst1.mnemonic == "MOV" && inst1.op1 == "EAX" && inst1.op2 == "1" &&
                inst2.mnemonic == "PUSH" && inst2.op1 == "EAX" &&
                inst3.mnemonic == "MOV" && inst3.op1 == "EAX" &&
                inst4.mnemonic == "MOV" && inst4.op1 == "EBX" &&
                inst5.mnemonic == "POP" && inst5.op1 == "EAX" &&
                inst6.mnemonic == "IMUL" && inst6.op1 == "EAX" && inst6.op2 == "EBX") {
                commentOut(lines, {static_cast<int>(i), next5[0], next5[2], next5[3], next5[4]});
                lines[next5[1]] = "\tMOV EAX, " + inst3.op2;
                changed = true;
                continue;
            }
        }
    }

    return changed;
}

inline void optimizeAssembly(const string& inputFile, const string& outputFile) {
    ifstream inFile(inputFile);
    if (!inFile.is_open()) return;

    vector<string> lines;
    string line;
    while (getline(inFile, line)) {
        lines.push_back(line);
    }
    inFile.close();

    mergeRedundantLabels(lines);

    int maxPasses = 15;
    while (runPeepholePass(lines) && --maxPasses > 0);

    ofstream outFile(outputFile);
    for (const auto& l : lines) {
        outFile << l << "\n";
    }
    outFile.close();
}
