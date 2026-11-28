#pragma once
#include "SymbolTable.h"
#include "CSubsetBaseVisitor.h"
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <utility>

using namespace std;
extern std::ofstream logfile;
extern std::ofstream errorfile;

struct ExprResult {
    string type;
    string text;
};

struct VarResult {
    string type;
    string name;
    string text;
};

struct ParamResult {
    vector<pair<string, string>> params;
    string text;
};

struct ArgResult {
    vector<string> types;
    string text;
};

class CSubset : public CSubsetBaseVisitor {
private:
    antlr4::TokenStream* tokens;
    SymbolTable st;
    string current_decl_type = "";
    string current_func_ret_type = "";
    string current_func_name = "";
    int error_count = 0;

    void reportLog(const string& message) {
        if (logfile.is_open()) {
            logfile << message;
            logfile.flush();
        }
    }

    void reportError(int line, string message) {
        error_count++;
        if (errorfile.is_open()) {
            errorfile << "Error at line " << line << ": " << message << "\n\n";
            errorfile.flush();
        }
        if (logfile.is_open()) {
            logfile << "Error at line " << line << ": " << message << "\n\n";
            logfile.flush();
        }
    }

public:
    CSubset(antlr4::TokenStream* tokens) : tokens(tokens), st(30) {}

    any visitStart(CSubsetParser::StartContext *ctx) override {
        visit(ctx->program());
        reportLog("\nLine " + to_string(ctx->getStart()->getLine()) + ": start : program\n");
        st.print_all();
        int total_lines = ctx->getStop() ? ctx->getStop()->getLine() : 0;
        if (logfile.is_open()) {
            logfile << "\nTotal lines: " << total_lines << "\n";
            logfile << "Total errors: " << error_count << "\n\n";
            logfile.flush();
        }
        return nullptr;
    }

    any visitProgram1(CSubsetParser::Program1Context *ctx) override {
        string pText = any_cast<string>(visit(ctx->program()));
        string uText = any_cast<string>(visit(ctx->unit()));
        string text = pText;
        if (!text.empty()) {
            if (text.back() == '}') text += "\n\n";
            else if (text.back() != '\n') text += "\n";
        }
        text += uText;
        reportLog("Line " + to_string(ctx->unit()->getStart()->getLine()) + ": program : program unit\n\n" + text + "\n\n\n");
        return text;
    }

    any visitProgram2(CSubsetParser::Program2Context *ctx) override {
        string text = any_cast<string>(visit(ctx->unit()));
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": program : unit\n\n" + text + "\n\n\n");
        return text;
    }

    any visitUnit1(CSubsetParser::Unit1Context *ctx) override {
        string text = any_cast<string>(visit(ctx->var_declaration()));
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": unit : var_declaration\n\n" + text + "\n\n\n");
        return text;
    }

    any visitUnit2(CSubsetParser::Unit2Context *ctx) override {
        string text = any_cast<string>(visit(ctx->func_declaration()));
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": unit : func_declaration\n\n" + text + "\n\n\n");
        return text;
    }

    any visitUnit3(CSubsetParser::Unit3Context *ctx) override {
        string text = any_cast<string>(visit(ctx->func_definition()));
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": unit : func_definition\n\n" + text + "\n\n\n\n");
        return text;
    }

    any visitFunc_declaration1(CSubsetParser::Func_declaration1Context *ctx) override {
        string retType = any_cast<string>(visit(ctx->type_specifier()));
        string name = ctx->ID()->getText();
        auto pRes = any_cast<ParamResult>(visit(ctx->parameter_list()));

        string extra = "function," + retType;
        for (auto& p : pRes.params) extra += "," + p.first;

        if (!st.insert(name, "function", extra)) {
            SymbolInfo* existing = st.lookup(name);
            if (existing) {
                if (!existing->is_function()) {
                    reportError(ctx->getStart()->getLine(), "Multiple declaration of " + name);
                } else if (existing->get_return_type() != retType) {
                    reportError(ctx->getStart()->getLine(), "Return type mismatch with function declaration in function " + name);
                } else if (existing->get_param_types().size() != pRes.params.size()) {
                    reportError(ctx->getStart()->getLine(), "Total number of arguments mismatch with declaration in function " + name);
                } else {
                    auto pTypes = existing->get_param_types();
                    for (int i = 0; i < (int)pRes.params.size(); i++) {
                        if (!pTypes[i].empty() && !pRes.params[i].first.empty() && pTypes[i] != pRes.params[i].first) {
                            reportError(ctx->getStart()->getLine(), to_string(i + 1) + "th parameter type mismatch with declaration in function " + name);
                            break;
                        }
                    }
                }
            }
        }
        st.enter_scope();
        for (auto& p : pRes.params) {
            if (!p.second.empty()) {
                if (!st.insert(p.second, p.first, "")) {
                    reportError(ctx->getStart()->getLine(), "Multiple declaration of " + p.second + " in parameter");
                }
            }
        }
        st.exit_scope();
        string text = retType + " " + name + "(" + pRes.text + ");";
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": func_declaration : type_specifier ID LPAREN parameter_list RPAREN SEMICOLON\n\n" + text + "\n\n\n");
        return text;
    }

    any visitFunc_declaration2(CSubsetParser::Func_declaration2Context *ctx) override {
        string retType = any_cast<string>(visit(ctx->type_specifier()));
        string name = ctx->ID()->getText();

        string extra = "function," + retType;
        if (!st.insert(name, "function", extra)) {
            SymbolInfo* existing = st.lookup(name);
            if (existing) {
                if (!existing->is_function()) {
                    reportError(ctx->getStart()->getLine(), "Multiple declaration of " + name);
                } else if (existing->get_return_type() != retType) {
                    reportError(ctx->getStart()->getLine(), "Return type mismatch with function declaration in function " + name);
                } else if (existing->get_param_types().size() != 0) {
                    reportError(ctx->getStart()->getLine(), "Total number of arguments mismatch with declaration in function " + name);
                }
            }
        }
        st.enter_scope();
        st.exit_scope();
        string text = retType + " " + name + "();";
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": func_declaration : type_specifier ID LPAREN RPAREN SEMICOLON\n\n" + text + "\n\n\n");
        return text;
    }

    any visitFunc_definition1(CSubsetParser::Func_definition1Context *ctx) override {
        string retType = any_cast<string>(visit(ctx->type_specifier()));
        string name = ctx->ID()->getText();
        auto pRes = any_cast<ParamResult>(visit(ctx->parameter_list()));

        string extra = "function," + retType;
        for (auto& p : pRes.params) extra += "," + p.first;

        if (!st.insert(name, "function", extra)) {
            SymbolInfo* existing = st.lookup(name);
            if (existing) {
                if (!existing->is_function()) {
                    reportError(ctx->getStart()->getLine(), "Multiple declaration of " + name);
                } else if (existing->get_is_defined()) {
                    reportError(ctx->getStart()->getLine(), "Redefinition of function " + name);
                } else if (existing->get_return_type() != retType) {
                    reportError(ctx->getStart()->getLine(), "Return type mismatch with function declaration in function " + name);
                } else if (existing->get_param_types().size() != pRes.params.size()) {
                    reportError(ctx->getStart()->getLine(), "Total number of arguments mismatch with declaration in function " + name);
                } else {
                    auto pTypes = existing->get_param_types();
                    for (int i = 0; i < (int)pRes.params.size(); i++) {
                        if (!pTypes[i].empty() && !pRes.params[i].first.empty() && pTypes[i] != pRes.params[i].first) {
                            reportError(ctx->getStart()->getLine(), to_string(i + 1) + "th parameter type mismatch with declaration in function " + name);
                            break;
                        }
                    }
                    existing->set_is_defined(true);
                }
            }
        } else {
            SymbolInfo* existing = st.lookup(name);
            if (existing) existing->set_is_defined(true);
        }

        st.enter_scope();
        int param_idx = 1;
        for (auto& p : pRes.params) {
            if (p.first == "void") {
                reportError(ctx->getStart()->getLine(), "Variable type cannot be void");
            } else if (p.second.empty()) {
                reportError(ctx->getStart()->getLine(), to_string(param_idx) + "th parameter's name not given in function definition of " + name);
            } else {
                st.insert(p.second, p.first, "");
            }
            param_idx++;
        }

        string prev_func_ret_type = current_func_ret_type;
        string prev_func_name = current_func_name;
        current_func_ret_type = retType;
        current_func_name = name;

        string compText = any_cast<string>(visit(ctx->compound_statement()));

        current_func_ret_type = prev_func_ret_type;
        current_func_name = prev_func_name;

        st.print_all();
        st.exit_scope();

        string text = retType + " " + name + "(" + pRes.text + ")" + compText;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": func_definition : type_specifier ID LPAREN parameter_list RPAREN compound_statement\n\n" + text + "\n\n\n");
        return text;
    }

    any visitFunc_definition2(CSubsetParser::Func_definition2Context *ctx) override {
        string retType = any_cast<string>(visit(ctx->type_specifier()));
        string name = ctx->ID()->getText();

        string extra = "function," + retType;
        if (!st.insert(name, "function", extra)) {
            SymbolInfo* existing = st.lookup(name);
            if (existing) {
                if (!existing->is_function()) {
                    reportError(ctx->getStart()->getLine(), "Multiple declaration of " + name);
                } else if (existing->get_is_defined()) {
                    reportError(ctx->getStart()->getLine(), "Redefinition of function " + name);
                } else if (existing->get_return_type() != retType) {
                    reportError(ctx->getStart()->getLine(), "Return type mismatch with function declaration in function " + name);
                } else if (existing->get_param_types().size() != 0) {
                    reportError(ctx->getStart()->getLine(), "Total number of arguments mismatch with declaration in function " + name);
                } else {
                    existing->set_is_defined(true);
                }
            }
        } else {
            SymbolInfo* existing = st.lookup(name);
            if (existing) existing->set_is_defined(true);
        }

        st.enter_scope();
        string prev_func_ret_type = current_func_ret_type;
        string prev_func_name = current_func_name;
        current_func_ret_type = retType;
        current_func_name = name;

        string compText = any_cast<string>(visit(ctx->compound_statement()));

        current_func_ret_type = prev_func_ret_type;
        current_func_name = prev_func_name;

        st.print_all();
        st.exit_scope();

        string text = retType + " " + name + "()" + compText;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": func_definition : type_specifier ID LPAREN RPAREN compound_statement\n\n" + text + "\n\n\n");
        return text;
    }

    any visitParameter_list1(CSubsetParser::Parameter_list1Context *ctx) override {
        auto pRes = any_cast<ParamResult>(visit(ctx->parameter_list()));
        string type = any_cast<string>(visit(ctx->type_specifier()));
        string id = ctx->ID()->getText();

        for (auto& p : pRes.params) {
            if (!p.second.empty() && p.second == id) {
                reportError(ctx->getStart()->getLine(), "Multiple declaration of " + id + " in parameter");
                break;
            }
        }

        pRes.params.push_back({type, id});
        pRes.text += "," + type + " " + id;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": parameter_list : parameter_list COMMA type_specifier ID\n\n" + pRes.text + "\n\n");
        return pRes;
    }

    any visitParameter_list2(CSubsetParser::Parameter_list2Context *ctx) override {
        auto pRes = any_cast<ParamResult>(visit(ctx->parameter_list()));
        string type = any_cast<string>(visit(ctx->type_specifier()));
        pRes.params.push_back({type, ""});
        pRes.text += "," + type;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": parameter_list : parameter_list COMMA type_specifier\n\n" + pRes.text + "\n\n");
        return pRes;
    }

    any visitParameter_list3(CSubsetParser::Parameter_list3Context *ctx) override {
        ParamResult res;
        string type = any_cast<string>(visit(ctx->type_specifier()));
        string id = ctx->ID()->getText();
        res.params.push_back({type, id});
        res.text = type + " " + id;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": parameter_list : type_specifier ID\n\n" + res.text + "\n\n");
        return res;
    }

    any visitParameter_list4(CSubsetParser::Parameter_list4Context *ctx) override {
        ParamResult res;
        string type = any_cast<string>(visit(ctx->type_specifier()));
        res.params.push_back({type, ""});
        res.text = type;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": parameter_list : type_specifier\n\n" + res.text + "\n\n");
        return res;
    }

    any visitParameter_list5(CSubsetParser::Parameter_list5Context *ctx) override {
        auto pRes = any_cast<ParamResult>(visit(ctx->parameter_list()));
        string type = ctx->type_specifier() ? any_cast<string>(visit(ctx->type_specifier())) : "";
        string id = ctx->id ? ctx->id->getText() : "";
        pRes.params.push_back({type, id});
        if (!type.empty()) pRes.text += "," + type + (id.empty() ? "" : " " + id);
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": parameter_list : parameter_list COMMA type_specifier" + (id.empty() ? "" : " ID") + "\n\n" + pRes.text + "\n\n");
        reportError(ctx->getStart()->getLine(), "syntax error, unexpected token(s) '" + ctx->op->getText() + "' before ')'");
        return pRes;
    }

    any visitParameter_list6(CSubsetParser::Parameter_list6Context *ctx) override {
        ParamResult res;
        string type = ctx->type_specifier() ? any_cast<string>(visit(ctx->type_specifier())) : "";
        string id = ctx->id ? ctx->id->getText() : "";
        res.params.push_back({type, id});
        res.text = type + (id.empty() ? "" : " " + id);
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": parameter_list : type_specifier" + (id.empty() ? "" : " ID") + "\n\n" + res.text + "\n\n");
        reportError(ctx->getStart()->getLine(), "syntax error, unexpected token(s) '" + ctx->op->getText() + "' before ')'");
        return res;
    }

    any visitCompound_statement1(CSubsetParser::Compound_statement1Context *ctx) override {
        string stmtsText = any_cast<string>(visit(ctx->statements()));
        string text = "{\n" + stmtsText + "\n}";
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": compound_statement : LCURL statements RCURL\n\n" + text + "\n\n");
        return text;
    }

    any visitCompound_statement2(CSubsetParser::Compound_statement2Context *ctx) override {
        string text = "{}";
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": compound_statement : LCURL RCURL\n\n{}\n\n");
        return text;
    }

    any visitVar_declaration(CSubsetParser::Var_declarationContext *ctx) override {
        visit(ctx->type_specifier());
        string declList = any_cast<string>(visit(ctx->declaration_list()));
        string text = current_decl_type + " " + declList + ";";
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": var_declaration : type_specifier declaration_list SEMICOLON\n\n" + text + "\n\n");
        return text;
    }

    any visitType_specifier1(CSubsetParser::Type_specifier1Context *ctx) override {
        current_decl_type = "int";
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": type_specifier : INT\n\nint\n\n");
        return string("int");
    }

    any visitType_specifier2(CSubsetParser::Type_specifier2Context *ctx) override {
        current_decl_type = "float";
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": type_specifier : FLOAT\n\nfloat\n\n");
        return string("float");
    }

    any visitType_specifier3(CSubsetParser::Type_specifier3Context *ctx) override {
        current_decl_type = "void";
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": type_specifier : VOID\n\nvoid\n\n");
        return string("void");
    }

    any visitDeclaration_list1(CSubsetParser::Declaration_list1Context *ctx) override {
        string prev = any_cast<string>(visit(ctx->declaration_list()));
        string name = ctx->ID()->getText();
        string text = prev + "," + name;
        if (current_decl_type != "void" && !st.insert(name, current_decl_type, "")) {
            reportError(ctx->getStart()->getLine(), "Multiple declaration of " + name);
        }
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": declaration_list : declaration_list COMMA ID\n\n" + text + "\n\n");
        if (current_decl_type == "void") {
            reportError(ctx->getStart()->getLine(), "Variable type cannot be void");
        }
        return text;
    }

    any visitDeclaration_list2(CSubsetParser::Declaration_list2Context *ctx) override {
        string prev = any_cast<string>(visit(ctx->declaration_list()));
        string name = ctx->ID()->getText();
        string size = ctx->CONST_INT()->getText();
        string text = prev + "," + name + "[" + size + "]";
        if (current_decl_type != "void" && !st.insert(name, current_decl_type, "array:" + size)) {
            reportError(ctx->getStart()->getLine(), "Multiple declaration of " + name);
        }
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": declaration_list : declaration_list COMMA ID LTHIRD CONST_INT RTHIRD\n\n" + text + "\n\n");
        if (current_decl_type == "void") {
            reportError(ctx->getStart()->getLine(), "Variable type cannot be void");
        }
        return text;
    }

    any visitDeclaration_list3(CSubsetParser::Declaration_list3Context *ctx) override {
        string name = ctx->ID()->getText();
        string text = name;
        if (current_decl_type != "void" && !st.insert(name, current_decl_type, "")) {
            reportError(ctx->getStart()->getLine(), "Multiple declaration of " + name);
        }
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": declaration_list : ID\n\n" + text + "\n\n");
        if (current_decl_type == "void") {
            reportError(ctx->getStart()->getLine(), "Variable type cannot be void");
        }
        return text;
    }

    any visitDeclaration_list4(CSubsetParser::Declaration_list4Context *ctx) override {
        string name = ctx->ID()->getText();
        string size = ctx->CONST_INT()->getText();
        string text = name + "[" + size + "]";
        if (current_decl_type != "void" && !st.insert(name, current_decl_type, "array:" + size)) {
            reportError(ctx->getStart()->getLine(), "Multiple declaration of " + name);
        }
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": declaration_list : ID LTHIRD CONST_INT RTHIRD\n\n" + text + "\n\n");
        if (current_decl_type == "void") {
            reportError(ctx->getStart()->getLine(), "Variable type cannot be void");
        }
        return text;
    }

    any visitDeclaration_list5(CSubsetParser::Declaration_list5Context *ctx) override {
        string prev = any_cast<string>(visit(ctx->declaration_list()));
        string name1 = ctx->id1 ? ctx->id1->getText() : "";
        if (!name1.empty()) {
            if (current_decl_type == "void") {
                reportError(ctx->getStart()->getLine(), "Variable type cannot be void");
            } else if (!st.insert(name1, current_decl_type, "")) {
                reportError(ctx->getStart()->getLine(), "Multiple declaration of " + name1);
            }
        }
        string text = prev + (name1.empty() ? "" : "," + name1);
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": declaration_list : declaration_list COMMA ID\n\n" + text + "\n\n");
        string name2 = ctx->id2 ? ctx->id2->getText() : "";
        string errTokens = ctx->op->getText() + (name2.empty() ? "" : " " + name2);
        reportError(ctx->getStart()->getLine(), "syntax error, unexpected token(s) '" + errTokens + "' in declaration list");
        return text;
    }

    any visitDeclaration_list6(CSubsetParser::Declaration_list6Context *ctx) override {
        string name1 = ctx->id1 ? ctx->id1->getText() : "";
        if (!name1.empty()) {
            if (current_decl_type == "void") {
                reportError(ctx->getStart()->getLine(), "Variable type cannot be void");
            } else if (!st.insert(name1, current_decl_type, "")) {
                reportError(ctx->getStart()->getLine(), "Multiple declaration of " + name1);
            }
        }
        string text = name1;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": declaration_list : ID\n\n" + text + "\n\n");
        string name2 = ctx->id2 ? ctx->id2->getText() : "";
        string errTokens = ctx->op->getText() + (name2.empty() ? "" : " " + name2);
        reportError(ctx->getStart()->getLine(), "syntax error, unexpected token(s) '" + errTokens + "' in declaration list");
        return text;
    }

    any visitStatements1(CSubsetParser::Statements1Context *ctx) override {
        string text = any_cast<string>(visit(ctx->statement()));
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": statements : statement\n\n" + text + "\n\n\n");
        return text;
    }

    any visitStatements2(CSubsetParser::Statements2Context *ctx) override {
        string s1 = any_cast<string>(visit(ctx->statements()));
        string s2 = any_cast<string>(visit(ctx->statement()));
        string text = s1 + "\n" + s2;
        reportLog("Line " + to_string(ctx->statement()->getStart()->getLine()) + ": statements : statements statement\n\n" + text + "\n\n\n");
        return text;
    }

    any visitStatement1(CSubsetParser::Statement1Context *ctx) override {
        string text = any_cast<string>(visit(ctx->var_declaration()));
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": statement : var_declaration\n\n" + text + "\n\n\n");
        return text;
    }

    any visitStatement2(CSubsetParser::Statement2Context *ctx) override {
        string text = any_cast<string>(visit(ctx->expression_statement()));
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": statement : expression_statement\n\n" + text + "\n\n\n");
        return text;
    }

    any visitStatement3(CSubsetParser::Statement3Context *ctx) override {
        st.enter_scope();
        string compText = any_cast<string>(visit(ctx->compound_statement()));
        st.print_all();
        st.exit_scope();
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": statement : compound_statement\n\n" + compText + "\n\n\n");
        return compText;
    }

    any visitStatement4(CSubsetParser::Statement4Context *ctx) override {
        string e1 = any_cast<string>(visit(ctx->expression_statement(0)));
        string e2 = any_cast<string>(visit(ctx->expression_statement(1)));
        auto e3 = any_cast<ExprResult>(visit(ctx->expression()));
        string s = any_cast<string>(visit(ctx->statement()));
        string text = "for(" + e1 + e2 + e3.text + ")" + s;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": statement : FOR LPAREN expression_statement expression_statement expression RPAREN statement\n\n" + text + "\n\n\n");
        return text;
    }

    any visitStatement5(CSubsetParser::Statement5Context *ctx) override {
        auto e = any_cast<ExprResult>(visit(ctx->expression()));
        if (e.type == "void") {
            reportError(ctx->getStart()->getLine(), "Void function used in expression");
        }
        string s = any_cast<string>(visit(ctx->statement()));
        string text = "if (" + e.text + ")" + s;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": statement : IF LPAREN expression RPAREN statement\n\n" + text + "\n\n\n");
        return text;
    }

    any visitStatement6(CSubsetParser::Statement6Context *ctx) override {
        auto e = any_cast<ExprResult>(visit(ctx->expression()));
        if (e.type == "void") {
            reportError(ctx->getStart()->getLine(), "Void function used in expression");
        }
        string s1 = any_cast<string>(visit(ctx->statement(0)));
        string s2 = any_cast<string>(visit(ctx->statement(1)));
        string text = "if (" + e.text + ")" + s1 + "\nelse\n" + s2;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": statement : IF LPAREN expression RPAREN statement ELSE statement\n\n" + text + "\n\n\n");
        return text;
    }

    any visitStatement7(CSubsetParser::Statement7Context *ctx) override {
        auto e = any_cast<ExprResult>(visit(ctx->expression()));
        if (e.type == "void") {
            reportError(ctx->getStart()->getLine(), "Void function used in expression");
        }
        string s = any_cast<string>(visit(ctx->statement()));
        string text = "while (" + e.text + ")" + s;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": statement : WHILE LPAREN expression RPAREN statement\n\n" + text + "\n\n\n");
        return text;
    }

    any visitStatement8(CSubsetParser::Statement8Context *ctx) override {
        string name = ctx->ID()->getText();
        if (st.lookup(name) == nullptr) {
            reportError(ctx->getStart()->getLine(), "Undeclared variable " + name);
        }
        string kw = ctx->PRINTLN() ? ctx->PRINTLN()->getText() : "printf";
        string text = kw + "(" + name + ");";
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": statement : PRINTLN LPAREN ID RPAREN SEMICOLON\n\n" + text + "\n\n\n");
        return text;
    }

    any visitStatement9(CSubsetParser::Statement9Context *ctx) override {
        auto e = any_cast<ExprResult>(visit(ctx->expression()));
        if (e.type == "void") {
            reportError(ctx->getStart()->getLine(), "Void function used in expression");
        } else if (current_func_ret_type == "int" && e.type == "float") {
            reportError(ctx->getStart()->getLine(), "Type Mismatch");
        }
        string text = "return " + e.text + ";";
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": statement : RETURN expression SEMICOLON\n\n" + text + "\n\n\n");
        return text;
    }

    any visitExpression_statement1(CSubsetParser::Expression_statement1Context *ctx) override {
        string text = ";";
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": expression_statement : SEMICOLON\n\n;\n\n");
        return text;
    }

    any visitExpression_statement2(CSubsetParser::Expression_statement2Context *ctx) override {
        auto e = any_cast<ExprResult>(visit(ctx->expression()));
        string text = e.text + ";";
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": expression_statement : expression SEMICOLON\n\n" + text + "\n\n");
        return text;
    }

    any visitExpression_statement3(CSubsetParser::Expression_statement3Context *ctx) override {
        auto e = any_cast<ExprResult>(visit(ctx->expression()));
        reportError(ctx->getStart()->getLine(), "syntax error, missing ';' after expression '" + e.text + "'");
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": expression_statement : expression (missing SEMICOLON)\n\n" + e.text + "\n\n");
        return e.text;
    }

    any visitVariable1(CSubsetParser::Variable1Context *ctx) override {
        string name = ctx->ID()->getText();
        string type = "error";

        SymbolInfo* si = st.lookup(name);
        if (si == nullptr) {
            reportError(ctx->getStart()->getLine(), "Undeclared variable " + name);
        } else {
            type = si->get_type();
            if (si->is_array()) {
                reportError(ctx->getStart()->getLine(), "Type mismatch, " + name + " is an array");
            }
        }

        VarResult res;
        res.type = type;
        res.name = name;
        res.text = name;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": variable : ID\n\n" + res.text + "\n\n");
        return res;
    }

    any visitVariable2(CSubsetParser::Variable2Context *ctx) override {
        string name = ctx->ID()->getText();
        auto e = any_cast<ExprResult>(visit(ctx->expression()));
        string type = "error";

        SymbolInfo* si = st.lookup(name);
        if (si == nullptr) {
            reportError(ctx->getStart()->getLine(), "Undeclared variable " + name);
        } else {
            type = si->get_type();
            if (!si->is_array()) {
                reportError(ctx->getStart()->getLine(), name + " not an array");
            } else if (e.type != "int") {
                reportError(ctx->getStart()->getLine(), "Expression inside third brackets not an integer");
            }
        }

        VarResult res;
        res.type = type;
        res.name = name;
        res.text = name + "[" + e.text + "]";
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": variable : ID LTHIRD expression RTHIRD\n\n" + res.text + "\n\n");
        return res;
    }

    any visitExpression1(CSubsetParser::Expression1Context *ctx) override {
        auto e = any_cast<ExprResult>(visit(ctx->logic_expression()));
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": expression : logic expression\n\n" + e.text + "\n\n");
        return e;
    }

    any visitExpression2(CSubsetParser::Expression2Context *ctx) override {
        auto v = any_cast<VarResult>(visit(ctx->variable()));
        auto e = any_cast<ExprResult>(visit(ctx->logic_expression()));

        string resType = v.type;
        if (v.type == "void" || e.type == "void") {
            reportError(ctx->getStart()->getLine(), "Void function used in expression");
        } else if (v.type == "int" && e.type == "float") {
            reportError(ctx->getStart()->getLine(), "Type Mismatch");
        }

        ExprResult res;
        res.type = resType;
        res.text = v.text + "=" + e.text;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": expression : variable ASSIGNOP logic_expression\n\n" + res.text + "\n\n");
        return res;
    }

    any visitLogic_expression1(CSubsetParser::Logic_expression1Context *ctx) override {
        auto e = any_cast<ExprResult>(visit(ctx->rel_expression()));
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": logic_expression : rel_expression\n\n" + e.text + "\n\n");
        return e;
    }

    any visitLogic_expression2(CSubsetParser::Logic_expression2Context *ctx) override {
        auto e1 = any_cast<ExprResult>(visit(ctx->rel_expression(0)));
        auto e2 = any_cast<ExprResult>(visit(ctx->rel_expression(1)));
        string op = ctx->LOGICOP()->getText();

        if (e1.type == "void" || e2.type == "void") {
            reportError(ctx->getStart()->getLine(), "Void function used in expression");
        }
        ExprResult res;
        res.type = "int";
        res.text = e1.text + op + e2.text;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": logic_expression : rel_expression LOGICOP rel_expression\n\n" + res.text + "\n\n");
        return res;
    }

    any visitRel_expression1(CSubsetParser::Rel_expression1Context *ctx) override {
        auto e = any_cast<ExprResult>(visit(ctx->simple_expression()));
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": rel_expression : simple_expression\n\n" + e.text + "\n\n");
        return e;
    }

    any visitRel_expression2(CSubsetParser::Rel_expression2Context *ctx) override {
        auto e1 = any_cast<ExprResult>(visit(ctx->simple_expression(0)));
        auto e2 = any_cast<ExprResult>(visit(ctx->simple_expression(1)));
        string op = ctx->RELOP()->getText();

        if (e1.type == "void" || e2.type == "void") {
            reportError(ctx->getStart()->getLine(), "Void function used in expression");
        }
        ExprResult res;
        res.type = "int";
        res.text = e1.text + op + e2.text;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": rel_expression : simple_expression RELOP simple_expression\n\n" + res.text + "\n\n");
        return res;
    }

    any visitSimple_expression1(CSubsetParser::Simple_expression1Context *ctx) override {
        auto e = any_cast<ExprResult>(visit(ctx->term()));
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": simple_expression : term\n\n" + e.text + "\n\n");
        return e;
    }

    any visitSimple_expression2(CSubsetParser::Simple_expression2Context *ctx) override {
        auto e1 = any_cast<ExprResult>(visit(ctx->simple_expression()));
        auto e2 = any_cast<ExprResult>(visit(ctx->term()));
        string op = ctx->ADDOP()->getText();

        if (e1.type == "void" || e2.type == "void") {
            reportError(ctx->getStart()->getLine(), "Void function used in expression");
        }
        string resType = (e1.type == "float" || e2.type == "float") ? "float" : ((e1.type == "error" || e2.type == "error") ? "error" : "int");
        ExprResult res;
        res.type = resType;
        res.text = e1.text + op + e2.text;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": simple_expression : simple_expression ADDOP term\n\n" + res.text + "\n\n");
        return res;
    }

    any visitSimple_expression3(CSubsetParser::Simple_expression3Context *ctx) override {
        auto e1 = any_cast<ExprResult>(visit(ctx->simple_expression()));
        string opText = ctx->op->getText();
        string assignText = ctx->ASSIGNOP()->getText();
        reportError(ctx->getStart()->getLine(), "syntax error, invalid operand '" + assignText + "' after '" + opText + "'");
        return e1;
    }

    any visitTerm1(CSubsetParser::Term1Context *ctx) override {
        auto e = any_cast<ExprResult>(visit(ctx->unary_expression()));
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": term : unary_expression\n\n" + e.text + "\n\n");
        return e;
    }

    any visitTerm2(CSubsetParser::Term2Context *ctx) override {
        auto e1 = any_cast<ExprResult>(visit(ctx->term()));
        auto e2 = any_cast<ExprResult>(visit(ctx->unary_expression()));
        string op = ctx->MULOP()->getText();

        if (e1.type == "void" || e2.type == "void") {
            reportError(ctx->getStart()->getLine(), "Void function used in expression");
        }

        string resType = "int";
        if (op == "%") {
            if (e1.type != "error" && e2.type != "error" && (e1.type != "int" || e2.type != "int")) {
                reportError(ctx->getStart()->getLine(), "Non-Integer operand on modulus operator");
            }
            if (e2.text == "0") {
                reportError(ctx->getStart()->getLine(), "Modulus by Zero");
            }
            resType = (e1.type == "error" || e2.type == "error") ? "error" : "int";
        } else if (op == "/") {
            if (e2.text == "0" || e2.text == "0.0") {
                reportError(ctx->getStart()->getLine(), "Division by Zero");
            }
            resType = (e1.type == "float" || e2.type == "float") ? "float" : ((e1.type == "error" || e2.type == "error") ? "error" : "int");
        } else {
            resType = (e1.type == "float" || e2.type == "float") ? "float" : ((e1.type == "error" || e2.type == "error") ? "error" : "int");
        }

        ExprResult res;
        res.type = resType;
        res.text = e1.text + op + e2.text;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": term : term MULOP unary_expression\n\n" + res.text + "\n\n");
        return res;
    }

    any visitUnary_expression1(CSubsetParser::Unary_expression1Context *ctx) override {
        auto e = any_cast<ExprResult>(visit(ctx->unary_expression()));
        string op = ctx->ADDOP()->getText();
        if (e.type == "void") {
            reportError(ctx->getStart()->getLine(), "Void function used in expression");
        }
        ExprResult res;
        res.type = e.type;
        res.text = op + e.text;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": unary_expression : ADDOP unary_expression\n\n" + res.text + "\n\n");
        return res;
    }

    any visitUnary_expression2(CSubsetParser::Unary_expression2Context *ctx) override {
        auto e = any_cast<ExprResult>(visit(ctx->unary_expression()));
        if (e.type == "void") {
            reportError(ctx->getStart()->getLine(), "Void function used in expression");
        }
        ExprResult res;
        res.type = "int";
        res.text = "!" + e.text;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": unary_expression : NOT unary expression\n\n" + res.text + "\n\n");
        return res;
    }

    any visitUnary_expression3(CSubsetParser::Unary_expression3Context *ctx) override {
        auto e = any_cast<ExprResult>(visit(ctx->factor()));
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": unary_expression : factor\n\n" + e.text + "\n\n");
        return e;
    }

    any visitFactor1(CSubsetParser::Factor1Context *ctx) override {
        auto v = any_cast<VarResult>(visit(ctx->variable()));
        ExprResult res;
        res.type = v.type;
        res.text = v.text;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": factor : variable\n\n" + res.text + "\n\n");
        return res;
    }

    any visitFactor2(CSubsetParser::Factor2Context *ctx) override {
        string name = ctx->ID()->getText();
        auto aRes = any_cast<ArgResult>(visit(ctx->argument_list()));
        string type = "error";

        SymbolInfo* si = st.lookup(name);
        if (!si) {
            reportError(ctx->getStart()->getLine(), "Undeclared function " + name);
        } else if (!si->is_function()) {
            reportError(ctx->getStart()->getLine(), name + " is not a function");
        } else {
            type = si->get_return_type();
            auto pTypes = si->get_param_types();
            if (pTypes.size() != aRes.types.size()) {
                reportError(ctx->getStart()->getLine(), "Total number of arguments mismatch in function " + name);
            } else {
                for (int i = 0; i < (int)pTypes.size(); i++) {
                    if (pTypes[i] == "int" && aRes.types[i] == "float") {
                        reportError(ctx->getStart()->getLine(), to_string(i + 1) + "th argument mismatch in function " + name);
                        break;
                    }
                }
            }
        }

        ExprResult res;
        res.type = type;
        res.text = name + "(" + aRes.text + ")";
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": factor : ID LPAREN argument_list RPAREN\n\n" + res.text + "\n\n");
        return res;
    }

    any visitFactor3(CSubsetParser::Factor3Context *ctx) override {
        auto e = any_cast<ExprResult>(visit(ctx->expression()));
        ExprResult res;
        res.type = e.type;
        res.text = "(" + e.text + ")";
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": factor : LPAREN expression RPAREN\n\n" + res.text + "\n\n");
        return res;
    }

    any visitFactor4(CSubsetParser::Factor4Context *ctx) override {
        string val = ctx->CONST_INT()->getText();
        ExprResult res;
        res.type = "int";
        res.text = val;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": factor : CONST_INT\n\n" + res.text + "\n\n");
        return res;
    }

    any visitFactor5(CSubsetParser::Factor5Context *ctx) override {
        string val = ctx->CONST_FLOAT()->getText();
        int dot = val.find('.');
        if (dot != -1) {
            int decimals = (int)val.length() - dot - 1;
            if (decimals < 2) {
                try {
                    float f = stof(val);
                    char buf[64];
                    snprintf(buf, sizeof(buf), "%.2f", f);
                    val = buf;
                } catch(...) {
                    val += "0";
                }
            }
        }
        ExprResult res;
        res.type = "float";
        res.text = val;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": factor : CONST_FLOAT\n\n" + res.text + "\n\n");
        return res;
    }

    any visitFactor6(CSubsetParser::Factor6Context *ctx) override {
        auto v = any_cast<VarResult>(visit(ctx->variable()));
        if (v.type == "void") {
            reportError(ctx->getStart()->getLine(), "Void function used in expression");
        }
        ExprResult res;
        res.type = v.type;
        res.text = v.text + "++";
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": factor : variable INCOP\n\n" + res.text + "\n\n");
        return res;
    }

    any visitFactor7(CSubsetParser::Factor7Context *ctx) override {
        auto v = any_cast<VarResult>(visit(ctx->variable()));
        if (v.type == "void") {
            reportError(ctx->getStart()->getLine(), "Void function used in expression");
        }
        ExprResult res;
        res.type = v.type;
        res.text = v.text + "--";
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": factor : variable DECOP\n\n" + res.text + "\n\n");
        return res;
    }

    any visitArgument_list1(CSubsetParser::Argument_list1Context *ctx) override {
        auto aRes = any_cast<ArgResult>(visit(ctx->arguments()));
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": argument_list : arguments\n\n" + aRes.text + "\n\n");
        return aRes;
    }

    any visitArgument_list2(CSubsetParser::Argument_list2Context *ctx) override {
        ArgResult res;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": argument_list : \n\n\n\n");
        return res;
    }

    any visitArguments1(CSubsetParser::Arguments1Context *ctx) override {
        auto aRes = any_cast<ArgResult>(visit(ctx->arguments()));
        auto e = any_cast<ExprResult>(visit(ctx->logic_expression()));
        if (e.type == "void") {
            reportError(ctx->getStart()->getLine(), "Void function used in expression");
        }
        aRes.types.push_back(e.type);
        aRes.text += "," + e.text;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": arguments : arguments COMMA logic_expression\n\n" + aRes.text + "\n\n");
        return aRes;
    }

    any visitArguments2(CSubsetParser::Arguments2Context *ctx) override {
        auto e = any_cast<ExprResult>(visit(ctx->logic_expression()));
        if (e.type == "void") {
            reportError(ctx->getStart()->getLine(), "Void function used in expression");
        }
        ArgResult res;
        res.types.push_back(e.type);
        res.text = e.text;
        reportLog("Line " + to_string(ctx->getStart()->getLine()) + ": arguments : logic_expression\n\n" + res.text + "\n\n");
        return res;
    }
};
