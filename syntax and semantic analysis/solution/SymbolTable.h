#pragma once
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
using namespace std;
extern std::ofstream logfile;
class SymbolInfo
{
private:
    string name;
    string type;
    SymbolInfo* next;
    string extra_info;
    bool is_defined;

public:
    SymbolInfo(string name, string type)
        : name(name), type(type), next(nullptr), extra_info(""), is_defined(false) {}

    string get_name() { return name; }
    string get_type() { return type; }
    SymbolInfo* get_next() { return next; }
    string get_extra_info() { return extra_info; }
    bool get_is_defined() { return is_defined; }

    void set_name(string n) { name = n; }
    void set_type(string t) { type = t; }
    void set_next(SymbolInfo* n) { next = n; }
    void set_extra_info(string info) { extra_info = info; }
    void set_is_defined(bool def) { is_defined = def; }

    string get_print_string() {
        return "< " + name + " , ID >";
    }
    
    bool is_array() {
        return extra_info.find("array") == 0;
    }
    int get_array_size() {
        if (!is_array()) return -1;
        size_t colon = extra_info.find(':');
        if (colon != string::npos) {
            return stoi(extra_info.substr(colon + 1));
        }
        return -1;
    }
    bool is_function() {
        return extra_info.find("function") == 0;
    }
    string get_return_type() {
        if (!is_function()) return "";
        size_t first = extra_info.find(',');
        if (first == string::npos) return "";
        size_t second = extra_info.find(',', first + 1);
        if (second == string::npos) return extra_info.substr(first + 1);
        return extra_info.substr(first + 1, second - first - 1);
    }
    vector<string> get_param_types() {
        vector<string> params;
        if (!is_function()) return params;
        size_t first = extra_info.find(',');
        if (first == string::npos) return params;
        size_t second = extra_info.find(',', first + 1);
        if (second == string::npos) return params;
        
        string p_str = extra_info.substr(second + 1);
        stringstream ss(p_str);
        string item;
        while (getline(ss, item, ',')) {
            if (!item.empty()) params.push_back(item);
        }
        return params;
    }
};

class ScopeTable
{
private:
    int num_buckets;
    SymbolInfo** buckets;
    ScopeTable* parent_scope;
    string scope_id;
    int children_count;

public:
    ScopeTable(int n, ScopeTable* parent)
        : num_buckets(n), parent_scope(parent), children_count(0)
    {
        buckets = new SymbolInfo*[n];
        for (int i = 0; i < n; i++) {
            buckets[i] = nullptr;
        }
        if (parent == nullptr) {
            scope_id = "1";
        } else {
            parent->children_count++;
            scope_id = parent->scope_id + "." + to_string(parent->children_count);
        }
    }

    string get_scope_id() { return scope_id; }
    ScopeTable* get_parent() { return parent_scope; }

    int hashOf(const std::string& name) {
    unsigned long sum = 0;
    for (char c : name) sum += (unsigned char)c;
    return (int)(sum % num_buckets);
}

    bool insert(string name, string type, string extra_info,
                int& bucket_pos, int& chain_pos)
    {
        int bucket_idx = hashOf(name);
        SymbolInfo* temp = buckets[bucket_idx];
        SymbolInfo* last = nullptr;
        int pos = 0;

        while (temp != nullptr) {
            if (temp->get_name() == name) {
                return false;
            }
            last = temp;
            temp = temp->get_next();
            pos++;
        }

        SymbolInfo* new_symbol = new SymbolInfo(name, type);
        new_symbol->set_extra_info(extra_info);

        if (last == nullptr) {
            buckets[bucket_idx] = new_symbol;
            chain_pos = 0;
        } else {
            last->set_next(new_symbol);
            chain_pos = pos;
        }

        bucket_pos = bucket_idx;
        return true;
    }

    SymbolInfo* lookup(string name, int& bucket_pos, int& chain_pos) {
        int bucket_idx = hashOf(name);
        SymbolInfo* temp = buckets[bucket_idx];
        int pos = 0;

        while (temp != nullptr) {
            if (temp->get_name() == name) {
                bucket_pos = bucket_idx;
                chain_pos = pos;
                return temp;
            }
            temp = temp->get_next();
            pos++;
        }
        return nullptr;
    }

    bool delete_symbol(string name, int& bucket_pos, int& chain_pos) {
        int bucket_idx = hashOf(name);
        SymbolInfo* temp = buckets[bucket_idx];
        SymbolInfo* prev = nullptr;
        int pos = 0;

        while (temp != nullptr) {
            if (temp->get_name() == name) {
                bucket_pos = bucket_idx;
                chain_pos = pos;

                if (prev == nullptr) {
                    buckets[bucket_idx] = temp->get_next();
                } else {
                    prev->set_next(temp->get_next());
                }
                delete temp;
                return true;
            }
            prev = temp;
            temp = temp->get_next();
            pos++;
        }
        return false;
    }

    void print() {
        extern std::ofstream logfile;
        if (logfile.is_open()) {
            logfile << "\n\nScopeTable # " << scope_id << endl;
            for (int i = 0; i < num_buckets; i++) {
                if (buckets[i] == nullptr) continue;
                logfile << " " << i << " --> ";
                SymbolInfo* temp = buckets[i];
                while (temp != nullptr) {
                    logfile << temp->get_print_string() << " ";
                    temp = temp->get_next();
                }
                logfile << endl;
            }
            logfile << endl;
        } else {
            cout << "\n\nScopeTable # " << scope_id << endl;
            for (int i = 0; i < num_buckets; i++) {
                if (buckets[i] == nullptr) continue;
                cout << " " << i << " --> ";
                SymbolInfo* temp = buckets[i];
                while (temp != nullptr) {
                    cout << temp->get_print_string() << " ";
                    temp = temp->get_next();
                }
                cout << endl;
            }
            cout << endl;
        }
    }

    ~ScopeTable() {
        for (int i = 0; i < num_buckets; i++) {
            SymbolInfo* current = buckets[i];
            while (current != nullptr) {
                SymbolInfo* next = current->get_next();
                delete current;
                current = next;
            }
        }
        delete[] buckets;
    }
};

class SymbolTable
{
private:
    int bucket_size;
    ScopeTable* current_scope;

public:
    SymbolTable(int n) : bucket_size(n), current_scope(nullptr) {
        enter_scope();
    }

    void enter_scope() {
        ScopeTable* new_scope = new ScopeTable(bucket_size, current_scope);
        current_scope = new_scope;
    }

    bool exit_scope() {
        if (current_scope->get_parent() == nullptr) {
            return false;
        }
        ScopeTable* temp = current_scope;
        current_scope = current_scope->get_parent();
        delete temp;
        return true;
    }

    bool is_root_scope() {
        return current_scope->get_parent() == nullptr;
    }

    bool insert(string name, string type, string extra_info) {
        int bucket_pos, chain_pos;
        return current_scope->insert(name, type, extra_info, bucket_pos, chain_pos);
    }

    bool remove(string name) {
        int bucket_pos, chain_pos;
        return current_scope->delete_symbol(name, bucket_pos, chain_pos);
    }

    SymbolInfo* lookup(string name) {
        ScopeTable* scope = current_scope;
        while (scope != nullptr) {
            int bucket_pos, chain_pos;
            SymbolInfo* result = scope->lookup(name, bucket_pos, chain_pos);
            if (result != nullptr) {
                return result;
            }
            scope = scope->get_parent();
        }
        return nullptr;
    }

    void print_current() {
        current_scope->print();
    }

    void print_all() {
        ScopeTable* scope = current_scope;
        while (scope != nullptr) {
            scope->print();
            scope = scope->get_parent();
        }
    }

    ~SymbolTable() {
        while (current_scope != nullptr) {
            ScopeTable* temp = current_scope;
            current_scope = current_scope->get_parent();
            delete temp;
        }
    }
};
