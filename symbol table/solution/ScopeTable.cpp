#include "SymbolInfo.cpp"

class ScopeTable
{
private:
    int num_buckets;
    SymbolInfo** buckets;
    ScopeTable* parent_scope;
    int scope_id;
    static int scope_count;

public:
    ScopeTable(int n, ScopeTable* parent)
        : num_buckets(n), parent_scope(parent)
    {
        scope_id = ++scope_count;
        buckets = new SymbolInfo*[n];
        for (int i = 0; i < n; i++) {
            buckets[i] = nullptr;
        }
    }

    int get_scope_id() { return scope_id; }
    ScopeTable* get_parent() { return parent_scope; }

    unsigned int SDBMHash(string str) {
        unsigned int hash = 0;
        unsigned int len = str.length();
        for (unsigned int i = 0; i < len; i++) {
            hash = ((str[i]) + (hash << 6) + (hash << 16) - hash)
                   % (unsigned int)num_buckets;
        }
        return hash;
    }

    bool insert(string name, string type, string extra_info,
                int& bucket_pos, int& chain_pos)
    {
        int bucket_idx = SDBMHash(name);
        SymbolInfo* temp = buckets[bucket_idx];
        SymbolInfo* last = nullptr;
        int pos = 1;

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
            chain_pos = 1;
        } else {
            last->set_next(new_symbol);
            chain_pos = pos;
        }

        bucket_pos = bucket_idx + 1;
        return true;
    }


    SymbolInfo* lookup(string name, int& bucket_pos, int& chain_pos) {
        int bucket_idx = SDBMHash(name);
        SymbolInfo* temp = buckets[bucket_idx];
        int pos = 1;

        while (temp != nullptr) {
            if (temp->get_name() == name) {
                bucket_pos = bucket_idx + 1;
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
        int pos = 1;

        while (temp != nullptr) {
            if (temp->get_name() == name) {
                bucket_pos = bucket_idx + 1;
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

    void print(int indent_level) {
        string indent(indent_level, '\t');

        cout << indent << "ScopeTable# " << scope_id << endl;

        for (int i = 0; i < num_buckets; i++) {
            cout << indent << (i + 1) << "--> ";
            SymbolInfo* temp = buckets[i];
            while (temp != nullptr) {
                cout << temp->get_print_string() << " ";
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

int ScopeTable::scope_count = 0;

