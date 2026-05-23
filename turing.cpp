#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <map>
#include <queue>
#include <memory>
#include <unordered_set>
#include <algorithm>

using namespace std;

struct Transition {
    char write_sym;
    char dir;
    string next_state;
};

struct State {
    string tape;
    int head;
    string state_name;

    bool operator==(const State& other) const {
        return tape == other.tape && head == other.head && state_name == other.state_name;
    }
};

struct StateHash {
    size_t operator()(const State& s) const {
        return hash<string>()(s.tape) ^ 
              (hash<int>()(s.head) << 1) ^ 
              (hash<string>()(s.state_name) << 2);
    }
};

struct Node {
    State config;
    shared_ptr<Node> parent;
};

int main(int argc, char* argv[]) {
    // Sprawdzenie poprawności argumentów
    if (argc != 3) {
        cerr << "Uzycie: " << argv[0] << " <zawartosc_tasmy> <plik_z_funkcja_przejscia>" << '\n';
        return 1;
    }

    string initial_tape = argv[1];
    string file_name = argv[2];

    // map[stan][odczytany_symbol]
    map<string, map<char, vector<Transition>>> transitions;

    ifstream file(file_name);
    if (!file.is_open()) {
        cerr << "Blad: Nie mozna otworzyc pliku " << file_name << '\n';
        return 1;
    }

    string s1, s2;
    char r, w, d;
    while (file >> s1 >> r >> w >> d >> s2) {
        transitions[s1][r].push_back({w, d, s2});
    }
    file.close();

    //BFS
    queue<shared_ptr<Node>> q;
    unordered_set<State, StateHash> visited;

    State start_state = {initial_tape, 0, "init"};
    if (start_state.tape.empty()) start_state.tape = "_";

    auto start_node = make_shared<Node>(Node{start_state, nullptr});
    q.push(start_node);
    visited.insert(start_state);

    shared_ptr<Node> final_node = nullptr;

    while (!q.empty()) {
        auto curr = q.front();
        q.pop();

        if (curr->config.state_name.find("halt") == 0) {
            final_node = curr;
            break;
        }

        char read_sym = curr->config.tape[curr->config.head];
        string s_name = curr->config.state_name;

        // Jeśli są dostępne przejścia dla aktualnego stanu i odczytywanego symbolu
        if (transitions.count(s_name) && transitions[s_name].count(read_sym)) {
            for (const auto& trans : transitions[s_name][read_sym]) {
                State next_state = curr->config;
                
                // Zapisz symbol
                next_state.tape[next_state.head] = trans.write_sym;

                // Zmień pozycję głowicy
                if (trans.dir == 'L') next_state.head--;
                else if (trans.dir == 'R') next_state.head++;

                // Dodanie symbolu pustego, jeśli głowica wykracza poza taśmę
                if (next_state.head < 0) {
                    next_state.tape = "_" + next_state.tape;
                    next_state.head = 0;
                } else if (next_state.head >= next_state.tape.length()) {
                    next_state.tape += "_";
                }

                //usunięcie zbędnych znaków
                while (next_state.tape.length() > 1 && next_state.tape.back() == '_' && next_state.head < next_state.tape.length() - 1) {
                    next_state.tape.pop_back();
                }
                while (next_state.tape.length() > 1 && next_state.tape.front() == '_' && next_state.head > 0) {
                    next_state.tape.erase(0, 1);
                    next_state.head--;
                }

                next_state.state_name = trans.next_state;

                // Dodanie nowego stanu, jeśli nie był jeszcze odwiedzony
                if (visited.find(next_state) == visited.end()) {
                    visited.insert(next_state);
                    q.push(make_shared<Node>(Node{next_state, curr}));
                }
            }
        }
    }

    // Wyświetlanie wyników
    if (final_node != nullptr) {
        vector<shared_ptr<Node>> path;
        auto current_node = final_node;
        
        while (current_node != nullptr) {
            path.push_back(current_node);
            current_node = current_node->parent;
        }
        reverse(path.begin(), path.end());

        for (const auto& node : path) {
            cout << node->config.tape << " " << node->config.state_name << endl;
            for (int i = 0; i < node->config.head; ++i) {
                cout << " ";
            }
            cout << "^" << endl;
        }
    } else {
        cout << "Brak mozliwego przejscia do stanu koncowego." << endl;
    }

    return 0;
}