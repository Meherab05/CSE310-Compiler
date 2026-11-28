#include <iostream>
#include <string>
using namespace std;

class SymbolInfo
{
private:
    string name;
    string type;
    SymbolInfo* next;
    string extra_info;

public:
    SymbolInfo(string name, string type)
        : name(name), type(type), next(nullptr), extra_info("") {}

    string get_name() { return name; }
    string get_type() { return type; }
    SymbolInfo* get_next() { return next; }
    string get_extra_info() { return extra_info; }

    void set_name(string n) { name = n; }
    void set_type(string t) { type = t; }
    void set_next(SymbolInfo* n) { next = n; }
    void set_extra_info(string info) { extra_info = info; }

    string get_print_string() {
        if (extra_info.empty()) {
            return "<" + name + "," + type + ">";
        }
        return "<" + name + "," + type + "," + extra_info + ">";
    }
};
