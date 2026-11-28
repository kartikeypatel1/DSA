#include <algorithm>
#include <iostream>
#include <queue>
#include <vector>

using namespace std;

enum State {
    DISCARDED,
    WAITING,
    ACTIVE,
    COMPLETED,
    FAILED,
    CANCELLED,
    EXPIRED
};

struct Mission {
    int id;
    int src, dst;
    int demand, need;
    int prio, deadline;
    int createdAt;
    int fails = 0;
    State state = WAITING;

    vector<int> path;
    int dist = 0;
    int escort = -1;
};

struct Event {
    long long time;
    int type; // 1: weather, 2: complete, 3: reopen, 4: cooldown, 5: expire
    int key;
    int seq;
    int delta = 0;
    int token = 0;

    bool operator>(const Event &other) const {
        if (time != other.time) return time > other.time;
        if (type != other.type) return type > other.type;
        if (key != other.key) return key > other.key;
        return seq > other.seq;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, q;
    long long riskLimit, cdTime;
    if (!(cin >> n >> q >> riskLimit >> cdTime)) return 0;

    vector<int> parent(n + 1, 0);
    vector<vector<int>> adj(n + 1);
    for (int i = 2; i <= n; i++) {
        cin >> parent[i];
        adj[parent[i]].push_back(i);
    }

    vector<int> depth(n + 1, 0);
    queue<int> bfs;
    bfs.push(1);
    while (!bfs.empty()) {
        int u = bfs.front();
        bfs.pop();
        for (int v : adj[u]) {
            depth[v] = depth[u] + 1;
            bfs.push(v);
        }
    }

    vector<long long> freeCap(n + 1), risk(n + 1), freeUnits(n + 1);
    for (int i = 1; i <= n; i++) cin >> freeCap[i];
    for (int i = 1; i <= n; i++) cin >> risk[i];
    for (int i = 1; i <= n; i++) cin >> freeUnits[i];

    vector<bool> directBlock(n + 1, false), inCooldown(n + 1, false);
    vector<int> blockVer(n + 1, 0);

    auto isOpen = [&](int z) {
        while (z != 0) {
            if (directBlock[z]) return false;
            z = parent[z];
        }
        return true;
    };

    auto buildRoute = [&](int u, int v) {
        vector<int> leftPath, rightPath;
        int a = u, b = v;
        while (depth[a] > depth[b]) {
            leftPath.push_back(a);
            a = parent[a];
        }
        while (depth[b] > depth[a]) {
            rightPath.push_back(b);
            b = parent[b];
        }
        while (a != b) {
            leftPath.push_back(a);
            rightPath.push_back(b);
            a = parent[a];
            b = parent[b];
        }
        leftPath.push_back(a);
        reverse(rightPath.begin(), rightPath.end());
        leftPath.insert(leftPath.end(), rightPath.begin(), rightPath.end());
        return leftPath;
    };

    auto updateSubtreeRisk = [&](int rootZ, long long delta) {
        queue<int> qu;
        qu.push(rootZ);
        while (!qu.empty()) {
            int u = qu.front();
            qu.pop();
            risk[u] += delta;
            for (int v : adj[u]) qu.push(v);
        }
    };

    vector<Mission> list(1);
    priority_queue<Event, vector<Event>, greater<Event>> pq;

    long long now = 0, totalScore = 0;
    int seqId = 0;

    for (int step = 0; step < q; step++) {
        char cmd;
        cin >> cmd;

        if (cmd == 'A') {
            Mission m;
            m.id = (int)list.size();
            cin >> m.src >> m.dst >> m.demand >> m.need >> m.prio >> m.deadline;
            m.createdAt = (int)now;

            if (m.deadline < now) {
                m.state = DISCARDED;
            } else {
                m.state = WAITING;
                pq.push({(long long)m.deadline + 1, 5, m.id, ++seqId, 0, 0});
            }
            list.push_back(m);
        } else if (cmd == 'D') {
            int best = -1;
            for (int i = 1; i < (int)list.size(); i++) {
                if (list[i].state != WAITING) continue;
                if (best == -1) {
                    best = i;
                } else {
                    const Mission &a = list[i], &b = list[best];
                    if (a.prio != b.prio) {
                        if (a.prio > b.prio) best = i;
                    } else if (a.deadline != b.deadline) {
                        if (a.deadline < b.deadline) best = i;
                    } else if (a.createdAt != b.createdAt) {
                        if (a.createdAt < b.createdAt) best = i;
                    } else if (a.id < b.id) {
                        best = i;
                    }
                }
            }

            if (best != -1) {
                Mission &m = list[best];
                vector<int> route = buildRoute(m.src, m.dst);

                bool openOk = true;
                long long sumRisk = 0, minCap = 1e18;
                for (int z : route) {
                    if (!isOpen(z)) {
                        openOk = false;
                        break;
                    }
                    sumRisk += risk[z];
                    minCap = min(minCap, freeCap[z]);
                }

                if (openOk && sumRisk <= riskLimit &&
                    (m.demand == 0 || minCap >= m.demand)) {
                    int esc = -1, cur = m.src;
                    while (cur != 0) {
                        if (!inCooldown[cur] && isOpen(cur) && freeUnits[cur] >= m.need) {
                            esc = cur;
                            break;
                        }
                        cur = parent[cur];
                    }

                    if (esc != -1) {
                        m.state = ACTIVE;
                        m.path = move(route);
                        m.dist = (int)m.path.size() - 1;
                        m.escort = esc;

                        if (m.demand > 0) {
                            for (int z : m.path) freeCap[z] -= m.demand;
                        }
                        freeUnits[esc] -= m.need;
                        inCooldown[esc] = true;

                        pq.push({now + cdTime, 4, esc, ++seqId, 0, 0});
                        pq.push({now + m.dist + 1, 2, m.id, ++seqId, 0, 0});
                        continue;
                    }
                }

                m.fails++;
                if (m.fails <= 2) {
                    if (m.prio > 0) m.prio--;
                } else {
                    m.state = FAILED;
                }
            }
        } else if (cmd == 'T') {
            long long x;
            cin >> x;
            long long targetTime = now + x;

            while (!pq.empty() && pq.top().time <= targetTime) {
                Event ev = pq.top();
                pq.pop();

                if (ev.type == 1) {
                    updateSubtreeRisk(ev.key, ev.delta);
                } else if (ev.type == 2) {
                    Mission &m = list[ev.key];
                    if (m.state == ACTIVE) {
                        m.state = COMPLETED;
                        if (m.demand > 0) {
                            for (int z : m.path) freeCap[z] += m.demand;
                        }
                        freeUnits[m.escort] += m.need;
                        totalScore += (long long)m.demand * (m.dist + 1) +
                                      (long long)m.need * (depth[m.src] - depth[m.escort]);
                    }
                } else if (ev.type == 3) {
                    if (directBlock[ev.key] && ev.token == blockVer[ev.key]) {
                        directBlock[ev.key] = false;
                    }
                } else if (ev.type == 4) {
                    inCooldown[ev.key] = false;
                } else if (ev.type == 5) {
                    Mission &m = list[ev.key];
                    if (m.state == WAITING) m.state = EXPIRED;
                }
            }
            now = targetTime;
        } else if (cmd == 'B') {
            int z;
            long long dur;
            cin >> z >> dur;
            if (!directBlock[z]) {
                directBlock[z] = true;
                blockVer[z]++;
                pq.push({now + dur, 3, z, ++seqId, 0, blockVer[z]});
            }
        } else if (cmd == 'R') {
            int z;
            cin >> z;
            if (directBlock[z]) {
                directBlock[z] = false;
                blockVer[z]++;
            }
        } else if (cmd == 'W') {
            int z;
            long long delta, delay;
            cin >> z >> delta >> delay;
            pq.push({now + delay, 1, z, ++seqId, (int)delta, 0});
        } else if (cmd == 'S') {
            int z;
            long long cInc, uInc;
            cin >> z >> cInc >> uInc;
            freeCap[z] += cInc;
            freeUnits[z] += uInc;
        } else if (cmd == 'C') {
            int reqId;
            cin >> reqId;
            if (reqId >= 1 && reqId < (int)list.size()) {
                Mission &m = list[reqId];
                if (m.state == WAITING) {
                    m.state = CANCELLED;
                } else if (m.state == ACTIVE) {
                    m.state = CANCELLED;
                    if (m.demand > 0) {
                        for (int z : m.path) freeCap[z] += m.demand;
                    }
                    freeUnits[m.escort] += m.need;
                }
            }
        }
    }

    cout << totalScore;
    return 0;
}