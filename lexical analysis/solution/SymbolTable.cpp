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
            return "< " + name + " : " + type + " >";
        }
        return "< " + name + " : " + type + " : " + extra_info + " >";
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

    unsigned int SDBMHash(string str) {
        unsigned int hash = 0;
        auto *p = (unsigned char *) str.c_str();
        int c = 0;
        while ((c = *p++)) {
            hash = c + (hash << 6) + (hash << 16) - hash;
        }
        return hash % num_buckets;
    }

    bool insert(string name, string type, string extra_info,
                int& bucket_pos, int& chain_pos)
    {
        int bucket_idx = SDBMHash(name);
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
        int bucket_idx = SDBMHash(name);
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
        int bucket_idx = SDBMHash(name);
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
        cout << "ScopeTable # " << scope_id << endl;
        for (int i = 0; i < num_buckets; i++) {
            if (buckets[i] == nullptr) continue;
            cout << i << " --> ";
            SymbolInfo* temp = buckets[i];
            while (temp != nullptr) {
                cout << temp->get_print_string();
                temp = temp->get_next();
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
        bool result = current_scope->insert(name, type, extra_info,
                                             bucket_pos, chain_pos);
        if (!result) {
            current_scope->lookup(name, bucket_pos, chain_pos);
            cout << "< " << name << " : " << type << " > already exists in ScopeTable# "
                 << current_scope->get_scope_id() << " at position " << bucket_pos << ", " << chain_pos << endl << endl;
        }
        return result;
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
        cout << endl;
    }

    ~SymbolTable() {
        while (current_scope != nullptr) {
            ScopeTable* temp = current_scope;
            current_scope = current_scope->get_parent();
            delete temp;
        }
    }
};
