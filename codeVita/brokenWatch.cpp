#include <iostream>
#include <sstream>
#include <string>

using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    string start_time;
    if (!(cin >> start_time)) return 0;

    int total_minutes;
    cin >> total_minutes;

    string broken_line;
    getline(cin >> ws, broken_line);

    int broken_mask = 0;
    stringstream parser(broken_line);
    string token;
    while (parser >> token) {
        if (token == "-") break;
        char segment = token[0];
        if (segment >= 'a' && segment <= 'g') {
            broken_mask |= (1 << (segment - 'a'));
        }
    }

    const int segment_mask[10] = {
        0b0111111, // 0: a b c d e f
        0b0000110, // 1: b c
        0b1011011, // 2: a b d e g
        0b1001111, // 3: a b c d g
        0b1100110, // 4: b c f g
        0b1101101, // 5: a c d f g
        0b1111101, // 6: a c d e f g
        0b0000111, // 7: a b c
        0b1111111, // 8: a b c d e f g
        0b1101111  // 9: a b c d f g
    };

    const int mode_table[3][10] = {
        {0, 1, 2, 9, 4, 5, 6, 7, 3, 0}, // Normal (0)
        {8, 7, 3, 5, 6, 9, 4, 1, 0, 2}, // Alternate (1)
        {6, 1, 5, 3, 0, 8, 2, 9, 4, 7}  // Recovery (2)
    };

    bool is_faulty[10];
    for (int digit = 0; digit < 10; ++digit) {
        is_faulty[digit] = (segment_mask[digit] & broken_mask) != 0;
    }

    int final_digit[3][10];
    int sub_count[3][10];
    for (int mode = 0; mode < 3; ++mode) {
        for (int digit = 0; digit < 10; ++digit) {
            if (!is_faulty[digit]) {
                final_digit[mode][digit] = digit;
                sub_count[mode][digit] = 0;
            } else {
                bool seen[10] = {false};
                seen[digit] = true;
                int current = digit;
                int steps = 0;
                while (true) {
                    current = mode_table[mode][current];
                    steps++;
                    if (!is_faulty[current] || seen[current]) {
                        final_digit[mode][digit] = current;
                        sub_count[mode][digit] = steps;
                        break;
                    }
                    seen[current] = true;
                }
            }
        }
    }

    int hours = stoi(start_time.substr(0, 2));
    int minutes = stoi(start_time.substr(3, 2));
    int clock_minutes = hours * 60 + minutes;

    int baseline_mode = 0;
    bool recovery_pending = false;
    long long total_substitutions = 0;

    int prev_display[4] = {-1, -1, -1, -1};
    int curr_display[4] = {0, 0, 0, 0};

    for (int minute = 1; minute <= total_minutes; ++minute) {
        clock_minutes = (clock_minutes + 1) % 1440;
        int hh = clock_minutes / 60;
        int mm = clock_minutes % 60;

        int raw_digits[4] = {hh / 10, hh % 10, mm / 10, mm % 10};

        if (minute % 10 == 0) {
            baseline_mode ^= 1;
        }

        bool use_recovery = (minute % 30 == 0) || recovery_pending;
        recovery_pending = false;

        int active_mode = use_recovery ? 2 : baseline_mode;
        for (int pos = 0; pos < 4; ++pos) {
            int digit = raw_digits[pos];
            int result = final_digit[active_mode][digit];
            int subs = sub_count[active_mode][digit];
            total_substitutions += subs;

            if (pos == 0 && result == 2) result = 3;
            else if (pos == 1 && result == 7) result = 1;
            else if (pos == 2 && result == 4) result = 6;
            else if (pos == 3 && result == 9) result = 0;

            curr_display[pos] = result;

            if (!use_recovery && pos < 3) {
                active_mode = (subs >= 1) ? (1 - baseline_mode) : baseline_mode;
            }
        }

        if (minute >= 2) {
            bool repeated = true;
            for (int pos = 0; pos < 4; ++pos) {
                if (curr_display[pos] != prev_display[pos]) {
                    repeated = false;
                    break;
                }
            }
            if (repeated) {
                recovery_pending = true;
            }
        }

        for (int pos = 0; pos < 4; ++pos) {
            prev_display[pos] = curr_display[pos];
        }
    }

    cout << total_substitutions << "\n"
         << curr_display[0] << curr_display[1] << ":"
         << curr_display[2] << curr_display[3];

    return 0;
}