#pragma once
#include "SymbolTable.h"
#include "CSubsetBaseVisitor.h"
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <utility>

using namespace std;
extern std::ofstream errorfile;
extern std::ofstream codefile;

class CSubset : public CSubsetBaseVisitor {
private:
    antlr4::TokenStream* tokens;
    SymbolTable st;
    string current_decl_type = "";
    string current_func_name = "";
    bool code_seg_written = false;
    int nextLocalOffset = -4;
    int nextParamOffset = 8;
    int label_count = 0;

    string newLabel() {
        return "L" + to_string(label_count++);
    }

public:
    CSubset(antlr4::TokenStream* tokens) : tokens(tokens), st(30) {}

    any visitStart(CSubsetParser::StartContext *ctx) override {
        visit(ctx->program());
        codefile << "\ninclude 'printProc.lib'\n";
        return nullptr;
    }

    any visitProgram1(CSubsetParser::Program1Context *ctx) override {
        visit(ctx->program());
        visit(ctx->unit());
        return nullptr;
    }

    any visitProgram2(CSubsetParser::Program2Context *ctx) override {
        visit(ctx->unit());
        return nullptr;
    }

    any visitUnit1(CSubsetParser::Unit1Context *ctx) override {
        visit(ctx->var_declaration());
        return nullptr;
    }

    any visitUnit3(CSubsetParser::Unit3Context *ctx) override {
        visit(ctx->func_definition());
        return nullptr;
    }

    any visitFunc_definition2(CSubsetParser::Func_definition2Context *ctx) override {
        string retType = ctx->type_specifier()->getText();
        string name = ctx->ID()->getText();
        st.insert(name, "function", "function," + retType);

        st.enter_scope();
        nextLocalOffset = -4;
        nextParamOffset = 8;
        current_func_name = name;

        if (!code_seg_written) {
            codefile << "\nsegment readable executable\n";
            code_seg_written = true;
        }

        codefile << name << ":\n";
        codefile << "\tPUSH EBP\n";
        codefile << "\tMOV EBP, ESP\n";

        visit(ctx->compound_statement());

        codefile << name << "_exit:\n";
        if (name == "main") {
            codefile << "\tMOV EBX, EAX\n";
            codefile << "\tMOV EAX, 1\n";
            codefile << "\tINT 0x80\n";
            codefile << "\tMOV ESP, EBP\n";
            codefile << "\tPOP EBP\n";
            codefile << "\tRET\n";
        } else {
            codefile << "\tMOV ESP, EBP\n";
            codefile << "\tPOP EBP\n";
            codefile << "\tRET\n";
        }

        st.exit_scope();
        return nullptr;
    }

    any visitCompound_statement1(CSubsetParser::Compound_statement1Context *ctx) override {
        visit(ctx->statements());
        return nullptr;
    }

    any visitCompound_statement2(CSubsetParser::Compound_statement2Context *ctx) override {
        return nullptr;
    }

    any visitVar_declaration(CSubsetParser::Var_declarationContext *ctx) override {
        visit(ctx->type_specifier());
        visit(ctx->declaration_list());
        return nullptr;
    }

    any visitType_specifier1(CSubsetParser::Type_specifier1Context *ctx) override {
        current_decl_type = ctx->getText();
        return nullptr;
    }

    any visitType_specifier2(CSubsetParser::Type_specifier2Context *ctx) override {
        current_decl_type = ctx->getText();
        return nullptr;
    }

    any visitDeclaration_list1(CSubsetParser::Declaration_list1Context *ctx) override {
        visit(ctx->declaration_list());
        string name = ctx->ID()->getText();
        st.insert(name, current_decl_type, "");
        SymbolInfo* si = st.lookup(name);
        if (si) {
            if (st.is_root_scope()) {
                si->set_global();
                codefile << "\t" << name << " dd 1 dup (0)\n";
            } else {
                si->set_stack_offset(nextLocalOffset);
                nextLocalOffset -= 4;
                codefile << "\tSUB ESP, 4\n";
            }
        }
        return nullptr;
    }

    any visitDeclaration_list3(CSubsetParser::Declaration_list3Context *ctx) override {
        string name = ctx->ID()->getText();
        st.insert(name, current_decl_type, "");
        SymbolInfo* si = st.lookup(name);
        if (si) {
            if (st.is_root_scope()) {
                si->set_global();
                codefile << "\t" << name << " dd 1 dup (0)\n";
            } else {
                si->set_stack_offset(nextLocalOffset);
                nextLocalOffset -= 4;
                codefile << "\tSUB ESP, 4\n";
            }
        }
        return nullptr;
    }

    any visitStatements1(CSubsetParser::Statements1Context *ctx) override {
        visit(ctx->statement());
        return nullptr;
    }

    any visitStatements2(CSubsetParser::Statements2Context *ctx) override {
        visit(ctx->statements());
        visit(ctx->statement());
        return nullptr;
    }

    any visitStatement1(CSubsetParser::Statement1Context *ctx) override {
        codefile << "\t; line " << ctx->getStart()->getLine() << "\n";
        visit(ctx->var_declaration());
        return nullptr;
    }

    any visitStatement2(CSubsetParser::Statement2Context *ctx) override {
        codefile << "\t; line " << ctx->getStart()->getLine() << "\n";
        visit(ctx->expression_statement());
        return nullptr;
    }

    any visitStatement3(CSubsetParser::Statement3Context *ctx) override {
        codefile << "\t; line " << ctx->getStart()->getLine() << "\n";
        st.enter_scope();
        visit(ctx->compound_statement());
        st.exit_scope();
        return nullptr;
    }

    any visitStatement8(CSubsetParser::Statement8Context *ctx) override {
        codefile << "\t; line " << ctx->getStart()->getLine() << "\n";
        string name = ctx->ID()->getText();
        SymbolInfo* si = st.lookup(name);
        if (si) {
            if (si->isGlobalVar()) {
                codefile << "\tMOV EAX, [" << name << "]\n";
            } else {
                int off = si->get_stack_offset();
                if (off < 0) codefile << "\tMOV EAX, [EBP-" << (-off) << "]\n";
                else codefile << "\tMOV EAX, [EBP+" << off << "]\n";
            }
            codefile << "\tCALL print_number\n";
        }
        return nullptr;
    }

    any visitStatement9(CSubsetParser::Statement9Context *ctx) override {
        codefile << "\t; line " << ctx->getStart()->getLine() << "\n";
        visit(ctx->expression());
        codefile << "\tJMP " << current_func_name << "_exit\n";
        return nullptr;
    }

    any visitExpression_statement1(CSubsetParser::Expression_statement1Context *ctx) override {
        return nullptr;
    }

    any visitExpression_statement2(CSubsetParser::Expression_statement2Context *ctx) override {
        visit(ctx->expression());
        return nullptr;
    }

    any visitVariable1(CSubsetParser::Variable1Context *ctx) override {
        string name = ctx->ID()->getText();
        return name;
    }

    any visitExpression1(CSubsetParser::Expression1Context *ctx) override {
        visit(ctx->logic_expression());
        return nullptr;
    }

    any visitExpression2(CSubsetParser::Expression2Context *ctx) override {
        string varName = any_cast<string>(visit(ctx->variable()));
        visit(ctx->logic_expression());
        SymbolInfo* si = st.lookup(varName);
        if (si) {
            if (si->isGlobalVar()) {
                codefile << "\tMOV [" << varName << "], EAX\n";
            } else {
                int off = si->get_stack_offset();
                if (off < 0) codefile << "\tMOV [EBP-" << (-off) << "], EAX\n";
                else codefile << "\tMOV [EBP+" << off << "], EAX\n";
            }
        }
        return nullptr;
    }

    any visitLogic_expression1(CSubsetParser::Logic_expression1Context *ctx) override {
        visit(ctx->rel_expression());
        return nullptr;
    }

    any visitLogic_expression2(CSubsetParser::Logic_expression2Context *ctx) override {
        string op = ctx->LOGICOP()->getText();
        string Lskip = newLabel();
        string Lnext = newLabel();

        if (op == "&&") {
            // Evaluate left operand
            visit(ctx->rel_expression(0));
            codefile << "\tTEST EAX, EAX\n";
            codefile << "\tJE " << Lskip << "\n";

            // Evaluate right operand (only reached if left != 0)
            visit(ctx->rel_expression(1));
            codefile << "\tTEST EAX, EAX\n";
            codefile << "\tJE " << Lskip << "\n";

            codefile << "\tMOV EAX, 1\n";
            codefile << "\tJMP " << Lnext << "\n";

            codefile << Lskip << ":\n";
            codefile << "\tMOV EAX, 0\n";
            codefile << Lnext << ":\n";
        } else if (op == "||") {
            // Evaluate left operand
            visit(ctx->rel_expression(0));
            codefile << "\tTEST EAX, EAX\n";
            codefile << "\tJNE " << Lskip << "\n";

            // Evaluate right operand (only reached if left == 0)
            visit(ctx->rel_expression(1));
            codefile << "\tTEST EAX, EAX\n";
            codefile << "\tJNE " << Lskip << "\n";

            codefile << "\tMOV EAX, 0\n";
            codefile << "\tJMP " << Lnext << "\n";

            codefile << Lskip << ":\n";
            codefile << "\tMOV EAX, 1\n";
            codefile << Lnext << ":\n";
        }
        return nullptr;
    }

    any visitRel_expression1(CSubsetParser::Rel_expression1Context *ctx) override {
        visit(ctx->simple_expression());
        return nullptr;
    }

    any visitRel_expression2(CSubsetParser::Rel_expression2Context *ctx) override {
        visit(ctx->simple_expression(0));
        codefile << "\tPUSH EAX\n";
        visit(ctx->simple_expression(1));
        codefile << "\tMOV EBX, EAX\n";
        codefile << "\tPOP EAX\n";
        codefile << "\tCMP EAX, EBX\n";

        string Ltrue = newLabel();
        string Lend = newLabel();
        string op = ctx->RELOP()->getText();

        if (op == "<") codefile << "\tJL " << Ltrue << "\n";
        else if (op == "<=") codefile << "\tJLE " << Ltrue << "\n";
        else if (op == ">") codefile << "\tJG " << Ltrue << "\n";
        else if (op == ">=") codefile << "\tJGE " << Ltrue << "\n";
        else if (op == "==") codefile << "\tJE " << Ltrue << "\n";
        else if (op == "!=") codefile << "\tJNE " << Ltrue << "\n";

        codefile << "\tMOV EAX, 0\n";
        codefile << "\tJMP " << Lend << "\n";
        codefile << Ltrue << ":\n";
        codefile << "\tMOV EAX, 1\n";
        codefile << Lend << ":\n";
        return nullptr;
    }

    any visitSimple_expression1(CSubsetParser::Simple_expression1Context *ctx) override {
        visit(ctx->term());
        return nullptr;
    }

    any visitSimple_expression2(CSubsetParser::Simple_expression2Context *ctx) override {
        visit(ctx->simple_expression());
        codefile << "\tPUSH EAX\n";
        visit(ctx->term());
        codefile << "\tMOV EBX, EAX\n";
        codefile << "\tPOP EAX\n";
        string op = ctx->ADDOP()->getText();
        if (op == "+") {
            codefile << "\tADD EAX, EBX\n";
        } else if (op == "-") {
            codefile << "\tSUB EAX, EBX\n";
        }
        return nullptr;
    }

    any visitTerm1(CSubsetParser::Term1Context *ctx) override {
        visit(ctx->unary_expression());
        return nullptr;
    }

    any visitTerm2(CSubsetParser::Term2Context *ctx) override {
        visit(ctx->term());
        codefile << "\tPUSH EAX\n";
        visit(ctx->unary_expression());
        codefile << "\tMOV EBX, EAX\n";
        codefile << "\tPOP EAX\n";
        string op = ctx->MULOP()->getText();
        if (op == "*") {
            codefile << "\tIMUL EAX, EBX\n";
        } else if (op == "/") {
            codefile << "\tCDQ\n";
            codefile << "\tIDIV EBX\n";
        } else if (op == "%") {
            codefile << "\tCDQ\n";
            codefile << "\tIDIV EBX\n";
            codefile << "\tMOV EAX, EDX\n";
        }
        return nullptr;
    }

    any visitUnary_expression1(CSubsetParser::Unary_expression1Context *ctx) override {
        visit(ctx->unary_expression());
        string op = ctx->ADDOP()->getText();
        if (op == "-") {
            codefile << "\tNEG EAX\n";
        }
        return nullptr;
    }

    any visitUnary_expression2(CSubsetParser::Unary_expression2Context *ctx) override {
        visit(ctx->unary_expression());
        string Ltrue = newLabel();
        string Lend = newLabel();
        codefile << "\tTEST EAX, EAX\n";
        codefile << "\tJNE " << Ltrue << "\n";
        codefile << "\tMOV EAX, 1\n";
        codefile << "\tJMP " << Lend << "\n";
        codefile << Ltrue << ":\n";
        codefile << "\tMOV EAX, 0\n";
        codefile << Lend << ":\n";
        return nullptr;
    }

    any visitUnary_expression3(CSubsetParser::Unary_expression3Context *ctx) override {
        visit(ctx->factor());
        return nullptr;
    }

    any visitFactor1(CSubsetParser::Factor1Context *ctx) override {
        string varName = any_cast<string>(visit(ctx->variable()));
        SymbolInfo* si = st.lookup(varName);
        if (si) {
            if (si->isGlobalVar()) {
                codefile << "\tMOV EAX, [" << varName << "]\n";
            } else {
                int off = si->get_stack_offset();
                if (off < 0) codefile << "\tMOV EAX, [EBP-" << (-off) << "]\n";
                else codefile << "\tMOV EAX, [EBP+" << off << "]\n";
            }
        }
        return nullptr;
    }

    any visitFactor3(CSubsetParser::Factor3Context *ctx) override {
        visit(ctx->expression());
        return nullptr;
    }

    any visitFactor4(CSubsetParser::Factor4Context *ctx) override {
        string val = ctx->CONST_INT()->getText();
        codefile << "\tMOV EAX, " << val << "\n";
        return nullptr;
    }

    any visitFactor5(CSubsetParser::Factor5Context *ctx) override {
        string val = ctx->CONST_FLOAT()->getText();
        codefile << "\tMOV EAX, " << val << "\n";
        return nullptr;
    }

    any visitFactor6(CSubsetParser::Factor6Context *ctx) override {
        string varName = any_cast<string>(visit(ctx->variable()));
        SymbolInfo* si = st.lookup(varName);
        if (si) {
            if (si->isGlobalVar()) {
                codefile << "\tMOV EAX, [" << varName << "]\n";
                codefile << "\tINC dword [" << varName << "]\n";
            } else {
                int off = si->get_stack_offset();
                if (off < 0) {
                    codefile << "\tMOV EAX, [EBP-" << (-off) << "]\n";
                    codefile << "\tINC dword [EBP-" << (-off) << "]\n";
                } else {
                    codefile << "\tMOV EAX, [EBP+" << off << "]\n";
                    codefile << "\tINC dword [EBP+" << off << "]\n";
                }
            }
        }
        return nullptr;
    }

    any visitFactor7(CSubsetParser::Factor7Context *ctx) override {
        string varName = any_cast<string>(visit(ctx->variable()));
        SymbolInfo* si = st.lookup(varName);
        if (si) {
            if (si->isGlobalVar()) {
                codefile << "\tMOV EAX, [" << varName << "]\n";
                codefile << "\tDEC dword [" << varName << "]\n";
            } else {
                int off = si->get_stack_offset();
                if (off < 0) {
                    codefile << "\tMOV EAX, [EBP-" << (-off) << "]\n";
                    codefile << "\tDEC dword [EBP-" << (-off) << "]\n";
                } else {
                    codefile << "\tMOV EAX, [EBP+" << off << "]\n";
                    codefile << "\tDEC dword [EBP+" << off << "]\n";
                }
            }
        }
        return nullptr;
    }
};
