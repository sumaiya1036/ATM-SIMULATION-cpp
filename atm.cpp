#include <bits/stdc++.h>
#include <thread>
#include <chrono>
using namespace std;

// Clear screen function (cross-platform)
void clearScreen()
{
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

// Function to simulate loading effect
void showLoadingEffect(const string &message, int duration = 1)
{
    cout << message;
    for (int i = 0; i < 3; i++)
    {
        this_thread::sleep_for(chrono::milliseconds(300 * duration));
        cout << ".";
        cout.flush();
    }
    cout << endl;
    this_thread::sleep_for(chrono::milliseconds(300 * duration));
}

// User structure to store account information
struct User
{
    int accountNumber;
    string name;
    string pin;
    double balance;

    // Default constructor
    User() : accountNumber(0), name(""), pin(""), balance(0.0) {}

    // Parameterized constructor
    User(int accNo, const string &userName, const string &userPin, double initialBalance)
        : accountNumber(accNo), name(userName), pin(userPin), balance(initialBalance) {}
};

// Loan structure to store loan information
struct Loan
{
    int loanId;
    int accountNumber;
    double amount;
    double interestRate;
    int termMonths;
    double monthlyPayment;
    double remainingAmount;
    string applicationDate;
    bool approved;

    // Default constructor
    Loan() : loanId(0), accountNumber(0), amount(0.0), interestRate(0.0),
             termMonths(0), monthlyPayment(0.0), remainingAmount(0.0),
             applicationDate(""), approved(false) {}

    // Calculate monthly payment (principal + interest)
    void calculateMonthlyPayment()
    {
        // Simple interest calculation for monthly payment
        double totalAmount = amount + (amount * interestRate * termMonths / 12.0 / 100.0);
        monthlyPayment = totalAmount / termMonths;
        remainingAmount = totalAmount;
    }

    // Convert loan to string format for storage
    string toString() const
    {
        stringstream ss;
        ss << loanId << "|"
           << accountNumber << "|"
           << amount << "|"
           << interestRate << "|"
           << termMonths << "|"
           << monthlyPayment << "|"
           << remainingAmount << "|"
           << applicationDate << "|"
           << (approved ? "1" : "0");
        return ss.str();
    }
};

// Transaction enum to represent transaction types
enum class TransactionType
{
    DEPOSIT,
    WITHDRAWAL,
    TRANSFER_SENT,
    TRANSFER_RECEIVED,
    PIN_CHANGE,
    LOAN_APPLICATION,
    LOAN_PAYMENT
};

// Transaction structure
struct Transaction
{
    int accountNumber;
    TransactionType type;
    double amount;
    string timestamp;
    string description;

    // Convert transaction to string format for storage
    string toString() const
    {
        stringstream ss;

        // Format based on transaction type
        switch (type)
        {
        case TransactionType::DEPOSIT:
            ss << "+" << amount << " | " << timestamp << " | " << description;
            break;
        case TransactionType::WITHDRAWAL:
            ss << "-" << amount << " | " << timestamp << " | " << description;
            break;
        case TransactionType::TRANSFER_SENT:
            ss << "-" << amount << " | " << timestamp << " | " << description;
            break;
        case TransactionType::TRANSFER_RECEIVED:
            ss << "+" << amount << " | " << timestamp << " | " << description;
            break;
        case TransactionType::PIN_CHANGE:
            ss << "PIN | " << timestamp << " | " << description;
            break;
        case TransactionType::LOAN_APPLICATION:
            ss << "LOAN | " << timestamp << " | " << description;
            break;
        case TransactionType::LOAN_PAYMENT:
            ss << "-" << amount << " | " << timestamp << " | " << description;
            break;
        }

        return ss.str();
    }
};

// Global variables
map<int, User> users;              // Map to store all users
map<int, Loan> loans;              // Map to store all loans
string USERS_FILE = "users.txt";   // File path to store user data
string LOANS_FILE = "loans.txt";   // File path to store loan data
const string ADMIN_PIN = "0000";   // Admin PIN
double ATM_CASH_LIMIT = 50000.0;   // ATM cash limit
double CURRENT_ATM_CASH = 50000.0; // Current cash in ATM
double MAX_LOAN_LIMIT = 100000.0;  // Maximum loan amount allowed
double MIN_LOAN_AMOUNT = 1000.0;   // Minimum loan amount

// Function to trim whitespace from strings
string trim(const string &str)
{
    size_t first = str.find_first_not_of(" \t\n\r");
    if (first == string::npos)
    {
        return "";
    }
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, (last - first + 1));
}

// Function to split string by delimiter
vector<string> split(const string &str, char delimiter)
{
    vector<string> tokens;
    stringstream ss(str);
    string token;

    while (getline(ss, token, delimiter))
    {
        tokens.push_back(trim(token));
    }

    return tokens;
}

// Function to get current timestamp
string getCurrentTimestamp()
{
    auto now = chrono::system_clock::now();
    time_t now_time = chrono::system_clock::to_time_t(now);

    tm *now_tm = localtime(&now_time);

    char buffer[80];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", now_tm);

    return string(buffer);
}

// Function to load users from file
bool loadUsers()
{
    ifstream file(USERS_FILE);

    if (!file.is_open())
    {
        // If file doesn't exist, create an empty one
        ofstream newFile(USERS_FILE);
        newFile.close();
        return true;
    }

    string line;
    while (getline(file, line))
    {
        if (line.empty())
            continue;

        vector<string> parts = split(line, '|');
        if (parts.size() >= 4)
        {
            int accountNumber = stoi(parts[0]);
            string name = parts[1];
            string pin = parts[2];
            double balance = stod(parts[3]);

            users[accountNumber] = User(accountNumber, name, pin, balance);
        }
    }

    file.close();
    return true;
}

// Function to load loans from file
bool loadLoans()
{
    ifstream file(LOANS_FILE);

    if (!file.is_open())
    {
        // If file doesn't exist, create an empty one
        ofstream newFile(LOANS_FILE);
        newFile.close();
        return true;
    }

    string line;
    while (getline(file, line))
    {
        if (line.empty())
            continue;

        vector<string> parts = split(line, '|');
        if (parts.size() >= 9)
        {
            Loan loan;
            loan.loanId = stoi(parts[0]);
            loan.accountNumber = stoi(parts[1]);
            loan.amount = stod(parts[2]);
            loan.interestRate = stod(parts[3]);
            loan.termMonths = stoi(parts[4]);
            loan.monthlyPayment = stod(parts[5]);
            loan.remainingAmount = stod(parts[6]);
            loan.applicationDate = parts[7];
            loan.approved = (parts[8] == "1");

            loans[loan.loanId] = loan;
        }
    }

    file.close();
    return true;
}

// Function to save users to file
bool saveUsers()
{
    ofstream file(USERS_FILE);

    if (!file.is_open())
    {
        cerr << "Error opening file for writing: " << USERS_FILE << endl;
        return false;
    }

    for (const auto &pair : users)
    {
        const User &user = pair.second;
        file << user.accountNumber << "|"
             << user.name << "|"
             << user.pin << "|"
             << user.balance << endl;
    }

    file.close();
    return true;
}

// Function to save loans to file
bool saveLoans()
{
    ofstream file(LOANS_FILE);

    if (!file.is_open())
    {
        cerr << "Error opening file for writing: " << LOANS_FILE << endl;
        return false;
    }

    for (const auto &pair : loans)
    {
        const Loan &loan = pair.second;
        file << loan.toString() << endl;
    }

    file.close();
    return true;
}

// Function to get transaction history for an account
vector<string> getTransactionHistory(int accountNumber)
{
    vector<string> transactions;
    string filename = "transactions_" + to_string(accountNumber) + ".txt";

    ifstream file(filename);
    if (!file.is_open())
    {
        return transactions; // Return empty vector if file doesn't exist
    }

    string line;
    while (getline(file, line))
    {
        if (!line.empty())
        {
            transactions.push_back(line);
        }
    }

    file.close();
    return transactions;
}

// Function to save a transaction to file
bool saveTransaction(int accountNumber, const Transaction &transaction)
{
    string filename = "transactions_" + to_string(accountNumber) + ".txt";

    // Open in append mode
    ofstream file(filename, ios::app);

    if (!file.is_open())
    {
        cerr << "Error opening transaction file: " << filename << endl;
        return false;
    }

    file << transaction.toString() << endl;
    file.close();
    return true;
}

// Function to get recent transactions as a stack
stack<string> getRecentTransactions(int accountNumber, int count)
{
    vector<string> allTransactions = getTransactionHistory(accountNumber);
    stack<string> recentTransactions;

    // Start from the most recent (end of vector) and go backwards
    int start = static_cast<int>(allTransactions.size()) - 1;
    int end = max(0, start - count + 1);

    for (int i = start; i >= end; i--)
    {
        recentTransactions.push(allTransactions[i]);
    }

    return recentTransactions;
}

// Function to generate a new account number
int generateAccountNumber()
{
    // Find the highest account number and add 1
    int maxAccountNumber = 1000; // Start with 1001 as the first account

    for (const auto &pair : users)
    {
        if (pair.first > maxAccountNumber)
        {
            maxAccountNumber = pair.first;
        }
    }

    return maxAccountNumber + 1;
}

// Function to generate a new loan ID
int generateLoanId()
{
    // Find the highest loan ID and add 1
    int maxLoanId = 1000; // Start with 1001 as the first loan

    for (const auto &pair : loans)
    {
        if (pair.first > maxLoanId)
        {
            maxLoanId = pair.first;
        }
    }

    return maxLoanId + 1;
}

// Function to create a new user
bool createUser(const string &name, const string &pin, double initialBalance)
{
    int accountNumber = generateAccountNumber();

    // Validate initial deposit
    if (initialBalance < 0)
    {
        cout << "Initial balance cannot be negative." << endl;
        return false;
    }

    // Create user and add to map
    users[accountNumber] = User(accountNumber, name, pin, initialBalance);

    // Save users to file
    if (!saveUsers())
    {
        cout << "Error saving users to file." << endl;
        return false;
    }

    // Create transaction record for initial deposit (if any)
    if (initialBalance > 0)
    {
        Transaction transaction;
        transaction.accountNumber = accountNumber;
        transaction.type = TransactionType::DEPOSIT;
        transaction.amount = initialBalance;
        transaction.timestamp = getCurrentTimestamp();
        transaction.description = "Initial deposit";

        saveTransaction(accountNumber, transaction);
    }

    return true;
}

// Function to authenticate user
bool authenticateUser(int accountNumber, const string &pin)
{
    auto it = users.find(accountNumber);

    if (it == users.end())
    {
        return false; // Account not found
    }

    return it->second.pin == pin;
}

// Function to check balance
double checkBalance(int accountNumber)
{
    auto it = users.find(accountNumber);

    if (it == users.end())
    {
        return -1; // Account not found
    }

    return it->second.balance;
}

// Function to deposit money
bool deposit(int accountNumber, double amount)
{
    if (amount <= 0)
    {
        cout << "Deposit amount must be positive." << endl;
        return false;
    }

    auto it = users.find(accountNumber);
    if (it == users.end())
    {
        cout << "Account not found." << endl;
        return false;
    }

    // Check if adding this amount would exceed ATM cash limit
    if (CURRENT_ATM_CASH + amount > ATM_CASH_LIMIT)
    {
        cout << "Deposit rejected: ATM cash limit would be exceeded." << endl;
        return false;
    }

    // Update user balance
    it->second.balance += amount;
    CURRENT_ATM_CASH += amount;

    // Create and save transaction
    Transaction transaction;
    transaction.accountNumber = accountNumber;
    transaction.type = TransactionType::DEPOSIT;
    transaction.amount = amount;
    transaction.timestamp = getCurrentTimestamp();
    transaction.description = "Deposit";

    saveTransaction(accountNumber, transaction);

    // Save updated user data
    saveUsers();

    return true;
}

// Function to withdraw money
bool withdraw(int accountNumber, double amount)
{
    if (amount <= 0)
    {
        cout << "Withdrawal amount must be positive." << endl;
        return false;
    }

    auto it = users.find(accountNumber);
    if (it == users.end())
    {
        cout << "Account not found." << endl;
        return false;
    }

    // Check if user has sufficient balance
    if (it->second.balance < amount)
    {
        cout << "Insufficient balance." << endl;
        return false;
    }

    // Check if ATM has sufficient cash
    if (CURRENT_ATM_CASH < amount)
    {
        cout << "ATM does not have sufficient cash." << endl;
        return false;
    }

    // Update user balance
    it->second.balance -= amount;
    CURRENT_ATM_CASH -= amount;

    // Create and save transaction
    Transaction transaction;
    transaction.accountNumber = accountNumber;
    transaction.type = TransactionType::WITHDRAWAL;
    transaction.amount = amount;
    transaction.timestamp = getCurrentTimestamp();
    transaction.description = "Withdrawal";

    saveTransaction(accountNumber, transaction);

    // Save updated user data
    saveUsers();

    return true;
}

// Function to transfer money between accounts
bool transfer(int senderAccount, int receiverAccount, double amount)
{
    if (amount <= 0)
    {
        cout << "Transfer amount must be positive." << endl;
        return false;
    }

    if (senderAccount == receiverAccount)
    {
        cout << "Cannot transfer to the same account." << endl;
        return false;
    }

    auto senderIt = users.find(senderAccount);
    auto receiverIt = users.find(receiverAccount);

    if (senderIt == users.end())
    {
        cout << "Sender account not found." << endl;
        return false;
    }

    if (receiverIt == users.end())
    {
        cout << "Receiver account not found." << endl;
        return false;
    }

    // Check if sender has sufficient balance
    if (senderIt->second.balance < amount)
    {
        cout << "Insufficient balance for transfer." << endl;
        return false;
    }

    // Update balances
    senderIt->second.balance -= amount;
    receiverIt->second.balance += amount;

    // Create and save sender transaction
    Transaction senderTransaction;
    senderTransaction.accountNumber = senderAccount;
    senderTransaction.type = TransactionType::TRANSFER_SENT;
    senderTransaction.amount = amount;
    senderTransaction.timestamp = getCurrentTimestamp();
    senderTransaction.description = "Transfer to Acc#" + to_string(receiverAccount);

    saveTransaction(senderAccount, senderTransaction);

    // Create and save receiver transaction
    Transaction receiverTransaction;
    receiverTransaction.accountNumber = receiverAccount;
    receiverTransaction.type = TransactionType::TRANSFER_RECEIVED;
    receiverTransaction.amount = amount;
    receiverTransaction.timestamp = getCurrentTimestamp();
    receiverTransaction.description = "Transfer from Acc#" + to_string(senderAccount);

    saveTransaction(receiverAccount, receiverTransaction);

    // Save updated user data
    saveUsers();

    return true;
}

// Function to change PIN
bool changePin(int accountNumber, const string &oldPin, const string &newPin)
{
    auto it = users.find(accountNumber);

    if (it == users.end())
    {
        cout << "Account not found." << endl;
        return false;
    }

    if (it->second.pin != oldPin)
    {
        cout << "Incorrect old PIN." << endl;
        return false;
    }

    if (newPin.length() != 4 || !all_of(newPin.begin(), newPin.end(), ::isdigit))
    {
        cout << "PIN must be a 4-digit number." << endl;
        return false;
    }

    // Update PIN
    it->second.pin = newPin;

    // Create and save transaction
    Transaction transaction;
    transaction.accountNumber = accountNumber;
    transaction.type = TransactionType::PIN_CHANGE;
    transaction.amount = 0;
    transaction.timestamp = getCurrentTimestamp();
    transaction.description = "PIN changed";

    saveTransaction(accountNumber, transaction);

    // Save updated user data
    saveUsers();

    return true;
}

// Function to apply for a loan
int applyForLoan(int accountNumber, double amount, int termMonths)
{
    auto it = users.find(accountNumber);
    if (it == users.end())
    {
        cout << "Account not found." << endl;
        return -1;
    }

    // Check if loan amount is within allowed limits
    if (amount < MIN_LOAN_AMOUNT)
    {
        cout << "Loan amount must be at least $" << MIN_LOAN_AMOUNT << endl;
        return -1;
    }

    if (amount > MAX_LOAN_LIMIT)
    {
        cout << "Loan amount cannot exceed $" << MAX_LOAN_LIMIT << endl;
        return -1;
    }

    // Check if term is valid (between 6 and 60 months)
    if (termMonths < 6 || termMonths > 60)
    {
        cout << "Loan term must be between 6 and 60 months." << endl;
        return -1;
    }

    // Create a new loan
    Loan loan;
    loan.loanId = generateLoanId();
    loan.accountNumber = accountNumber;
    loan.amount = amount;
    loan.interestRate = 10.0; // 10% fixed interest rate
    loan.termMonths = termMonths;
    loan.applicationDate = getCurrentTimestamp();
    loan.approved = false; // Loans are pending approval by default

    // Calculate monthly payment
    loan.calculateMonthlyPayment();

    // Add loan to the map
    loans[loan.loanId] = loan;

    // Create transaction record for loan application
    Transaction transaction;
    transaction.accountNumber = accountNumber;
    transaction.type = TransactionType::LOAN_APPLICATION;
    transaction.amount = amount;
    transaction.timestamp = getCurrentTimestamp();
    transaction.description = "Loan application #" + to_string(loan.loanId);

    saveTransaction(accountNumber, transaction);

    // Save all loans to file
    saveLoans();

    return loan.loanId;
}

// Function to approve a loan (admin only)
bool approveLoan(int loanId)
{
    auto it = loans.find(loanId);
    if (it == loans.end())
    {
        cout << "Loan not found." << endl;
        return false;
    }

    // Check if loan is already approved
    if (it->second.approved)
    {
        cout << "Loan is already approved." << endl;
        return false;
    }

    // Approve the loan
    it->second.approved = true;

    // Add loan amount to user's balance
    auto userIt = users.find(it->second.accountNumber);
    if (userIt != users.end())
    {
        userIt->second.balance += it->second.amount;

        // Create transaction for loan disbursement
        Transaction transaction;
        transaction.accountNumber = it->second.accountNumber;
        transaction.type = TransactionType::DEPOSIT;
        transaction.amount = it->second.amount;
        transaction.timestamp = getCurrentTimestamp();
        transaction.description = "Loan disbursement #" + to_string(loanId);

        saveTransaction(it->second.accountNumber, transaction);

        // Save updated user data
        saveUsers();
    }

    // Save loans data
    saveLoans();

    return true;
}

// Function to get active loans for an account
vector<Loan> getActiveLoans(int accountNumber)
{
    vector<Loan> activeLoans;

    for (const auto &pair : loans)
    {
        const Loan &loan = pair.second;
        if (loan.accountNumber == accountNumber && loan.approved && loan.remainingAmount > 0)
        {
            activeLoans.push_back(loan);
        }
    }

    return activeLoans;
}

// Function to make a loan payment
bool makeLoanPayment(int accountNumber, int loanId)
{
    auto loanIt = loans.find(loanId);
    if (loanIt == loans.end())
    {
        cout << "Loan not found." << endl;
        return false;
    }

    Loan &loan = loanIt->second;

    // Check if the loan belongs to this account
    if (loan.accountNumber != accountNumber)
    {
        cout << "This loan does not belong to your account." << endl;
        return false;
    }

    // Check if the loan is approved
    if (!loan.approved)
    {
        cout << "This loan is not yet approved." << endl;
        return false;
    }

    // Check if there's anything left to pay
    if (loan.remainingAmount <= 0)
    {
        cout << "This loan has already been fully paid." << endl;
        return false;
    }

    auto userIt = users.find(accountNumber);
    if (userIt == users.end())
    {
        cout << "Account not found." << endl;
        return false;
    }

    // Check if user has enough balance to make the payment
    if (userIt->second.balance < loan.monthlyPayment)
    {
        cout << "Insufficient balance to make the loan payment." << endl;
        return false;
    }

    // Make the payment
    double paymentAmount = min(loan.monthlyPayment, loan.remainingAmount);

    // Update user balance
    userIt->second.balance -= paymentAmount;

    // Update loan remaining amount
    loan.remainingAmount -= paymentAmount;

    // Create transaction for loan payment
    Transaction transaction;
    transaction.accountNumber = accountNumber;
    transaction.type = TransactionType::LOAN_PAYMENT;
    transaction.amount = paymentAmount;
    transaction.timestamp = getCurrentTimestamp();
    transaction.description = "Payment for loan #" + to_string(loanId);

    saveTransaction(accountNumber, transaction);

    // Save updated user and loan data
    saveUsers();
    saveLoans();

    return true;
}

// Function to display welcome screen
void displayWelcomeScreen()
{
    clearScreen();
    cout << "=======================================" << endl;
    cout << "||                                   ||" << endl;
    cout << "||        WELCOME TO THE ATM         ||" << endl;
    cout << "||                                   ||" << endl;
    cout << "=======================================" << endl;
    cout << endl;

    showLoadingEffect("Initializing ATM", 2);
    cout << "ATM Ready!" << endl;
    this_thread::sleep_for(chrono::seconds(1));
}

// Function to display user menu
void displayUserMenu()
{
    clearScreen();
    cout << "=======================================" << endl;
    cout << "||           USER MENU               ||" << endl;
    cout << "=======================================" << endl;
    cout << "1. Check Balance" << endl;
    cout << "2. Deposit Money" << endl;
    cout << "3. Withdraw Money" << endl;
    cout << "4. Transfer Money" << endl;
    cout << "5. View Transaction History" << endl;
    cout << "6. Change PIN" << endl;
    cout << "7. Apply for Loan" << endl;
    cout << "8. View Active Loans" << endl;
    cout << "9. Make Loan Payment" << endl;
    cout << "10. Logout" << endl;
    cout << "=======================================" << endl;
    cout << "Enter your choice: ";
}

// Function to display admin menu
void displayAdminMenu()
{
    clearScreen();
    cout << "=======================================" << endl;
    cout << "||           ADMIN MENU              ||" << endl;
    cout << "=======================================" << endl;
    cout << "1. View All Accounts" << endl;
    cout << "2. Delete User Account" << endl;
    cout << "3. View Total ATM Balance" << endl;
    cout << "4. Set ATM Cash Limit" << endl;
    cout << "5. View Pending Loans" << endl;
    cout << "6. Approve Loan" << endl;
    cout << "7. Set Max Loan Limit" << endl;
    cout << "8. Logout" << endl;
    cout << "=======================================" << endl;
    cout << "Enter your choice: ";
}

// Function to display main menu
void displayMainMenu()
{
    clearScreen();
    cout << "=======================================" << endl;
    cout << "||           MAIN MENU               ||" << endl;
    cout << "=======================================" << endl;
    cout << "1. Create New Account" << endl;
    cout << "2. Login to Existing Account" << endl;
    cout << "3. Admin Login" << endl;
    cout << "4. Exit" << endl;
    cout << "=======================================" << endl;
    cout << "Enter your choice: ";
}

// Function to handle admin login
bool adminLogin()
{
    string pin;
    cout << "Enter admin PIN: ";
    cin >> pin;

    return pin == ADMIN_PIN;
}

// Function to get total ATM balance (sum of all user balances)
double getTotalATMBalance()
{
    double total = 0.0;
    for (const auto &pair : users)
    {
        total += pair.second.balance;
    }
    return total;
}

// Function to delete a user account
bool deleteUserAccount(int accountNumber)
{
    auto it = users.find(accountNumber);

    if (it == users.end())
    {
        cout << "Account not found." << endl;
        return false;
    }

    // Remove user from map
    users.erase(it);

    // Save updated users file
    saveUsers();

    return true;
}

// Function to display pending loans
void displayPendingLoans()
{
    vector<Loan> pendingLoans;

    for (const auto &pair : loans)
    {
        if (!pair.second.approved)
        {
            pendingLoans.push_back(pair.second);
        }
    }

    if (pendingLoans.empty())
    {
        cout << "No pending loan applications found." << endl;
        return;
    }

    cout << left << setw(10) << "Loan ID"
         << setw(15) << "Account No."
         << setw(12) << "Amount"
         << setw(12) << "Interest"
         << setw(10) << "Term"
         << "Application Date" << endl;
    cout << "---------------------------------------------------------------------------------" << endl;

    for (const Loan &loan : pendingLoans)
    {
        cout << left << setw(10) << loan.loanId
             << setw(15) << loan.accountNumber
             << "$" << fixed << setprecision(2) << setw(10) << loan.amount
             << setw(12) << loan.interestRate << "%"
             << setw(10) << loan.termMonths << "mo"
             << loan.applicationDate << endl;
    }
}

// Function to display active loans for a user
void displayActiveLoans(int accountNumber)
{
    vector<Loan> active = getActiveLoans(accountNumber);

    if (active.empty())
    {
        cout << "You have no active loans." << endl;
        return;
    }

    cout << left << setw(10) << "Loan ID"
         << setw(15) << "Amount"
         << setw(15) << "Monthly Pymt"
         << setw(15) << "Remaining"
         << setw(10) << "Term"
         << "Start Date" << endl;
    cout << "---------------------------------------------------------------------------------" << endl;

    for (const Loan &loan : active)
    {
        cout << left << setw(10) << loan.loanId
             << "$" << fixed << setprecision(2) << setw(13) << loan.amount
             << "$" << fixed << setprecision(2) << setw(13) << loan.monthlyPayment
             << "$" << fixed << setprecision(2) << setw(13) << loan.remainingAmount
             << setw(10) << loan.termMonths << "mo"
             << loan.applicationDate << endl;
    }
}

// Function to run the ATM simulation
void runATM()
{
    // Load users and loans from file
    loadUsers();
    loadLoans();

    // Display welcome screen
    displayWelcomeScreen();
    // Main operation loop
    bool exitProgram = false;
    while (!exitProgram)
    {
        displayMainMenu();

        int choice;
        cin >> choice;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        switch (choice)
        {
        case 1: // Create New Account
        {
            clearScreen();
            cout << "===== Create New Account =====" << endl;

            string name, pin;
            double initialDeposit;

            cout << "Enter your name: ";
            getline(cin, name);

            cout << "Enter 4-digit PIN: ";
            cin >> pin;

            if (pin.length() != 4 || !all_of(pin.begin(), pin.end(), ::isdigit))
            {
                cout << "PIN must be a 4-digit number." << endl;
                break;
            }

            cout << "Enter initial deposit amount: $";
            cin >> initialDeposit;

            if (createUser(name, pin, initialDeposit))
            {
                cout << "Account created successfully!" << endl;
                cout << "Your account number is: " << generateAccountNumber() - 1 << endl;
                cout << "Please remember this number for login." << endl;
            }
            else
            {
                cout << "Failed to create account." << endl;
            }

            cout << "Press Enter to continue...";
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cin.get();
            break;
        }

        case 2: // Login to Existing Account
        {
            clearScreen();
            cout << "===== Account Login =====" << endl;

            int accountNum;
            string pin;

            cout << "Enter your account number: ";
            cin >> accountNum;
            cout << "Enter your PIN: ";
            cin >> pin;

            if (authenticateUser(accountNum, pin))
            {
                cout << "Login successful!" << endl;
                showLoadingEffect("Loading account details");

                bool loggedIn = true;
                while (loggedIn)
                {
                    displayUserMenu();

                    int userChoice;
                    cin >> userChoice;
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');

                    switch (userChoice)
                    {
                    case 1: // Check Balance
                        clearScreen();
                        cout << "===== Balance Inquiry =====" << endl;
                        cout << "Current Balance: $" << fixed << setprecision(2) << checkBalance(accountNum) << endl;
                        break;

                    case 2: // Deposit Money
                    {
                        clearScreen();
                        cout << "===== Deposit Money =====" << endl;
                        double amount;
                        cout << "Enter amount to deposit: $";
                        cin >> amount;

                        if (deposit(accountNum, amount))
                        {
                            cout << "Deposit successful!" << endl;
                            cout << "New Balance: $" << fixed << setprecision(2) << checkBalance(accountNum) << endl;
                        }
                        break;
                    }

                    case 3: // Withdraw Money
                    {
                        clearScreen();
                        cout << "===== Withdraw Money =====" << endl;
                        double amount;
                        cout << "Enter amount to withdraw: $";
                        cin >> amount;

                        if (withdraw(accountNum, amount))
                        {
                            cout << "Withdrawal successful!" << endl;
                            cout << "New Balance: $" << fixed << setprecision(2) << checkBalance(accountNum) << endl;
                        }
                        break;
                    }

                    case 4: // Transfer Money
                    {
                        clearScreen();
                        cout << "===== Transfer Money =====" << endl;
                        int recvAccount;
                        double amount;

                        cout << "Enter recipient account number: ";
                        cin >> recvAccount;
                        cout << "Enter amount to transfer: $";
                        cin >> amount;

                        if (transfer(accountNum, recvAccount, amount))
                        {
                            cout << "Transfer successful!" << endl;
                            cout << "New Balance: $" << fixed << setprecision(2) << checkBalance(accountNum) << endl;
                        }
                        break;
                    }

                    case 5: // View Transaction History
                    {
                        clearScreen();
                        cout << "===== Transaction History =====" << endl;
                        vector<string> history = getTransactionHistory(accountNum);

                        if (history.empty())
                        {
                            cout << "No transaction history available." << endl;
                        }
                        else
                        {
                            cout << "Recent Transactions:" << endl;
                            cout << "-------------------------------------" << endl;

                            for (const string &transaction : history)
                            {
                                cout << transaction << endl;
                            }
                        }
                        break;
                    }

                    case 6: // Change PIN
                    {
                        clearScreen();
                        cout << "===== Change PIN =====" << endl;
                        string oldPin, newPin;

                        cout << "Enter current PIN: ";
                        cin >> oldPin;
                        cout << "Enter new PIN (4 digits): ";
                        cin >> newPin;

                        if (changePin(accountNum, oldPin, newPin))
                        {
                            cout << "PIN changed successfully!" << endl;
                        }
                        break;
                    }

                    case 7: // Apply for Loan
                    {
                        clearScreen();
                        cout << "===== Loan Application =====" << endl;
                        double amount;
                        int term;

                        cout << "Enter loan amount ($" << MIN_LOAN_AMOUNT << " - $" << MAX_LOAN_LIMIT << "): $";
                        cin >> amount;
                        cout << "Enter loan term (6-60 months): ";
                        cin >> term;

                        int loanId = applyForLoan(accountNum, amount, term);
                        if (loanId != -1)
                        {
                            cout << "Loan application submitted successfully!" << endl;
                            cout << "Your loan ID is: " << loanId << endl;
                            cout << "Loan status: Pending Approval" << endl;
                        }
                        break;
                    }

                    case 8: // View Active Loans
                    {
                        clearScreen();
                        cout << "===== Active Loans =====" << endl;
                        displayActiveLoans(accountNum);
                        break;
                    }

                    case 9: // Make Loan Payment
                    {
                        clearScreen();
                        cout << "===== Loan Payment =====" << endl;

                        // First display active loans
                        displayActiveLoans(accountNum);

                        int loanId;
                        cout << "\nEnter loan ID to make payment: ";
                        cin >> loanId;

                        if (makeLoanPayment(accountNum, loanId))
                        {
                            cout << "Payment successful!" << endl;
                            cout << "New Balance: $" << fixed << setprecision(2) << checkBalance(accountNum) << endl;
                        }
                        break;
                    }

                    case 10: // Logout
                        loggedIn = false;
                        cout << "Logging out..." << endl;
                        break;

                    default:
                        cout << "Invalid choice. Please try again." << endl;
                    }

                    if (loggedIn)
                    {
                        cout << "Press Enter to continue...";
                        cin.get();
                    }
                }
            }
            else
            {
                cout << "Invalid account number or PIN." << endl;
            }

            cout << "Press Enter to continue...";
            cin.get();
            break;
        }

        case 3: // Admin Login
        {
            clearScreen();
            cout << "===== Admin Login =====" << endl;

            if (adminLogin())
            {
                cout << "Admin login successful!" << endl;
                showLoadingEffect("Loading admin panel");

                bool adminLoggedIn = true;
                while (adminLoggedIn)
                {
                    displayAdminMenu();

                    int adminChoice;
                    cin >> adminChoice;
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');

                    switch (adminChoice)
                    {
                    case 1: // View All Accounts
                    {
                        clearScreen();
                        cout << "===== All Accounts =====" << endl;

                        cout << left << setw(10) << "Acc No."
                             << setw(20) << "Name"
                             << "Balance" << endl;
                        cout << "------------------------------------" << endl;

                        for (const auto &pair : users)
                        {
                            const User &user = pair.second;
                            cout << left << setw(10) << user.accountNumber
                                 << setw(20) << user.name
                                 << "$" << fixed << setprecision(2) << user.balance << endl;
                        }
                        break;
                    }

                    case 2: // Delete User Account
                    {
                        clearScreen();
                        cout << "===== Delete User Account =====" << endl;

                        int accNum;
                        cout << "Enter account number to delete: ";
                        cin >> accNum;

                        if (deleteUserAccount(accNum))
                        {
                            cout << "Account deleted successfully!" << endl;
                        }
                        break;
                    }

                    case 3: // View Total ATM Balance
                    {
                        clearScreen();
                        cout << "===== ATM Balance Status =====" << endl;
                        cout << "Current ATM Cash: $" << fixed << setprecision(2) << CURRENT_ATM_CASH << endl;
                        cout << "Total User Balances: $" << fixed << setprecision(2) << getTotalATMBalance() << endl;
                        break;
                    }

                    case 4: // Set ATM Cash Limit
                    {
                        clearScreen();
                        cout << "===== Set ATM Cash Limit =====" << endl;
                        cout << "Current limit: $" << fixed << setprecision(2) << ATM_CASH_LIMIT << endl;

                        double newLimit;
                        cout << "Enter new ATM cash limit: $";
                        cin >> newLimit;

                        if (newLimit >= getTotalATMBalance())
                        {
                            ATM_CASH_LIMIT = newLimit;
                            cout << "ATM cash limit updated successfully!" << endl;
                        }
                        else
                        {
                            cout << "New limit cannot be less than total user balances." << endl;
                        }
                        break;
                    }

                    case 5: // View Pending Loans
                    {
                        clearScreen();
                        cout << "===== Pending Loan Applications =====" << endl;
                        displayPendingLoans();
                        break;
                    }

                    case 6: // Approve Loan
                    {
                        clearScreen();
                        cout << "===== Approve Loan =====" << endl;

                        // First display pending loans
                        displayPendingLoans();

                        int loanId;
                        cout << "\nEnter loan ID to approve: ";
                        cin >> loanId;

                        if (approveLoan(loanId))
                        {
                            cout << "Loan approved successfully!" << endl;
                        }
                        break;
                    }

                    case 7: // Set Max Loan Limit
                    {
                        clearScreen();
                        cout << "===== Set Max Loan Limit =====" << endl;
                        cout << "Current maximum loan limit: $" << fixed << setprecision(2) << MAX_LOAN_LIMIT << endl;

                        double newLimit;
                        cout << "Enter new maximum loan limit: $";
                        cin >> newLimit;

                        if (newLimit >= MIN_LOAN_AMOUNT)
                        {
                            MAX_LOAN_LIMIT = newLimit;
                            cout << "Maximum loan limit updated successfully!" << endl;
                        }
                        else
                        {
                            cout << "New limit cannot be less than minimum loan amount." << endl;
                        }
                        break;
                    }

                    case 8: // Logout
                        adminLoggedIn = false;
                        cout << "Logging out of admin account..." << endl;
                        break;

                    default:
                        cout << "Invalid choice. Please try again." << endl;
                    }

                    if (adminLoggedIn)
                    {
                        cout << "Press Enter to continue...";
                        cin.get();
                    }
                }
            }
            else
            {
                cout << "Invalid admin PIN." << endl;
            }

            cout << "Press Enter to continue...";
            cin.get();
            break;
        }

        case 4: // Exit
            exitProgram = true;
            cout << "Thank you for using our ATM. Goodbye!" << endl;
            break;

        default:
            cout << "Invalid choice. Please try again." << endl;
            cout << "Press Enter to continue...";
            cin.get();
        }
    }
}

// Main function
int main()
{
    runATM();
    return 0;
}