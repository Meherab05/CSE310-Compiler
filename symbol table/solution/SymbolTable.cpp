#include "ScopeTable.cpp"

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
        cout << "\tScopeTable# " << current_scope->get_scope_id() << " created" << endl;
    }

    bool exit_scope() {
        if (current_scope->get_parent() == nullptr) {
            return false;
        }
        ScopeTable* temp = current_scope;
        current_scope = current_scope->get_parent();
        cout << "\tScopeTable# " << temp->get_scope_id() << " removed" << endl;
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
        if (result) {
            cout << "\tInserted in ScopeTable# " << current_scope->get_scope_id()
                 << " at position " << bucket_pos << ", " << chain_pos << endl;
        } else {
            cout << "\t'" << name << "' already exists in the current ScopeTable" << endl;
        }
        return result;
    }

    bool remove(string name) {
        int bucket_pos, chain_pos;
        bool result = current_scope->delete_symbol(name, bucket_pos, chain_pos);
        if (result) {
            cout << "\tDeleted '" << name << "' from ScopeTable# "
                 << current_scope->get_scope_id()
                 << " at position " << bucket_pos << ", " << chain_pos << endl;
        } else {
            cout << "\tNot found in the current ScopeTable" << endl;
        }
        return result;
    }

    SymbolInfo* lookup(string name) {
        ScopeTable* scope = current_scope;
        while (scope != nullptr) {
            int bucket_pos, chain_pos;
            SymbolInfo* result = scope->lookup(name, bucket_pos, chain_pos);
            if (result != nullptr) {
                cout << "\t'" << name << "' found in ScopeTable# "
                     << scope->get_scope_id()
                     << " at position " << bucket_pos << ", " << chain_pos << endl;
                return result;
            }
            scope = scope->get_parent();
        }
        cout << "\t'" << name << "' not found in any of the ScopeTables" << endl;
        return nullptr;
    }

    void print_current() {
        current_scope->print(1);
    }

    void print_all() {
        ScopeTable* scope = current_scope;
        int indent = 1;
        while (scope != nullptr) {
            scope->print(indent);
            scope = scope->get_parent();
            indent++;
        }
    }

    ~SymbolTable() {
        while (current_scope != nullptr) {
            ScopeTable* temp = current_scope;
            current_scope = current_scope->get_parent();
            cout << "\tScopeTable# " << temp->get_scope_id() << " removed" << endl;
            delete temp;
        }
    }
};
