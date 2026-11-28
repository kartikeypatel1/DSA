#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;

void find_bridges(int node, int parent_edge, int &timer,
                  const vector<vector<pair<int, int>>> &adj,
                  vector<bool> &visited, vector<int> &tin, vector<int> &low,
                  vector<bool> &is_bridge) {
    visited[node] = true;
    tin[node] = low[node] = timer++;

    for (const auto &edge : adj[node]) {
        int next_node = edge.first;
        int edge_id = edge.second;

        if (edge_id == parent_edge) continue;

        if (visited[next_node]) {
            low[node] = min(low[node], tin[next_node]);
        } else {
            find_bridges(next_node, edge_id, timer, adj, visited, tin, low, is_bridge);
            low[node] = min(low[node], low[next_node]);
            if (low[next_node] > tin[node]) {
                is_bridge[edge_id] = true;
            }
        }
    }
}

void mark_component(int node, int current_comp,
                    const vector<vector<pair<int, int>>> &adj,
                    const vector<bool> &is_bridge,
                    const vector<int> &chamber_cost,
                    vector<int> &comp_id, int &min_cost) {
    comp_id[node] = current_comp;
    min_cost = min(min_cost, chamber_cost[node]);

    for (const auto &edge : adj[node]) {
        int next_node = edge.first;
        int edge_id = edge.second;

        if (!is_bridge[edge_id] && comp_id[next_node] == -1) {
            mark_component(next_node, current_comp, adj, is_bridge, chamber_cost, comp_id, min_cost);
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int chambers, tunnels;
    if (!(cin >> chambers >> tunnels)) return 0;

    vector<int> chamber_cost(chambers + 1);
    int min_overall_cost = 1e9;
    for (int i = 1; i <= chambers; ++i) {
        cin >> chamber_cost[i];
        min_overall_cost = min(min_overall_cost, chamber_cost[i]);
    }

    vector<vector<pair<int, int>>> adj(chambers + 1);
    vector<pair<int, int>> edge_list(tunnels);
    for (int i = 0; i < tunnels; ++i) {
        int u, v;
        cin >> u >> v;
        edge_list[i] = {u, v};
        adj[u].push_back({v, i});
        adj[v].push_back({u, i});
    }

    vector<bool> visited(chambers + 1, false);
    vector<int> tin(chambers + 1, 0), low(chambers + 1, 0);
    vector<bool> is_bridge(tunnels, false);
    int timer = 0;

    for (int i = 1; i <= chambers; ++i) {
        if (!visited[i]) {
            find_bridges(i, -1, timer, adj, visited, tin, low, is_bridge);
        }
    }

    vector<int> comp_id(chambers + 1, -1);
    vector<int> comp_min_cost;
    int num_comps = 0;

    for (int i = 1; i <= chambers; ++i) {
        if (comp_id[i] == -1) {
            int min_cost = 1e9;
            mark_component(i, num_comps, adj, is_bridge, chamber_cost, comp_id, min_cost);
            comp_min_cost.push_back(min_cost);
            num_comps++;
        }
    }

    if (num_comps == 1) {
        cout << 0;
        return 0;
    }

    vector<int> comp_deg(num_comps, 0);
    for (int i = 0; i < tunnels; ++i) {
        if (is_bridge[i]) {
            int c1 = comp_id[edge_list[i].first];
            int c2 = comp_id[edge_list[i].second];
            comp_deg[c1]++;
            comp_deg[c2]++;
        }
    }

    long long total_cost = 0;
    int stubs_needed = 0;

    for (int c = 0; c < num_comps; ++c) {
        if (comp_deg[c] == 0) {
            total_cost += 2LL * comp_min_cost[c];
            stubs_needed += 2;
        } else if (comp_deg[c] == 1) {
            total_cost += comp_min_cost[c];
            stubs_needed += 1;
        }
    }

    if (stubs_needed % 2 != 0) {
        total_cost += min_overall_cost;
    }

    cout << total_cost;
    return 0;
}