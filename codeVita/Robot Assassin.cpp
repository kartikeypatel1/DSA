#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <map>
#include <algorithm>
using namespace std;
const int DR[4] = {-1, 0, 1, 0};
const int DC[4] = {0, 1, 0, -1};

int parse_dir(const string& s) {
    if (s == "north") return 0;
    if (s == "east") return 1;
    if (s == "south") return 2;
    return 3; // west
}

struct Robot {
    string name;
    char team;
    int r, c, dir;
    int strength;
    bool alive;

    bool has_cp;
    int cp_r, cp_c, cp_dir, cp_str;

    string moves;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int R, C;
    if (!(cin >> R >> C)) return 0;

    vector<vector<bool>> obstacle(R, vector<bool>(C, false));
    vector<vector<bool>> checkpoint(R, vector<bool>(C, false));
    map<string, pair<int, int>> start_pos;

    for (int i = 0; i < R; i++) {
        for (int j = 0; j < C; j++) {
            string cell;
            cin >> cell;
            if (cell == "#") {
                obstacle[i][j] = true;
            } else if (cell == ".") {
                // empty
            } else if (cell[0] == 'c') {
                checkpoint[i][j] = true;
            } else {
                start_pos[cell] = {i, j};
            }
        }
    }
    string line;
    getline(cin, line); // consume end of grid line
    while (getline(cin, line)) {
        bool non_empty = false;
        for (char ch : line) if (!isspace((unsigned char)ch)) non_empty = true;
        if (non_empty) break;
    }
    vector<Robot> robots;
    map<string, int> name_to_idx;
    {
        stringstream ss(line);
        string rname;
        while (ss >> rname) {
            Robot rob;
            rob.name = rname;
            rob.team = rname[0];
            rob.r = start_pos[rname].first;
            rob.c = start_pos[rname].second;
            rob.dir = 0;
            rob.strength = 0;
            rob.alive = true;
            rob.has_cp = false;
            name_to_idx[rname] = (int)robots.size();
            robots.push_back(rob);
        }
    }
    int K = (int)robots.size();
    for (int i = 0; i < K; i++) {
        cin >> robots[i].moves;
    }
    for (int i = 0; i < K; i++) {
        string rname, dstr;
        cin >> rname >> dstr;
        robots[name_to_idx[rname]].dir = parse_dir(dstr);
    }
    int M = robots.empty() ? 0 : (int)robots[0].moves.size();
    for (int step = 0; step < M; step++) {
        for (int i = 0; i < K; i++) {
            if (!robots[i].alive) continue;
            char cmd = robots[i].moves[step];
            if (cmd == 'L') {
                robots[i].dir = (robots[i].dir + 3) % 4;
            } else if (cmd == 'R') {
                robots[i].dir = (robots[i].dir + 1) % 4;
            }
            int nr = robots[i].r + DR[robots[i].dir];
            int nc = robots[i].c + DC[robots[i].dir];
            if (nr >= 0 && nr < R && nc >= 0 && nc < C && !obstacle[nr][nc]) {
                robots[i].r = nr;
                robots[i].c = nc;
            }
        }
        vector<pair<int, int>> collected_now;
        for (int i = 0; i < K; i++) {
            if (!robots[i].alive) continue;
            int r = robots[i].r, c = robots[i].c;
            if (checkpoint[r][c]) {
                robots[i].strength += 10;
                robots[i].has_cp = true;
                robots[i].cp_r = r;
                robots[i].cp_c = c;
                robots[i].cp_dir = robots[i].dir;
                robots[i].cp_str = robots[i].strength;
                collected_now.push_back({r, c});
            }
        }
        for (auto& p : collected_now) {
            checkpoint[p.first][p.second] = false;
        }
        vector<bool> destroyed(K, false);
        vector<bool> got_kill(K, false);
        for (int i = 0; i < K; i++) {
            if (!robots[i].alive) continue;
            for (int j = i + 1; j < K; j++) {
                if (!robots[j].alive) continue;
                if (robots[i].r == robots[j].r && robots[i].c == robots[j].c) {
                    if (robots[i].team != robots[j].team) {
                        if (robots[i].strength > robots[j].strength) {
                            destroyed[j] = true;
                            got_kill[i] = true;
                        } else if (robots[j].strength > robots[i].strength) {
                            destroyed[i] = true;
                            got_kill[j] = true;
                        } else {
                            destroyed[i] = true;
                            destroyed[j] = true;
                        }
                    }
                }
            }
        }
        vector<int> target(K, -1);
        for (int i = 0; i < K; i++) {
            if (!robots[i].alive || destroyed[i]) continue;
            int cr = robots[i].r + DR[robots[i].dir];
            int cc = robots[i].c + DC[robots[i].dir];
            while (cr >= 0 && cr < R && cc >= 0 && cc < C && !obstacle[cr][cc]) {
                int hit = -1;
                for (int j = 0; j < K; j++) {
                    if (j != i && robots[j].alive && !destroyed[j] &&
                        robots[j].r == cr && robots[j].c == cc) {
                        hit = j;
                        break;
                    }
                }
                if (hit != -1) {
                    target[i] = hit;
                    break;
                }
                cr += DR[robots[i].dir];
                cc += DC[robots[i].dir];
            }
        }

        for (int i = 0; i < K; i++) {
            int j = target[i];
            if (j == -1 || robots[i].team == robots[j].team) continue;

            if (target[j] == i) {
                if (robots[i].strength > robots[j].strength) {
                    destroyed[j] = true;
                    got_kill[i] = true;
                } else if (robots[i].strength == robots[j].strength) {
                    destroyed[i] = true;
                    destroyed[j] = true;
                }
            } else {
                destroyed[j] = true;
                got_kill[i] = true;
            }
        }
        for (int i = 0; i < K; i++) {
            if (!robots[i].alive) continue;
            if (destroyed[i]) {
                if (robots[i].has_cp) {
                    robots[i].r = robots[i].cp_r;
                    robots[i].c = robots[i].cp_c;
                    robots[i].dir = robots[i].cp_dir;
                    robots[i].strength = robots[i].cp_str;
                } else {
                    robots[i].alive = false;
                }
            } else if (got_kill[i]) {
                robots[i].strength += 5;
            }
        }
    }
    vector<pair<string, int>> survivors;
    for (int i = 0; i < K; i++) {
        if (robots[i].alive) {
            survivors.push_back({robots[i].name, robots[i].strength});
        }
    }
    if (survivors.empty()) {
        cout << 0;
    } else {
        sort(survivors.begin(), survivors.end());
        for (size_t i = 0; i < survivors.size(); i++) {
            if (i > 0) cout << "\n";
            cout << survivors[i].first << " " << survivors[i].second;
        }
    }

    return 0;
}