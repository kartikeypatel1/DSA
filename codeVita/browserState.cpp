#include <algorithm>
#include <iostream>
#include <map>
#include <string>
#include <vector>

using namespace std;

struct Tab {
    int id;
    vector<string> history;
    int idx;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    map<int, Tab> open_tabs;
    vector<Tab> closed_stack;

    open_tabs[1] = {1, {"HOME"}, 0};
    int active_id = 1;
    int new_count = 0;

    for (int i = 0; i < n; ++i) {
        string op;
        cin >> op;

        if (op == "VISIT") {
            string x;
            cin >> x;
            if (active_id != -1) {
                Tab &t = open_tabs[active_id];
                t.history.resize(t.idx + 1);
                t.history.push_back(x);
                t.idx++;
            }
        } else if (op == "BACK") {
            int k;
            cin >> k;
            if (active_id != -1) {
                Tab &t = open_tabs[active_id];
                t.idx = max(0, t.idx - k);
            }
        } else if (op == "FORWARD") {
            int k;
            cin >> k;
            if (active_id != -1) {
                Tab &t = open_tabs[active_id];
                t.idx = min((int)t.history.size() - 1, t.idx + k);
            }
        } else if (op == "NEW") {
            string x;
            cin >> x;
            new_count++;
            int id = 1 + new_count;
            open_tabs[id] = {id, {x}, 0};
            active_id = id;
        } else if (op == "SWITCH") {
            int t_id;
            cin >> t_id;
            if (active_id != -1 && open_tabs.count(t_id)) {
                active_id = t_id;
            }
        } else if (op == "CLOSE") {
            if (active_id != -1) {
                closed_stack.push_back(open_tabs[active_id]);
                open_tabs.erase(active_id);
                if (open_tabs.empty()) {
                    active_id = -1;
                } else {
                    active_id = open_tabs.rbegin()->first;
                }
            }
        } else if (op == "RESTORE") {
            if (!closed_stack.empty()) {
                Tab t = closed_stack.back();
                closed_stack.pop_back();
                open_tabs[t.id] = t;
                active_id = t.id;
            }
        }
    }

    if (open_tabs.empty()) {
        cout << "EMPTY";
    } else {
        cout << open_tabs.size() << " " << active_id << "\n";
        bool first = true;
        for (const auto &entry : open_tabs) {
            if (!first) cout << " ";
            cout << entry.first;
            first = false;
        }
    }

    return 0;
}