#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <numeric>   // для iota
#include <climits>   // для INT_MAX
#include <cctype>    // для isspace, isdigit
#include <utility>   // для pair
using namespace std;

using ll = long long;


// Собственная функция НОД (работает в любом стандарте C++)
int gcd_int(int a, int b) {
    while (b) {
        int t = a % b;
        a = b;
        b = t;
    }
    return a;
}


// Структура для хранения входных данных
struct Data {
    vector<pair<int, int>> wallet;
    int amount;
    string strategy;
};


// Простой парсер JSON (без внешних библиотек)
static string remove_whitespace(const string& s) {
    string res;
    bool in_string = false;
    for (char c : s) {
        if (c == '"') in_string = !in_string;
        if (!in_string && isspace(c)) continue;
        res.push_back(c);
    }
    return res;
}

static int parse_int(const string& s, size_t& pos) {
    while (pos < s.size() && !isdigit(s[pos]) && s[pos] != '-') ++pos;
    bool neg = false;
    if (s[pos] == '-') { neg = true; ++pos; }
    int val = 0;
    while (pos < s.size() && isdigit(s[pos])) {
        val = val * 10 + (s[pos] - '0');
        ++pos;
    }
    return neg ? -val : val;
}

static string parse_string(const string& s, size_t& pos) {
    while (pos < s.size() && s[pos] != '"') ++pos;
    if (pos < s.size() && s[pos] == '"') ++pos;
    size_t start = pos;
    while (pos < s.size() && s[pos] != '"') ++pos;
    string val = s.substr(start, pos - start);
    if (pos < s.size() && s[pos] == '"') ++pos;
    return val;
}

static vector<pair<int, int>> parse_wallet(const string& s, size_t& pos) {
    vector<pair<int, int>> res;
    while (pos < s.size() && s[pos] != '[') ++pos;
    if (pos < s.size() && s[pos] == '[') ++pos;

    while (pos < s.size() && s[pos] != ']') {
        while (pos < s.size() && (s[pos] == ',' || s[pos] == ' ' || s[pos] == '\n')) ++pos;
        if (s[pos] == '[') {
            ++pos;
            int a = parse_int(s, pos);
            while (pos < s.size() && (s[pos] == ',' || s[pos] == ' ')) ++pos;
            int b = parse_int(s, pos);
            while (pos < s.size() && s[pos] != ']') ++pos;
            if (pos < s.size() && s[pos] == ']') ++pos;
            res.push_back({ a, b });
        }
        else {
            break;
        }
        while (pos < s.size() && (s[pos] == ',' || s[pos] == ' ')) ++pos;
    }
    if (pos < s.size() && s[pos] == ']') ++pos;
    return res;
}

static Data parse_json(const string& filename) {
    ifstream file(filename);
    string content((istreambuf_iterator<char>(file)), istreambuf_iterator<char>());
    string s = remove_whitespace(content);
    Data data;

    size_t pos = s.find("\"wallet\"");
    if (pos != string::npos) {
        pos += 8;
        while (pos < s.size() && s[pos] != ':') ++pos;
        if (pos < s.size()) ++pos;
        data.wallet = parse_wallet(s, pos);
    }

    pos = s.find("\"amount\"");
    if (pos != string::npos) {
        pos += 8;
        while (pos < s.size() && s[pos] != ':') ++pos;
        if (pos < s.size()) ++pos;
        data.amount = parse_int(s, pos);
    }

    pos = s.find("\"strategy\"");
    if (pos != string::npos) {
        pos += 10;
        while (pos < s.size() && s[pos] != ':') ++pos;
        if (pos < s.size()) ++pos;
        data.strategy = parse_string(s, pos);
    }

    return data;
}


// Рекурсивный поиск набора купюр

bool dfs(int idx, ll remaining,
    const vector<int>& denom,
    const vector<int>& avail,
    const vector<ll>& suffix_max,
    const vector<int>& suffix_gcd,
    const vector<int>& suffix_min,
    vector<pair<int, int>>& result) {

    if (remaining == 0) return true;
    if (idx == (int)denom.size()) return false;
    if (remaining < 0) return false;
    if (remaining > suffix_max[idx]) return false;
    if (suffix_gcd[idx] != 0 && remaining % suffix_gcd[idx] != 0) return false;
    if (remaining < suffix_min[idx]) return false;

    int max_k = min(avail[idx], (int)(remaining / denom[idx]));

    for (int k = max_k; k >= 0; --k) {
        if (k > 0) result.push_back({ denom[idx], k });
        if (dfs(idx + 1, remaining - 1LL * k * denom[idx],
            denom, avail, suffix_max, suffix_gcd, suffix_min, result)) {
            return true;
        }
        if (k > 0) result.pop_back();
    }
    return false;
}


// Основная функция

int main() {
    Data data = parse_json("input.json");

    ll total = 0;
    for (auto& p : data.wallet) total += 1LL * p.first * p.second;

    if (data.amount > total) {
        ofstream out("output.json");
        out << "{\"dispense\": []}";
        return 0;
    }

    vector<int> denom, avail;
    for (auto& p : data.wallet) {
        denom.push_back(p.first);
        avail.push_back(p.second);
    }

    int n = (int)denom.size();

    vector<int> idx(n);
    iota(idx.begin(), idx.end(), 0);

    if (data.strategy == "MAX") {
        sort(idx.begin(), idx.end(), [&](int a, int b) {
            return denom[a] > denom[b];
            });
    }
    else { // "MIN"
        sort(idx.begin(), idx.end(), [&](int a, int b) {
            return denom[a] < denom[b];
            });
    }

    vector<int> sorted_denom, sorted_avail;
    for (int i : idx) {
        sorted_denom.push_back(denom[i]);
        sorted_avail.push_back(avail[i]);
    }
    denom = move(sorted_denom);
    avail = move(sorted_avail);

    vector<ll> suffix_max(n + 1, 0);
    vector<int> suffix_gcd(n + 1, 0);
    vector<int> suffix_min(n + 1, INT_MAX);

    for (int i = n - 1; i >= 0; --i) {
        suffix_max[i] = suffix_max[i + 1] + 1LL * denom[i] * avail[i];
        suffix_gcd[i] = gcd_int(suffix_gcd[i + 1], denom[i]);   // используем свою функцию
        suffix_min[i] = min(suffix_min[i + 1], denom[i]);
    }

    vector<pair<int, int>> result;
    bool found = dfs(0, data.amount, denom, avail,
        suffix_max, suffix_gcd, suffix_min, result);

    ofstream out("output.json");
    if (!found) {
        out << "{\"dispense\": []}";
    }
    else {
        out << "{\"dispense\": [";
        for (size_t i = 0; i < result.size(); ++i) {
            if (i > 0) out << ", ";
            out << "[" << result[i].first << ", " << result[i].second << "]";
        }
        out << "]}";
    }

    return 0;
}