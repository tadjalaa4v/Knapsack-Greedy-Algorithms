#include <iostream>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <string>
#include <map>
#include <set>
#include <iomanip>
#include <chrono>
#include <cmath>
#include <random>

using namespace std;

struct Item {
    int id;
    double weight;
    double profit;
};

struct Taken {
    int id;
    double fraction;   
};

struct Result {
    double total;
    vector<Taken> taken;
};

     // the three greedy strategies 

// Strategy 1: highest profit first (tie: lighter first, then smaller id)
bool compareProfit(const Item& a, const Item& b) {
    if (a.profit != b.profit) return a.profit > b.profit;
    if (a.weight != b.weight) return a.weight < b.weight;
    return a.id < b.id;
}

// Strategy 2: lowest weight first (tie: higher profit first, then smaller id)
bool compareWeight(const Item& a, const Item& b) {
    if (a.weight != b.weight) return a.weight < b.weight;
    if (a.profit != b.profit) return a.profit > b.profit;
    return a.id < b.id;
}

// Strategy 3: highest profit/weight ratio first, by cross-multiplication (tie: smaller id)
bool compareRatio(const Item& a, const Item& b) {
    double left  = a.profit * b.weight;
    double right = b.profit * a.weight;
    if (left != right) return left > right;
    return a.id < b.id;
}

Result fractionalKnapsack(double capacity, vector<Item> items, int strategy) {
    if (strategy == 1) sort(items.begin(), items.end(), compareProfit);
    else if (strategy == 2) sort(items.begin(), items.end(), compareWeight);
    else sort(items.begin(), items.end(), compareRatio);

    Result res{0.0, {}};
    for (const auto& item : items) {
        if (capacity <= 0) break;
        if (item.weight <= capacity) {
            capacity -= item.weight;
            res.total += item.profit;
            res.taken.push_back({item.id, 1.0});
        } else {
            double fraction = capacity / item.weight;
            res.total += item.profit * fraction;
            res.taken.push_back({item.id, fraction});
            capacity = 0;
        }
    }
    return res;
}

     // reading the files 

// instances file
map<string, double> readCapacities(const string& filename) {
    map<string, double> cap;
    ifstream file(filename);
    string line;
    if (!file.is_open()) return cap;
    getline(file, line); // skip header
    while (getline(file, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        string id, family, n, replicate, cap_str;
        getline(ss, id, ',');
        getline(ss, family, ',');
        getline(ss, n, ',');
        getline(ss, replicate, ',');
        getline(ss, cap_str, ',');
        try {
            cap[id] = stod(cap_str);
        } catch (...) {
            continue;
        }
    }
    return cap;
}

// unit tests 

void processFolder(const string& root, const string& folder, ofstream& out,
                   ofstream& tTime, ofstream& tQual) {
    string base = root + "knapsack_" + folder + "\\";
    string items_file = base + "items_" + folder + ".csv";
    string inst_file  = base + "instances_" + folder + ".csv";

    map<string, double> cap = readCapacities(inst_file);
    ifstream file(items_file);
    if (cap.empty() || !file.is_open()) {
        cout << folder << ": CANNOT READ FILES (check file names in the folder)" << endl;
        return;
    }

    string line;
    getline(file, line); // skip header

    string current;
    vector<Item> items;
    set<string> done;
    int count = 0, bad = 0, notContiguous = 0;

    // sums used to compute the averages of the two tables
    double sumUs[3] = {0, 0, 0}, sumVal[3] = {0, 0, 0};
    double sumPct1 = 0, sumPct2 = 0;
    int nItems = 0;

    // solve the instance 
    auto flush = [&]() {
        if (current.empty() || items.empty()) return;
        auto it = cap.find(current);
        if (it == cap.end()) { items.clear(); return; }

        double capacity = it->second;
        double val[3];
        double us[3];
        int reps = max(1, 20000 / (int)items.size());
        for (int s = 1; s <= 3; s++) {
            Result r;
            auto t0 = chrono::steady_clock::now();
            for (int k = 0; k < reps; k++) r = fractionalKnapsack(capacity, items, s);
            auto t1 = chrono::steady_clock::now();
            val[s - 1] = r.total;
            us[s - 1] = chrono::duration<double, std::micro>(t1 - t0).count() / reps;
        }
        double tol = 1e-6 * (1 + val[2]);
        if (val[2] + tol < val[0] || val[2] + tol < val[1]) bad++;

        // accumulate for the averages
        for (int s = 0; s < 3; s++) { sumUs[s] += us[s]; sumVal[s] += val[s]; }
        if (val[2] > 0) {
            sumPct1 += 100.0 * val[0] / val[2];
            sumPct2 += 100.0 * val[1] / val[2];
        } else {
            sumPct1 += 100.0;
            sumPct2 += 100.0;
        }
        nItems = (int)items.size();

        out << folder << "," << current << "," << items.size() << "," << capacity << ","
            << val[0] << "," << val[1] << "," << val[2] << ","
            << us[0] << "," << us[1] << "," << us[2] << "\n";

        done.insert(current);
        count++;
        items.clear();
    };

    // items file
    while (getline(file, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        string inst, id_str, w_str, p_str;
        getline(ss, inst, ',');
        getline(ss, id_str, ',');
        getline(ss, w_str, ',');
        getline(ss, p_str, ',');

        if (inst != current) {
            flush();
            current = inst;
            if (done.count(current)) notContiguous++;
        }
        try {
            items.push_back({stoi(id_str), stod(w_str), stod(p_str)});
        } catch (...) {
            continue;
        }
    }
    flush();

    // one line per folder in each table (n = number of items)
    if (count > 0) {
        tTime << nItems << "," << sumUs[0] / count << "," << sumUs[1] / count << ","
              << sumUs[2] / count << "\n";
        tQual << nItems << "," << sumVal[0] / count << "," << sumVal[1] / count << ","
              << sumVal[2] / count << "," << sumPct1 / count << "," << sumPct2 / count << "\n";
    }

    cout << folder << ": " << count << " instances, S3 problems: " << bad;
    if (notContiguous > 0) cout << ", WARNING: items of some instances are not grouped together";
    cout << endl;
}

      // unit tests 
int failures = 0;

void check(bool ok, const string& what, const string& instId) {
    if (!ok) {
        failures++;
        if (failures <= 10)
            cout << "FAILED: " << what << " (instance " << instId << ")" << endl;
    }
}

struct TestInstance {
    string id;
    double capacity;
    vector<Item> items;
};
// load the first maxInstances instances of a folder
vector<TestInstance> loadForTests(const string& root, const string& folder, int maxInstances) {
    vector<TestInstance> list;
    string base = root + "knapsack_" + folder + "\\";
    map<string, double> cap = readCapacities(base + "instances_" + folder + ".csv");
    ifstream file(base + "items_" + folder + ".csv");
    if (cap.empty() || !file.is_open()) return list;

    map<string, vector<Item>> grouped;
    string line;
    getline(file, line); // skip header
    while (getline(file, line)) {
        if (line.empty()) continue;
        stringstream ss(line);
        string inst, id_str, w_str, p_str;
        getline(ss, inst, ',');
        getline(ss, id_str, ',');
        getline(ss, w_str, ',');
        getline(ss, p_str, ',');
        try {
            grouped[inst].push_back({stoi(id_str), stod(w_str), stod(p_str)});
        } catch (...) {
            continue;
        }
    }
    for (map<string, vector<Item>>::iterator it = grouped.begin();
         it != grouped.end() && (int)list.size() < maxInstances; ++it) {
        if (cap.count(it->first) == 0) continue;
        list.push_back({it->first, cap[it->first], it->second});
    }
    return list;
}

// independent reference: sort by real division
double referenceOptimum(double capacity, vector<Item> items) {
    sort(items.begin(), items.end(), [](const Item& a, const Item& b) {
        return a.profit / a.weight > b.profit / b.weight;
    });
    double total = 0;
    for (size_t i = 0; i < items.size() && capacity > 0; i++) {
        double take = min(items[i].weight, capacity);
        total += items[i].profit * (take / items[i].weight);
        capacity -= take;
    }
    return total;
}

// independent order check (did the algorithm really follow the strategy's rule?)
void checkOrder(const Result& r, const map<int, Item>& byId,
                const vector<Item>& all, int s, const string& instId) {
    if (r.taken.empty()) return;

    // true if item a is allowed to come before item b under strategy s
    auto before = [&](const Item& a, const Item& b) {
        if (s == 1) return a.profit >= b.profit;
        if (s == 2) return a.weight <= b.weight;
        return a.profit * b.weight >= b.profit * a.weight;   // ratio a >= ratio b
    };

    // 1) taken items follow the rule, one after the other
    for (size_t k = 0; k + 1 < r.taken.size(); k++)
        check(before(byId.at(r.taken[k].id), byId.at(r.taken[k + 1].id)),
              "taken items do not follow the strategy order", instId);

    // 2) every item NOT taken must come after the last taken item
    set<int> takenIds;
    for (size_t k = 0; k < r.taken.size(); k++) takenIds.insert(r.taken[k].id);
    const Item& last = byId.at(r.taken.back().id);
    for (size_t i = 0; i < all.size(); i++)
        if (!takenIds.count(all[i].id))
            check(before(last, all[i]),
                  "an item that should come first was not taken", instId);
}

void testInstance(const TestInstance& t, mt19937& rng) {
    if (t.items.empty()) return;

    double allWeight = 0;
    map<int, Item> byId;
    for (size_t i = 0; i < t.items.size(); i++) {
        allWeight += t.items[i].weight;
        byId[t.items[i].id] = t.items[i];
    }
    check(byId.size() == t.items.size(), "item ids are not unique", t.id);

    double value[3];
    for (int s = 1; s <= 3; s++) {
                Result r = fractionalKnapsack(t.capacity, t.items, s);
        value[s - 1] = r.total;
        checkOrder(r, byId, t.items, s, t.id);
        
        double w = 0, v = 0;
        for (size_t k = 0; k < r.taken.size(); k++) {
            const Taken& tk = r.taken[k];
            check(tk.fraction > 0 && tk.fraction <= 1.0, "fraction not in (0,1]", t.id);
            if (k + 1 < r.taken.size())
                check(tk.fraction == 1.0, "only the last item may be partial", t.id);
            w += byId[tk.id].weight * tk.fraction;
            v += byId[tk.id].profit * tk.fraction;
        }
        double tolW = 1e-6 * (1 + t.capacity);
        double tolV = 1e-6 * (1 + fabs(v));
        check(w <= t.capacity + tolW, "taken weight exceeds capacity", t.id);
        check(fabs(v - r.total) < tolV, "total is not the sum of taken profits", t.id);
        if (allWeight <= t.capacity)
            check(r.taken.size() == t.items.size(), "everything fits but not all items taken", t.id);
        else
            check(fabs(w - t.capacity) < tolW, "knapsack should be full", t.id);

        // changing the input order must not change the answer (tie-breaking by id)
        vector<Item> shuffled = t.items;
        shuffle(shuffled.begin(), shuffled.end(), rng);
        Result r2 = fractionalKnapsack(t.capacity, shuffled, s);
        bool same = (r2.taken.size() == r.taken.size());
        for (size_t k = 0; same && k < r.taken.size(); k++)
            same = (r.taken[k].id == r2.taken[k].id && r.taken[k].fraction == r2.taken[k].fraction);
        check(same, "result changes when input order changes", t.id);
    }

    // S3 must be the best, and must match the independent reference
    double ref = referenceOptimum(t.capacity, t.items);
    double tol = 1e-6 * (1 + fabs(value[2]));
    check(fabs(value[2] - ref) < tol, "S3 differs from reference optimum", t.id);
    check(value[2] + tol >= value[0], "S3 is worse than S1", t.id);
    check(value[2] + tol >= value[1], "S3 is worse than S2", t.id);

    // tie test: add a twin of the first item (same weight, same profit, bigger id)
    int maxId = t.items[0].id;
    for (size_t i = 0; i < t.items.size(); i++) maxId = max(maxId, t.items[i].id);
    vector<Item> withTwin = t.items;
    Item twin = t.items[0];
    twin.id = maxId + 1;
    withTwin.push_back(twin);
    for (int s = 1; s <= 3; s++) {
        Result r = fractionalKnapsack(t.capacity, withTwin, s);
        bool twinTaken = false;
        double origFraction = 0;
        for (size_t k = 0; k < r.taken.size(); k++) {
            if (r.taken[k].id == twin.id) twinTaken = true;
            if (r.taken[k].id == t.items[0].id) origFraction = r.taken[k].fraction;
        }
        if (twinTaken)
            check(origFraction == 1.0, "tie-breaking: twin taken before the original", t.id);
    }
}

bool runTests(const string& root) {
    mt19937 rng(12345);
    const char* folders[] = {"n0010", "n0100"};
    int total = 0;
    for (int f = 0; f < 2; f++) {
        vector<TestInstance> list = loadForTests(root, folders[f], 300);
        if (list.empty()) {
            cout << "Tests: cannot read " << folders[f] << endl;
            failures++;
            continue;
        }
        for (size_t i = 0; i < list.size(); i++) testInstance(list[i], rng);
        total += (int)list.size();
    }
    cout << "Tests on " << total << " real instances, failures: " << failures << endl;
    return failures == 0;
}

int main() {
        string root = R"(C:\Users\pc monde\Desktop\projet_knapsack\data\)";
    if (!runTests(root)) {
        cout << "Tests failed, stopping." << endl;
        return 1;
    }
    string folders[] = {"n0010", "n0020", "n0030", "n0050", "n0075",
                        "n0100", "n0150", "n0250", "n0400", "n0650",
                        "n1000", "n1600", "n2500", "n4000", "n10000"};

        string outDir = R"(C:\Users\pc monde\Desktop\projet_knapsack\results\)";
    ofstream out(outDir + "results_raw.csv");
    ofstream tTime(outDir + "table_time.csv");
    ofstream tQual(outDir + "table_quality.csv");
    if (!out.is_open() || !tTime.is_open() || !tQual.is_open()) {
        cout << "ERROR: cannot create files in " << outDir << endl;
        cout << "Check that the folder exists and that no file is open in Excel." << endl;
        return 1;
    }
    out << fixed << setprecision(4);
    tTime << fixed << setprecision(4);
    tQual << fixed << setprecision(4);
    out << "folder,instance_id,n,capacity,S1,S2,S3,time_S1_us,time_S2_us,time_S3_us\n";
    tTime << "n,avg_time_S1_us,avg_time_S2_us,avg_time_S3_us\n";
    tQual << "n,avg_value_S1,avg_value_S2,avg_value_S3,S1_pct_of_S3,S2_pct_of_S3\n";

    for (const string& f : folders) processFolder(root, f, out, tTime, tQual);

    cout << "Done. Files saved in " << outDir << endl;
    return 0;
}