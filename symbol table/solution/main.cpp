#include <cstdio>
#include <cstring>
#include <sstream>

#include "SymbolTable.cpp"

int main(int argc, char* argv[])
{
    if (argc >= 2) {
        freopen(argv[1], "r", stdin);
    }
    if (argc >= 3) {
        freopen(argv[2], "w", stdout);
    }

    int bucket_count;
    cin >> bucket_count;


    string dummy;
    getline(cin, dummy);

    SymbolTable st(bucket_count);

    int cmd_count = 0;
    string line;

    while (getline(cin, line)) {
        while (!line.empty() && (line.back() == '\r' || line.back() == '\n')) {
            line.pop_back();
        }
        stringstream ss(line);
        string tokens[100];
        int token_count = 0;
        string tok;
        while (ss >> tok) {
            tokens[token_count++] = tok;
        }

        if (token_count == 0) continue;

        string cmd = tokens[0];

        string echo_line = "";
        for (int i = 0; i < token_count; i++) {
            if (i > 0) echo_line += " ";
            echo_line += tokens[i];
        }

        if (cmd == "Q") {
            cmd_count++;
            cout << "Cmd " << cmd_count << ": " << echo_line << endl;
            break;
        }
        else if (cmd == "I") {
            if (token_count < 3) {
                cmd_count++;
                cout << "Cmd " << cmd_count << ": " << echo_line << endl;
                cout << "\tNumber of parameters mismatch for the command I" << endl;
                continue;
            }

            cmd_count++;
            cout << "Cmd " << cmd_count << ": " << echo_line << endl;

            string name = tokens[1];
            string type = tokens[2];
            string extra_info = "";

            if (type == "FUNCTION") {
                if (token_count >= 4) {
                    extra_info = tokens[3] + "<==(";
                    for (int i = 4; i < token_count; i++) {
                        if (i > 4) extra_info += ",";
                        extra_info += tokens[i];
                    }
                    extra_info += ")";
                }
            }
            else if (type == "STRUCT" || type == "UNION") {
                if (token_count >= 5) {
                    extra_info = "{";
                    for (int i = 3; i + 1 < token_count; i += 2) {
                        if (i > 3) extra_info += ",";
                        extra_info += "(" + tokens[i] + "," + tokens[i + 1] + ")";
                    }
                    extra_info += "}";
                }
            }

            st.insert(name, type, extra_info);
        }

        else if (cmd == "L") {
            if (token_count != 2) {
                cmd_count++;
                cout << "Cmd " << cmd_count << ": " << echo_line << endl;
                cout << "\tNumber of parameters mismatch for the command L" << endl;
                continue;
            }

            cmd_count++;
            cout << "Cmd " << cmd_count << ": " << echo_line << endl;
            st.lookup(tokens[1]);
        }

        else if (cmd == "D") {
            if (token_count != 2) {
                cmd_count++;
                cout << "Cmd " << cmd_count << ": " << echo_line << endl;
                cout << "\tNumber of parameters mismatch for the command D" << endl;
                continue;
            }

            cmd_count++;
            cout << "Cmd " << cmd_count << ": " << echo_line << endl;
            st.remove(tokens[1]);
        }

        else if (cmd == "P") {
            if (token_count < 2 || (tokens[1] != "A" && tokens[1] != "C")) {
                continue;
            }

            cmd_count++;
            cout << "Cmd " << cmd_count << ": " << echo_line << endl;

            if (tokens[1] == "A") {
                st.print_all();
            } else {
                st.print_current();
            }
        }

        else if (cmd == "S") {
            cmd_count++;
            cout << "Cmd " << cmd_count << ": " << echo_line << endl;
            st.enter_scope();
        }

        else if (cmd == "E") {
            if (st.is_root_scope()) {
                continue;
            }

            cmd_count++;
            cout << "Cmd " << cmd_count << ": " << echo_line << endl;
            st.exit_scope();
        }
    }

    return 0;
}
