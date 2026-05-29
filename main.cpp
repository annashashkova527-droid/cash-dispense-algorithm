#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
using namespace std;

struct Bill {
    int value;
    int count;
};

struct Task {
    vector<Bill> wallet;
    int amount = 0;
    string strategy;
};

// чтение input.json
string readFile(const string& fileName) {
    ifstream in(fileName);
    if (!in.is_open()) return "";

    stringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

//разбор json
struct Parser {
    string text;
    size_t pos = 0;

    Parser(const string& source) : text(source) {}

    void skipSpaces() {
        while (pos < text.size() && isspace((unsigned char)text[pos])) pos++;
    }

    bool take(char c) {
        skipSpaces();
        if (pos < text.size() && text[pos] == c) {
            pos++;
            return true;
        }
        return false;
    }

    string readString() {
        skipSpaces();
        string result;
        take('"');
        while (pos < text.size() && text[pos] != '"') {
            result += text[pos++];
        }
        take('"');
        return result;
    }

    int readNumber() {
        skipSpaces();
        int result = 0;
        while (pos < text.size() && isdigit((unsigned char)text[pos])) {
            result = result * 10 + (text[pos] - '0');
            pos++;
        }
        return result;
    }

    vector<Bill> readWallet() {
        vector<Bill> wallet;
        take('[');

        while (true) {
            skipSpaces();
            if (take(']')) break;

            take('[');
            int value = readNumber();
            take(',');
            int count = readNumber();
            take(']');

            wallet.push_back({value, count});
            take(',');
        }
        return wallet;
    }

    Task readTask() {
        Task task;
        take('{');

        while (true) {
            skipSpaces();
            if (take('}')) break;

            string key = readString();
            take(':');

            if (key == "wallet") task.wallet = readWallet();
            else if (key == "amount") task.amount = readNumber();
            else if (key == "strategy") task.strategy = readString();

            take(',');
        }
        return task;
    }

    vector<Task> readTasks() {
        vector<Task> tasks;
        take('[');

        while (true) {
            skipSpaces();
            if (take(']')) break;
            tasks.push_back(readTask());
            take(',');
        }
        return tasks;
    }
};

//сумма с позиции start
bool canMake(const vector<Bill>& bills, int start, int sum) {
    if (sum < 0) return false;

    vector<char> dp(sum + 1, 0), next(sum + 1, 0);
    dp[0] = 1;

    for (int i = start; i < (int)bills.size(); i++) {
        fill(next.begin(), next.end(), 0);

        for (int r = 0; r < bills[i].value && r <= sum; r++) {
            int left = 0;
            for (int x = r; x <= sum; x += bills[i].value) {
                if (dp[x]) left = bills[i].count + 1;
                else if (left > 0) left--;
                if (left > 0) next[x] = 1;
            }
        }
        dp.swap(next);
    }

    return dp[sum];
}

//MAX и MIN
vector<int> solveByOrder(const vector<Bill>& wallet, int amount, bool maxMode) {
    vector<int> answer(wallet.size(), 0);
    vector<int> order(wallet.size());

    for (int i = 0; i < (int)wallet.size(); i++) order[i] = i;

    sort(order.begin(), order.end(), [&](int a, int b) {
        if (maxMode) return wallet[a].value > wallet[b].value;
        return wallet[a].value < wallet[b].value;
    });

    vector<Bill> sortedBills;
    for (int index : order) sortedBills.push_back(wallet[index]);

    int rest = amount;
    for (int i = 0; i < (int)sortedBills.size(); i++) {
        int maxCount = min(sortedBills[i].count, rest / sortedBills[i].value);

        for (int count = maxCount; count >= 0; count--) {
            int newRest = rest - count * sortedBills[i].value;
            if (canMake(sortedBills, i + 1, newRest)) {
                answer[order[i]] = count;
                rest = newRest;
                break;
            }
        }
    }

    if (rest != 0) return vector<int>();
    return answer;
}

bool buildUniform(const vector<Bill>& bills, int pos, int rest, int low, int high, vector<int>& current) {
    if (pos == (int)bills.size()) return rest == 0;

    int from = max(0, low);
    int to = min(bills[pos].count, high);
    to = min(to, rest / bills[pos].value);

    for (int count = to; count >= from; count--) {
        int newRest = rest - count * bills[pos].value;
        if (!canMake(bills, pos + 1, newRest)) continue;

        current[pos] = count;
        if (buildUniform(bills, pos + 1, newRest, low, high, current)) return true;
    }

    current[pos] = 0;
    return false;
}

//UNIFORM
vector<int> solveUniform(const vector<Bill>& wallet, int amount) {
    int maxCount = 0;
    for (const Bill& bill : wallet) {
        maxCount = max(maxCount, min(bill.count, amount / bill.value));
    }

    for (int diff = 0; diff <= maxCount; diff++) {
        for (int low = 0; low + diff <= maxCount; low++) {
            vector<int> current(wallet.size(), 0);
            if (buildUniform(wallet, 0, amount, low, low + diff, current)) {
                return current;
            }
        }
    }

    return vector<int>();
}

vector<int> solveTask(const Task& task) {
    if (!canMake(task.wallet, 0, task.amount)) return vector<int>();

    if (task.strategy == "MAX") return solveByOrder(task.wallet, task.amount, true);
    if (task.strategy == "MIN") return solveByOrder(task.wallet, task.amount, false);
    return solveUniform(task.wallet, task.amount);
}

//запись output.json
void writeResult(ostream& out, const vector<Task>& tasks) {
    out << "[\n";

    for (int i = 0; i < (int)tasks.size(); i++) {
        vector<int> result = solveTask(tasks[i]);

        out << "  {\n";
        out << "    \"dispense\": [";

        bool first = true;
        for (int j = 0; j < (int)result.size(); j++) {
            if (result[j] == 0) continue;

            if (!first) out << ", ";
            first = false;

            out << "[" << tasks[i].wallet[j].value << ", " << result[j] << "]";
        }

        out << "]\n";
        out << "  }";
        if (i + 1 != (int)tasks.size()) out << ",";
        out << "\n";
    }

    out << "]\n";
}

int main() {
    string inputText = readFile("input.json");
    if (inputText.empty()) return 1;

    Parser parser(inputText);
    vector<Task> tasks = parser.readTasks();

    ofstream output("output.json");
    if (!output.is_open()) return 1;

    writeResult(output, tasks);
    return 0;
}
