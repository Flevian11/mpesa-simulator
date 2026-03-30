#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <algorithm>
#include <random>
#include <limits>
#include <chrono>
#include <thread>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <unistd.h>
#endif

using namespace std;

// ==================== UTILITY FUNCTIONS ====================
void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void waitForEnter() {
    cout << "\nPress Enter to continue...";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}

void displayLoadingBar(const string& message, int duration_ms = 500) {
    cout << message;
    for(int i = 0; i < 3; i++) {
        cout << ".";
        cout.flush();
        this_thread::sleep_for(chrono::milliseconds(duration_ms / 3));
    }
    cout << endl;
}

string toUpperCase(string str) {
    transform(str.begin(), str.end(), str.begin(), ::toupper);
    return str;
}

string getCurrentDateTime() {
    auto now = chrono::system_clock::now();
    auto in_time_t = chrono::system_clock::to_time_t(now);
    
    stringstream ss;
    ss << put_time(localtime(&in_time_t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

// ==================== CLASS DECLARATIONS ====================
class Transaction;
class User;
class Agent;
class ATM;
class System;

// ==================== TRANSACTION CLASS ====================
class Transaction {
public:
    string transactionId;
    string phone;
    string type;
    double amount;
    double balanceAfter;
    string reference;
    string timestamp;
    string status;
    
    Transaction(string p, string t, double a, double balance, string ref, string stat = "SUCCESS") 
        : phone(p), type(t), amount(a), balanceAfter(balance), reference(ref), status(stat) {
        transactionId = generateTransactionId();
        timestamp = getCurrentDateTime();
    }
    
    static string generateTransactionId() {
        static mt19937 rng(chrono::steady_clock::now().time_since_epoch().count());
        uniform_int_distribution<int> dist(100000, 999999);
        return "TXN" + to_string(dist(rng));
    }
    
    void display() const {
        cout << "| " << left << setw(12) << transactionId 
             << " | " << setw(12) << type
             << " | " << setw(10) << fixed << setprecision(2) << amount
             << " | " << setw(15) << reference
             << " | " << setw(10) << status
             << " | " << setw(19) << timestamp << " |\n";
    }
};

// ==================== USER CLASS ====================
class User {
public:
    string userId;
    string name;
    string phone;
    string pin;
    double balance;
    int failedAttempts;
    bool isLocked;
    string registrationDate;
    
    User(string n, string p, string pi) 
        : name(n), phone(p), pin(pi), balance(0.0), failedAttempts(0), isLocked(false) {
        userId = generateUserId();
        registrationDate = getCurrentDateTime();
    }
    
    static string generateUserId() {
        static mt19937 rng(chrono::steady_clock::now().time_since_epoch().count());
        uniform_int_distribution<int> dist(10000, 99999);
        return "MP" + to_string(dist(rng));
    }
    
    void display() const {
        cout << "| " << left << setw(10) << userId
             << " | " << setw(20) << name
             << " | " << setw(15) << phone
             << " | " << setw(10) << fixed << setprecision(2) << balance
             << " | " << (isLocked ? "LOCKED" : "ACTIVE") << " |\n";
    }
    
    bool verifyPin(const string& inputPin) {
        if(isLocked) return false;
        
        if(pin == inputPin) {
            failedAttempts = 0;
            return true;
        }
        
        failedAttempts++;
        if(failedAttempts >= 3) {
            isLocked = true;
            cout << "\n⚠️  Account has been locked due to too many failed attempts!\n";
        }
        return false;
    }
};

// ==================== AGENT CLASS ====================
class Agent {
public:
    string agentId;
    string name;
    string phone;
    double floatBalance;
    double totalTransactions;
    bool isActive;
    
    Agent(string n, string p) : name(n), phone(p), floatBalance(100000.0), totalTransactions(0), isActive(true) {
        agentId = generateAgentId();
    }
    
    static string generateAgentId() {
        static mt19937 rng(chrono::steady_clock::now().time_since_epoch().count());
        uniform_int_distribution<int> dist(1000, 9999);
        return "AG" + to_string(dist(rng));
    }
    
    bool canProcess(double amount) {
        return floatBalance >= amount;
    }
    
    void processDeposit(double amount) {
        floatBalance += amount;
        totalTransactions++;
    }
    
    void processWithdraw(double amount) {
        floatBalance -= amount;
        totalTransactions++;
    }
    
    void display() const {
        cout << "| " << left << setw(8) << agentId
             << " | " << setw(20) << name
             << " | " << setw(15) << phone
             << " | " << setw(12) << fixed << setprecision(2) << floatBalance
             << " | " << setw(10) << totalTransactions
             << " | " << (isActive ? "ACTIVE" : "INACTIVE") << " |\n";
    }
};

// ==================== ATM CLASS ====================
class ATM {
public:
    string atmId;
    string location;
    double cashAvailable;
    double feePercentage;
    bool isOperational;
    
    ATM(string loc) : location(loc), cashAvailable(50000.0), feePercentage(0.01), isOperational(true) {
        atmId = generateAtmId();
    }
    
    static string generateAtmId() {
        static mt19937 rng(chrono::steady_clock::now().time_since_epoch().count());
        uniform_int_distribution<int> dist(100, 999);
        return "ATM" + to_string(dist(rng));
    }
    
    double calculateFee(double amount) {
        double fee = amount * feePercentage;
        return min(fee, 100.0); // Max fee of 100
    }
    
    bool canDispense(double amount) {
        return cashAvailable >= amount;
    }
    
    void dispense(double amount) {
        cashAvailable -= amount;
    }
};

// ==================== SYSTEM CLASS ====================
class System {
private:
    vector<User> users;
    vector<Transaction> transactions;
    vector<Agent> agents;
    vector<ATM> atms;
    
    const string USERS_FILE = "mpesa_users.txt";
    const string TRANSACTIONS_FILE = "mpesa_transactions.txt";
    const string AGENTS_FILE = "mpesa_agents.txt";
    
public:
    System() {
        loadData();
        initializeDefaultAgents();
        initializeDefaultAtms();
    }
    
    void run() {
        while(true) {
            displayMainMenu();
            int choice = getChoice(1, 8);
            
            switch(choice) {
                case 1: registerUser(); break;
                case 2: depositMoney(); break;
                case 3: withdrawMoney(); break;
                case 4: sendMoney(); break;
                case 5: viewTransactions(); break;
                case 6: adminMenu(); break;
                case 7: displayAllUsers(); break;
                case 8: 
                    saveData();
                    cout << "\n Thank you for using M-PESA Simulator! \n";
                    return;
            }
        }
    }
    
private:
    // ==================== DISPLAY METHODS ====================
    void displayHeader(const string& title) {
        cout << "\n===========================================\n";
        cout << "        " << title << "\n";
        cout << "===========================================\n";
    }
    
    void displayMainMenu() {
        clearScreen();
        cout << "\n===========================================\n";
        cout << "       M-PESA SIMULATOR v2.0\n";
        cout << "===========================================\n";
        cout << "            MAIN MENU\n";
        cout << "===========================================\n";
        cout << "  [1] Register New User\n";
        cout << "  [2] Deposit Money (Agent)\n";
        cout << "  [3] Withdraw Money (ATM/Agent)\n";
        cout << "  [4] Send Money to Another User\n";
        cout << "  [5] View Transaction History\n";
        cout << "  [6] Admin Panel\n";
        cout << "  [7] View All Users\n";
        cout << "  [8] Exit\n";
        cout << "===========================================\n";
        cout << "\nEnter your choice: ";
    }
    
    void displayAdminMenu() {
        clearScreen();
        displayHeader("ADMIN PANEL");
        cout << "\n  [1] View All Agents\n";
        cout << "  [2] Add New Agent\n";
        cout << "  [3] View All ATMs\n";
        cout << "  [4] Add New ATM\n";
        cout << "  [5] System Statistics\n";
        cout << "  [6] Back to Main Menu\n";
        cout << "\nEnter your choice: ";
    }
    
    void displayStatistics() {
        clearScreen();
        displayHeader("SYSTEM STATISTICS");
        
        double totalBalance = 0;
        for(const auto& user : users) {
            totalBalance += user.balance;
        }
        
        double totalAgentFloat = 0;
        for(const auto& agent : agents) {
            totalAgentFloat += agent.floatBalance;
        }
        
        cout << "\n-------------------------------------------\n";
        cout << "         SYSTEM OVERVIEW\n";
        cout << "-------------------------------------------\n";
        cout << "Total Users: " << users.size() << "\n";
        cout << "Active Users: " << countActiveUsers() << "\n";
        cout << "Locked Accounts: " << countLockedAccounts() << "\n";
        cout << "-------------------------------------------\n";
        cout << "Total Balance in System: KES " << fixed << setprecision(2) << totalBalance << "\n";
        cout << "Total Agent Float: KES " << totalAgentFloat << "\n";
        cout << "-------------------------------------------\n";
        cout << "Total Transactions: " << transactions.size() << "\n";
        cout << "Total Agents: " << agents.size() << "\n";
        cout << "Total ATMs: " << atms.size() << "\n";
        cout << "-------------------------------------------\n";
        
        waitForEnter();
    }
    
    // ==================== USER MANAGEMENT ====================
    string generatePhone() {
        static mt19937 rng(chrono::steady_clock::now().time_since_epoch().count());
        vector<string> prefixes = {"070", "071", "072", "074", "075", "079"};
        uniform_int_distribution<int> prefixDist(0, prefixes.size() - 1);
        uniform_int_distribution<int> numDist(1000000, 9999999);
        
        string prefix = prefixes[prefixDist(rng)];
        int number = numDist(rng);
        return prefix + to_string(number);
    }
    
    void registerUser() {
        clearScreen();
        displayHeader("USER REGISTRATION");
        
        string name, pin, confirmPin;
        
        cout << "\nEnter full name: ";
        cin.ignore();
        getline(cin, name);
        
        cout << "Create PIN (4-6 digits): ";
        cin >> pin;
        
        if(pin.length() < 4 || pin.length() > 6) {
            cout << "\nERROR: PIN must be 4-6 digits long!\n";
            waitForEnter();
            return;
        }
        
        cout << "Confirm PIN: ";
        cin >> confirmPin;
        
        if(pin != confirmPin) {
            cout << "\nERROR: PINs do not match!\n";
            waitForEnter();
            return;
        }
        
        string phone = generatePhone();
        users.push_back(User(name, phone, pin));
        
        displayLoadingBar("Creating your M-PESA account");
        
        cout << "\nSUCCESS: Registration Successful!\n";
        cout << "-------------------------------------------\n";
        cout << "User ID: " << users.back().userId << "\n";
        cout << "Phone: " << phone << "\n";
        cout << "Initial Balance: KES 0.00\n";
        cout << "-------------------------------------------\n";
        
        waitForEnter();
    }
    
    void displayAllUsers() {
        clearScreen();
        displayHeader("REGISTERED USERS");
        
        if(users.empty()) {
            cout << "\nNo users registered yet.\n";
            waitForEnter();
            return;
        }
        
        cout << "\n+------------+----------------------+---------------+---------------+----------+\n";
        cout << "| User ID    | Name                 | Phone        | Balance       | Status   |\n";
        cout << "+------------+----------------------+---------------+---------------+----------+\n";
        
        for(const auto& user : users) {
            cout << "| " << left << setw(10) << user.userId
                 << " | " << setw(20) << user.name
                 << " | " << setw(13) << user.phone
                 << " | " << setw(13) << fixed << setprecision(2) << user.balance
                 << " | " << setw(8) << (user.isLocked ? "LOCKED" : "ACTIVE") << " |\n";
        }
        
        cout << "+------------+----------------------+---------------+---------------+----------+\n";
        cout << "\nTotal Users: " << users.size() << "\n";
        
        waitForEnter();
    }
    
    // ==================== FINANCIAL OPERATIONS ====================
    void depositMoney() {
        clearScreen();
        displayHeader("DEPOSIT MONEY");
        
        string phone;
        double amount;
        
        cout << "\nEnter phone number: ";
        cin >> phone;
        
        User* user = findUserByPhone(phone);
        if(!user) {
            cout << "\nERROR: User not found!\n";
            waitForEnter();
            return;
        }
        
        if(user->isLocked) {
            cout << "\nERROR: Account is locked! Please contact support.\n";
            waitForEnter();
            return;
        }
        
        cout << "Enter amount (KES): ";
        cin >> amount;
        
        if(amount <= 0 || amount > 500000) {
            cout << "\nERROR: Invalid amount! Amount must be between 1 and 500,000 KES.\n";
            waitForEnter();
            return;
        }
        
        // Select agent
        if(agents.empty()) {
            cout << "\nERROR: No agents available!\n";
            waitForEnter();
            return;
        }
        
        displayAgents();
        cout << "Select agent (1-" << agents.size() << "): ";
        int agentChoice;
        cin >> agentChoice;
        
        if(agentChoice < 1 || agentChoice > agents.size()) {
            cout << "\nERROR: Invalid agent selection!\n";
            waitForEnter();
            return;
        }
        
        Agent& agent = agents[agentChoice - 1];
        
        displayLoadingBar("Processing deposit");
        
        user->balance += amount;
        agent.processDeposit(amount);
        
        string reference = generateReference();
        transactions.push_back(Transaction(phone, "DEPOSIT", amount, user->balance, reference));
        
        cout << "\nSUCCESS: Deposit Successful!\n";
        cout << "-------------------------------------------\n";
        cout << "Phone: " << phone << "\n";
        cout << "Amount: KES " << fixed << setprecision(2) << amount << "\n";
        cout << "New Balance: KES " << user->balance << "\n";
        cout << "Reference: " << reference << "\n";
        cout << "Agent: " << agent.name << "\n";
        cout << "-------------------------------------------\n";
        
        saveData();
        waitForEnter();
    }
    
    void withdrawMoney() {
        clearScreen();
        displayHeader("WITHDRAW MONEY");
        
        string phone, pin;
        double amount;
        
        cout << "\nEnter phone number: ";
        cin >> phone;
        
        User* user = findUserByPhone(phone);
        if(!user) {
            cout << "\nERROR: User not found!\n";
            waitForEnter();
            return;
        }
        
        if(user->isLocked) {
            cout << "\nERROR: Account is locked! Please contact support.\n";
            waitForEnter();
            return;
        }
        
        cout << "Enter PIN: ";
        cin >> pin;
        
        if(!user->verifyPin(pin)) {
            cout << "\nERROR: Invalid PIN! Attempts left: " << (3 - user->failedAttempts) << "\n";
            if(user->isLocked) {
                cout << "Account has been locked due to too many failed attempts.\n";
                saveData();
            }
            waitForEnter();
            return;
        }
        
        cout << "Enter amount (KES): ";
        cin >> amount;
        
        if(amount <= 0 || amount > 200000) {
            cout << "\nERROR: Invalid amount! Amount must be between 1 and 200,000 KES.\n";
            waitForEnter();
            return;
        }
        
        if(user->balance < amount) {
            cout << "\nERROR: Insufficient balance! Available: KES " << user->balance << "\n";
            waitForEnter();
            return;
        }
        
        // Choose withdrawal method
        cout << "\nWithdrawal Method:\n";
        cout << "  [1] Agent\n";
        cout << "  [2] ATM\n";
        cout << "Choice: ";
        int method;
        cin >> method;
        
        double fee = 0;
        
        if(method == 1) {
            // Agent withdrawal
            if(agents.empty()) {
                cout << "\nERROR: No agents available!\n";
                waitForEnter();
                return;
            }
            
            displayAgents();
            cout << "Select agent (1-" << agents.size() << "): ";
            int agentChoice;
            cin >> agentChoice;
            
            if(agentChoice < 1 || agentChoice > agents.size()) {
                cout << "\nERROR: Invalid agent selection!\n";
                waitForEnter();
                return;
            }
            
            Agent& agent = agents[agentChoice - 1];
            
            if(!agent.canProcess(amount)) {
                cout << "\nERROR: Agent doesn't have sufficient float!\n";
                waitForEnter();
                return;
            }
            
            user->balance -= amount;
            agent.processWithdraw(amount);
            
            cout << "\nSUCCESS: Withdrawal Successful!\n";
            
        } else if(method == 2) {
            // ATM withdrawal
            if(atms.empty()) {
                cout << "\nERROR: No ATMs available!\n";
                waitForEnter();
                return;
            }
            
            displayAtms();
            cout << "Select ATM (1-" << atms.size() << "): ";
            int atmChoice;
            cin >> atmChoice;
            
            if(atmChoice < 1 || atmChoice > atms.size()) {
                cout << "\nERROR: Invalid ATM selection!\n";
                waitForEnter();
                return;
            }
            
            ATM& atm = atms[atmChoice - 1];
            fee = atm.calculateFee(amount);
            double totalWithdrawal = amount + fee;
            
            if(user->balance < totalWithdrawal) {
                cout << "\nERROR: Insufficient balance including fee! Need: KES " << totalWithdrawal << "\n";
                waitForEnter();
                return;
            }
            
            if(!atm.canDispense(amount)) {
                cout << "\nERROR: ATM doesn't have sufficient cash!\n";
                waitForEnter();
                return;
            }
            
            user->balance -= totalWithdrawal;
            atm.dispense(amount);
            
            cout << "\nSUCCESS: Withdrawal Successful!\n";
            cout << "Amount: KES " << amount << "\n";
            cout << "Fee: KES " << fee << "\n";
            cout << "Total Deducted: KES " << totalWithdrawal << "\n";
        } else {
            cout << "\nERROR: Invalid method!\n";
            waitForEnter();
            return;
        }
        
        string reference = generateReference();
        transactions.push_back(Transaction(phone, "WITHDRAWAL", amount, user->balance, reference));
        
        cout << "-------------------------------------------\n";
        cout << "Phone: " << phone << "\n";
        cout << "New Balance: KES " << user->balance << "\n";
        cout << "Reference: " << reference << "\n";
        cout << "-------------------------------------------\n";
        
        saveData();
        waitForEnter();
    }
    
    void sendMoney() {
        clearScreen();
        displayHeader("SEND MONEY");
        
        string senderPhone, receiverPhone, pin;
        double amount;
        
        cout << "\nYour phone number: ";
        cin >> senderPhone;
        
        User* sender = findUserByPhone(senderPhone);
        if(!sender) {
            cout << "\nERROR: Sender not found!\n";
            waitForEnter();
            return;
        }
        
        if(sender->isLocked) {
            cout << "\nERROR: Your account is locked!\n";
            waitForEnter();
            return;
        }
        
        cout << "Enter your PIN: ";
        cin >> pin;
        
        if(!sender->verifyPin(pin)) {
            cout << "\nERROR: Invalid PIN! Attempts left: " << (3 - sender->failedAttempts) << "\n";
            waitForEnter();
            return;
        }
        
        cout << "Receiver phone number: ";
        cin >> receiverPhone;
        
        User* receiver = findUserByPhone(receiverPhone);
        if(!receiver) {
            cout << "\nERROR: Receiver not found!\n";
            waitForEnter();
            return;
        }
        
        cout << "Enter amount (KES): ";
        cin >> amount;
        
        if(amount <= 0 || amount > 150000) {
            cout << "\nERROR: Invalid amount! Amount must be between 1 and 150,000 KES.\n";
            waitForEnter();
            return;
        }
        
        double fee = calculateSendFee(amount);
        double total = amount + fee;
        
        if(sender->balance < total) {
            cout << "\nERROR: Insufficient balance! Need: KES " << total 
                 << " (Amount: " << amount << " + Fee: " << fee << ")\n";
            waitForEnter();
            return;
        }
        
        displayLoadingBar("Processing transaction");
        
        sender->balance -= total;
        receiver->balance += amount;
        
        string reference = generateReference();
        transactions.push_back(Transaction(senderPhone, "SEND", amount, sender->balance, reference));
        transactions.push_back(Transaction(receiverPhone, "RECEIVE", amount, receiver->balance, reference));
        
        cout << "\nSUCCESS: Money Sent Successfully!\n";
        cout << "-------------------------------------------\n";
        cout << "Sent to: " << receiver->name << " (" << receiverPhone << ")\n";
        cout << "Amount: KES " << amount << "\n";
        cout << "Fee: KES " << fee << "\n";
        cout << "Your New Balance: KES " << sender->balance << "\n";
        cout << "Reference: " << reference << "\n";
        cout << "-------------------------------------------\n";
        
        saveData();
        waitForEnter();
    }
    
    double calculateSendFee(double amount) {
        if(amount <= 1000) return 5.0;
        if(amount <= 5000) return 15.0;
        if(amount <= 15000) return 30.0;
        if(amount <= 50000) return 50.0;
        return 75.0;
    }
    
    // ==================== TRANSACTIONS ====================
    void viewTransactions() {
        clearScreen();
        displayHeader("TRANSACTION HISTORY");
        
        string phone;
        cout << "\nEnter phone number: ";
        cin >> phone;
        
        User* user = findUserByPhone(phone);
        if(!user) {
            cout << "\nERROR: User not found!\n";
            waitForEnter();
            return;
        }
        
        if(user->isLocked) {
            cout << "\nERROR: Account is locked!\n";
            waitForEnter();
            return;
        }
        
        string pin;
        cout << "Enter PIN: ";
        cin >> pin;
        
        if(!user->verifyPin(pin)) {
            cout << "\nERROR: Invalid PIN!\n";
            waitForEnter();
            return;
        }
        
        vector<Transaction> userTransactions;
        for(const auto& trans : transactions) {
            if(trans.phone == phone) {
                userTransactions.push_back(trans);
            }
        }
        
        if(userTransactions.empty()) {
            cout << "\nNo transactions found for this user.\n";
            waitForEnter();
            return;
        }
        
        cout << "\n+--------------+--------------+------------+-----------------+------------+---------------------+\n";
        cout << "| Transaction  | Type         | Amount     | Reference       | Status     | Timestamp           |\n";
        cout << "+--------------+--------------+------------+-----------------+------------+---------------------+\n";
        
        for(const auto& trans : userTransactions) {
            trans.display();
        }
        
        cout << "+--------------+--------------+------------+-----------------+------------+---------------------+\n";
        cout << "\nTotal Transactions: " << userTransactions.size() << "\n";
        
        waitForEnter();
    }
    
    // ==================== ADMIN FUNCTIONS ====================
    void adminMenu() {
        while(true) {
            displayAdminMenu();
            int choice = getChoice(1, 6);
            
            switch(choice) {
                case 1: displayAllAgents(); break;
                case 2: addNewAgent(); break;
                case 3: displayAllAtms(); break;
                case 4: addNewAtm(); break;
                case 5: displayStatistics(); break;
                case 6: return;
            }
        }
    }
    
    void initializeDefaultAgents() {
        if(agents.empty()) {
            agents.push_back(Agent("John M-PESA Agent", "0712345678"));
            agents.push_back(Agent("Sarah Mobile Money", "0723456789"));
            agents.push_back(Agent("Peter Cash Services", "0734567890"));
        }
    }
    
    void initializeDefaultAtms() {
        if(atms.empty()) {
            atms.push_back(ATM("CBD Branch"));
            atms.push_back(ATM("Westlands Mall"));
            atms.push_back(ATM("Airport Terminal"));
        }
    }
    
    void displayAgents() {
        cout << "\n+----------+----------------------+---------------+---------------+--------------+----------+\n";
        cout << "| Agent ID | Name                 | Phone        | Float Balance | Transactions | Status   |\n";
        cout << "+----------+----------------------+---------------+---------------+--------------+----------+\n";
        
        for(size_t i = 0; i < agents.size(); i++) {
            cout << "| " << (i+1) << ". " << left << setw(6) << agents[i].agentId
                 << " | " << setw(20) << agents[i].name
                 << " | " << setw(13) << agents[i].phone
                 << " | " << setw(13) << fixed << setprecision(2) << agents[i].floatBalance
                 << " | " << setw(12) << agents[i].totalTransactions
                 << " | " << setw(8) << (agents[i].isActive ? "ACTIVE" : "INACTIVE") << " |\n";
        }
        
        cout << "+----------+----------------------+---------------+---------------+--------------+----------+\n";
    }
    
    void displayAllAgents() {
        clearScreen();
        displayHeader("ALL AGENTS");
        
        if(agents.empty()) {
            cout << "\nNo agents registered.\n";
        } else {
            displayAgents();
        }
        
        waitForEnter();
    }
    
    void addNewAgent() {
        clearScreen();
        displayHeader("ADD NEW AGENT");
        
        string name, phone;
        
        cout << "\nAgent Name: ";
        cin.ignore();
        getline(cin, name);
        
        cout << "Agent Phone: ";
        cin >> phone;
        
        agents.push_back(Agent(name, phone));
        
        cout << "\nSUCCESS: Agent added successfully!\n";
        cout << "Agent ID: " << agents.back().agentId << "\n";
        
        saveData();
        waitForEnter();
    }
    
    void displayAtms() {
        cout << "\n+------------+----------------------+---------------+---------------+----------+\n";
        cout << "| ATM ID     | Location             | Cash Available| Fee Rate      | Status   |\n";
        cout << "+------------+----------------------+---------------+---------------+----------+\n";
        
        for(size_t i = 0; i < atms.size(); i++) {
            cout << "| " << (i+1) << ". " << left << setw(8) << atms[i].atmId
                 << " | " << setw(20) << atms[i].location
                 << " | " << setw(13) << fixed << setprecision(2) << atms[i].cashAvailable
                 << " | " << setw(13) << (atms[i].feePercentage * 100) << "%"
                 << " | " << setw(8) << (atms[i].isOperational ? "ACTIVE" : "OFFLINE") << " |\n";
        }
        
        cout << "+------------+----------------------+---------------+---------------+----------+\n";
    }
    
    void displayAllAtms() {
        clearScreen();
        displayHeader("ALL ATMS");
        
        if(atms.empty()) {
            cout << "\nNo ATMs registered.\n";
        } else {
            displayAtms();
        }
        
        waitForEnter();
    }
    
    void addNewAtm() {
        clearScreen();
        displayHeader("ADD NEW ATM");
        
        string location;
        
        cout << "\nATM Location: ";
        cin.ignore();
        getline(cin, location);
        
        atms.push_back(ATM(location));
        
        cout << "\nSUCCESS: ATM added successfully!\n";
        cout << "ATM ID: " << atms.back().atmId << "\n";
        
        saveData();
        waitForEnter();
    }
    
    // ==================== HELPER FUNCTIONS ====================
    User* findUserByPhone(const string& phone) {
        for(auto& user : users) {
            if(user.phone == phone) {
                return &user;
            }
        }
        return nullptr;
    }
    
    string generateReference() {
        static mt19937 rng(chrono::steady_clock::now().time_since_epoch().count());
        uniform_int_distribution<int> dist(0, 35);
        const string chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
        string ref = "MP";
        
        for(int i = 0; i < 8; i++) {
            ref += chars[dist(rng)];
        }
        return ref;
    }
    
    int countActiveUsers() {
        int count = 0;
        for(const auto& user : users) {
            if(!user.isLocked) count++;
        }
        return count;
    }
    
    int countLockedAccounts() {
        int count = 0;
        for(const auto& user : users) {
            if(user.isLocked) count++;
        }
        return count;
    }
    
    int getChoice(int min, int max) {
        int choice;
        while(true) {
            cin >> choice;
            if(cin.fail() || choice < min || choice > max) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Invalid choice! Please enter " << min << "-" << max << ": ";
            } else {
                break;
            }
        }
        return choice;
    }
    
    // ==================== FILE I/O OPERATIONS ====================
    void saveData() {
        // Save users
        ofstream userFile(USERS_FILE);
        if(userFile.is_open()) {
            for(const auto& user : users) {
                userFile << user.userId << "|" << user.name << "|" << user.phone << "|" 
                        << user.pin << "|" << user.balance << "|" << user.failedAttempts << "|" 
                        << user.isLocked << "|" << user.registrationDate << "\n";
            }
            userFile.close();
        }
        
        // Save transactions
        ofstream transFile(TRANSACTIONS_FILE);
        if(transFile.is_open()) {
            for(const auto& trans : transactions) {
                transFile << trans.transactionId << "|" << trans.phone << "|" << trans.type << "|"
                         << trans.amount << "|" << trans.balanceAfter << "|" << trans.reference << "|"
                         << trans.status << "|" << trans.timestamp << "\n";
            }
            transFile.close();
        }
        
        // Save agents
        ofstream agentFile(AGENTS_FILE);
        if(agentFile.is_open()) {
            for(const auto& agent : agents) {
                agentFile << agent.agentId << "|" << agent.name << "|" << agent.phone << "|"
                         << agent.floatBalance << "|" << agent.totalTransactions << "|" 
                         << agent.isActive << "\n";
            }
            agentFile.close();
        }
    }
    
    void loadData() {
        // Load users
        ifstream userFile(USERS_FILE);
        if(userFile.is_open()) {
            string line;
            while(getline(userFile, line)) {
                stringstream ss(line);
                string userId, name, phone, pin, regDate;
                double balance;
                int failedAttempts;
                bool isLocked;
                
                getline(ss, userId, '|');
                getline(ss, name, '|');
                getline(ss, phone, '|');
                getline(ss, pin, '|');
                ss >> balance;
                ss.ignore();
                ss >> failedAttempts;
                ss.ignore();
                ss >> isLocked;
                ss.ignore();
                getline(ss, regDate);
                
                User user(name, phone, pin);
                user.userId = userId;
                user.balance = balance;
                user.failedAttempts = failedAttempts;
                user.isLocked = isLocked;
                user.registrationDate = regDate;
                users.push_back(user);
            }
            userFile.close();
        }
        
        // Load transactions
        ifstream transFile(TRANSACTIONS_FILE);
        if(transFile.is_open()) {
            string line;
            while(getline(transFile, line)) {
                stringstream ss(line);
                string transId, phone, type, reference, status, timestamp;
                double amount, balanceAfter;
                
                getline(ss, transId, '|');
                getline(ss, phone, '|');
                getline(ss, type, '|');
                ss >> amount;
                ss.ignore();
                ss >> balanceAfter;
                ss.ignore();
                getline(ss, reference, '|');
                getline(ss, status, '|');
                getline(ss, timestamp);
                
                Transaction trans(phone, type, amount, balanceAfter, reference, status);
                trans.transactionId = transId;
                trans.timestamp = timestamp;
                transactions.push_back(trans);
            }
            transFile.close();
        }
        
        // Load agents
        ifstream agentFile(AGENTS_FILE);
        if(agentFile.is_open()) {
            string line;
            while(getline(agentFile, line)) {
                stringstream ss(line);
                string agentId, name, phone;
                double floatBalance, totalTransactions;
                bool isActive;
                
                getline(ss, agentId, '|');
                getline(ss, name, '|');
                getline(ss, phone, '|');
                ss >> floatBalance;
                ss.ignore();
                ss >> totalTransactions;
                ss.ignore();
                ss >> isActive;
                
                Agent agent(name, phone);
                agent.agentId = agentId;
                agent.floatBalance = floatBalance;
                agent.totalTransactions = totalTransactions;
                agent.isActive = isActive;
                agents.push_back(agent);
            }
            agentFile.close();
        }
    }
};

// ==================== MAIN FUNCTION ====================
int main() {
    srand(time(nullptr));
    
    cout << "\n===========================================\n";
    cout << "      M-PESA SIMULATOR v2.0\n";
    cout << "   The Future of Mobile Money\n";
    cout << "===========================================\n";
    
    this_thread::sleep_for(chrono::seconds(2));
    
    System mpesa;
    mpesa.run();
    
    return 0;
}