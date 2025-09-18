#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
#include <vector>
#include <ctime>
#include <sstream>
#include <limits>
#include <algorithm>

using namespace std;

// ------------------- Utility -------------------
string getTimestamp() {
    time_t now = time(0);
    char buf[80];
    strftime(buf, sizeof(buf), "%Y-%m-%d %X", localtime(&now));
    return string(buf);
}

// ------------------- Transaction -------------------
struct Transaction {
    string type;
    double amount;
    string timestamp;

    Transaction(string t, double amt) {
        type = t;
        amount = amt;
        timestamp = getTimestamp();
    }
};

// ------------------- Account -------------------
class Account {
private:
    string accNo, holderName, accType, pin;
    double balance;
    vector<Transaction> history;

public:
    Account() {}
    Account(string id, string name, string type, double initial, string p) {
        accNo = id;
        holderName = name;
        accType = type;
        balance = initial;
        pin = p;
        history.push_back(Transaction("Account Created", initial));
    }

    string getAccNo() const { return accNo; }
    string getName() const { return holderName; }
    double getBalance() const { return balance; }
    string getType() const { return accType; }
    bool authenticate(string p) const { return p == pin; }

    void deposit(double amt) {
        balance += amt;
        history.push_back(Transaction("Deposit", amt));
    }

    bool withdraw(double amt) {
        if (amt > balance) return false;
        balance -= amt;
        history.push_back(Transaction("Withdraw", amt));
        return true;
    }

    bool transfer(Account &receiver, double amt) {
        if (amt > balance) return false;
        balance -= amt;
        receiver.deposit(amt);
        history.push_back(Transaction("Transfer Out", amt));
        receiver.history.push_back(Transaction("Transfer In", amt));
        return true;
    }

    void showDetails() {
        cout << "\n[ACCOUNT DETAILS]\n";
        cout << "Account No: " << accNo
             << "\nHolder: " << holderName
             << "\nType: " << accType
             << "\nBalance: ₹" << fixed << setprecision(2) << balance
             << "\n-----------------------------\n";
    }

    void showHistory() {
        cout << "\n[TRANSACTION HISTORY for " << accNo << "]\n";
        for (auto &t : history) {
            cout << setw(15) << t.type << " | "
                 << "₹" << setw(10) << fixed << setprecision(2) << t.amount << " | "
                 << t.timestamp << "\n";
        }
        cout << "-----------------------------\n";
    }

    string serialize() {
        stringstream ss;
        ss << accNo << ',' << holderName << ',' << accType << ',' << balance << ',' << pin;
        for (auto &t : history) {
            ss << ',' << t.type << '|' << t.amount << '|' << t.timestamp;
        }
        return ss.str();
    }

    static Account deserialize(const string &line) {
        stringstream ss(line);
        string token;
        vector<string> parts;
        while (getline(ss, token, ',')) parts.push_back(token);

        Account acc(parts[0], parts[1], parts[2], stod(parts[3]), parts[4]);
        acc.history.clear();
        for (size_t i = 5; i < parts.size(); i++) {
            stringstream ts(parts[i]);
            string ttype, tamt, ttime;
            getline(ts, ttype, '|');
            getline(ts, tamt, '|');
            getline(ts, ttime, '|');
            Transaction tr(ttype, stod(tamt));
            tr.timestamp = ttime;
            acc.history.push_back(tr);
        }
        return acc;
    }
};

// ------------------- Bank -------------------
class Bank {
private:
    vector<Account> accounts;

    double getValidAmount(const string &prompt) {
        double amt;
        while (true) {
            cout << prompt;
            if (cin >> amt && amt >= 0) {
                cin.ignore(numeric_limits<streamsize>::max(), '\n'); // clear buffer
                return amt;
            }
            cout << "Invalid amount! Try again.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }

public:
    void loadData() {
        ifstream in("bank_data.txt");
        if (!in) return;
        string line;
        while (getline(in, line)) {
            accounts.push_back(Account::deserialize(line));
        }
        in.close();
    }

    void saveData() {
        ofstream out("bank_data.txt");
        for (auto &acc : accounts) out << acc.serialize() << '\n';
        out.close();
    }

    Account* findAccount(string accNo) {
        for (auto &a : accounts) if (a.getAccNo() == accNo) return &a;
        return nullptr;
    }

    void createAccount() {
    string id, name, type, pin;
    
    // Validate 13-digit account number
    while (true) {
        cout << "\nEnter New 12-digit Account Number: ";
        cin >> id;
        if (id.length() == 12 && all_of(id.begin(), id.end(), ::isdigit)) {
            break;
        }
        cout << "Invalid Account Number! Must be exactly 12 digits.\n";
    }

    cin.ignore(numeric_limits<streamsize>::max(), '\n'); // clear newline
    cout << "Enter Holder Name: ";
    getline(cin, name);
    cout << "Enter Account Type (Savings/Current): ";
    getline(cin, type);

    double deposit = getValidAmount("Enter Initial Deposit: ");

    // Validate 4-digit PIN
    while (true) {
        cout << "Set a 4-digit PIN: ";
        cin >> pin;
        if (pin.length() == 4 && all_of(pin.begin(), pin.end(), ::isdigit)) break;
        cout << "Invalid PIN! Must be exactly 4 digits.\n";
    }

    accounts.push_back(Account(id, name, type, deposit, pin));
    cout << "\nAccount Created Successfully!\n";
}


    void login() {
        string id, pin;
        cout << "\nEnter Account Number: ";
        cin >> id;
        Account* acc = findAccount(id);
        if (!acc) { cout << "Account not found!\n"; return; }

        cout << "Enter PIN: ";
        cin >> pin;
        if (!acc->authenticate(pin)) { cout << "Authentication Failed!\n"; return; }

        int choice;
        do {
            cout << "\n===== Welcome " << acc->getName() << " =====\n";
            cout << "1. Account Details\n2. Deposit\n3. Withdraw\n4. Transfer\n5. Transaction History\n6. Logout\n";
            cout << "Enter choice: ";

            while (!(cin >> choice)) {
                cout << "Invalid input! Enter a number: ";
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }
            cin.ignore(numeric_limits<streamsize>::max(), '\n'); // clear newline

            switch (choice) {
                case 1: acc->showDetails(); break;
                case 2: {
                    double amt = getValidAmount("Enter amount to deposit: ");
                    acc->deposit(amt);
                    cout << "Deposit Successful!\n"; break;
                }
                case 3: {
                    double amt = getValidAmount("Enter amount to withdraw: ");
                    if (acc->withdraw(amt)) cout << "Withdrawal Successful!\n";
                    else cout << "Insufficient Balance!\n";
                    break;
                }
                case 4: {
                    string rid;
                    cout << "Enter Receiver Account No: ";
                    cin >> rid;
                    Account* recv = findAccount(rid);
                    if (!recv) { cout << "Receiver not found!\n"; break; }
                    double amt = getValidAmount("Enter amount to transfer: ");
                    if (acc->transfer(*recv, amt)) cout << "Transfer Successful!\n";
                    else cout << "Transfer Failed! Insufficient balance.\n";
                    break;
                }
                case 5: acc->showHistory(); break;
                case 6: cout << "Logging out...\n"; break;
                default: cout << "Invalid Choice!\n";
            }

        } while (choice != 6);
    }
};

// ------------------- Main -------------------
int main() {
    Bank bank;
    bank.loadData();

    int choice;
    do {
        cout << "\n========== BANK MANAGEMENT ==========\n";
        cout << "1. Create Account\n2. Login\n3. Exit\n";
        cout << "Enter choice: ";

        while (!(cin >> choice)) {
            cout << "Invalid input! Enter a number: ";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch (choice) {
            case 1: bank.createAccount(); break;
            case 2: bank.login(); break;
            case 3: bank.saveData(); cout << "Exiting...\n"; break;
            default: cout << "Invalid Choice!\n";
        }

    } while (choice != 3);

    return 0;
}
