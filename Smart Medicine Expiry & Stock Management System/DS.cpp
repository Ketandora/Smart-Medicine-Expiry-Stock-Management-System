#include <iostream>
#include <string>
#include <vector>
#include <queue>
#include <memory>
#include <algorithm>
#include <ctime>
#include <iomanip>
#include <limits>
using namespace std;

// ------------------------ Medicine Structure ------------------------
struct Medicine {
    int id;
    string name;
    string category;
    int stock;
    double price;
    int expiryInt; // YYYYMMDD format

    Medicine(int i, string n, string c, int s, double p, int e)
        : id(i), name(n), category(c), stock(s), price(p), expiryInt(e) {}

    static string expiryIntToStr(int expiryInt) {
        int year = expiryInt / 10000;
        int month = (expiryInt / 100) % 100;
        int day = expiryInt % 100;
        char buf[11];
        sprintf(buf, "%04d-%02d-%02d", year, month, day);
        return string(buf);
    }

    void display() const {
        cout << left << setw(5) << id
             << setw(20) << name
             << setw(15) << category
             << setw(10) << stock
             << setw(10) << price
             << setw(12) << Medicine::expiryIntToStr(expiryInt)
             << endl;
    }
};

// ------------------------ Hash Table (for ID search) ------------------------
class HashTable {
    static const int SIZE = 20;
    vector<shared_ptr<Medicine>> table[SIZE];

    int hashFunc(int id) const { return id % SIZE; }

public:
    void insert(shared_ptr<Medicine> med) {
        int index = hashFunc(med->id);
        table[index].push_back(med);
    }

    shared_ptr<Medicine> search(int id) {
        int index = hashFunc(id);
        for (auto &m : table[index])
            if (m->id == id) return m;
        return nullptr;
    }

    void remove(int id) {
        int index = hashFunc(id);
        auto &bucket = table[index];
        bucket.erase(remove_if(bucket.begin(), bucket.end(),
                               [&](auto &m) { return m->id == id; }),
                     bucket.end());
    }
};

// ------------------------ Binary Search Tree (for name/category) ------------------------
struct BSTNode {
    shared_ptr<Medicine> data;
    BSTNode *left, *right;
    BSTNode(shared_ptr<Medicine> med) : data(med), left(nullptr), right(nullptr) {}
};

class BST {
    BSTNode *root = nullptr;

    BSTNode* insertRec(BSTNode *node, shared_ptr<Medicine> med) {
        if (!node) return new BSTNode(med);
        if (med->name < node->data->name)
            node->left = insertRec(node->left, med);
        else
            node->right = insertRec(node->right, med);
        return node;
    }

    void inorderRec(BSTNode *node) const {
        if (!node) return;
        inorderRec(node->left);
        node->data->display();
        inorderRec(node->right);
    }

    shared_ptr<Medicine> searchRec(BSTNode *node, const string &name) const {
        if (!node) return nullptr;
        if (name == node->data->name) return node->data;
        if (name < node->data->name) return searchRec(node->left, name);
        return searchRec(node->right, name);
    }

public:
    void insert(shared_ptr<Medicine> med) { root = insertRec(root, med); }
    void inorder() const { inorderRec(root); }
    shared_ptr<Medicine> search(const string &name) const { return searchRec(root, name); }
};

// ------------------------ Priority Queue (for alerts) ------------------------
struct Alert {
    string message;
    int priority; // lower = higher priority
    bool operator<(const Alert &other) const { return priority > other.priority; }
};

// ------------------------ Main System Class ------------------------
class SmartMedicineSystem {
    vector<shared_ptr<Medicine>> medicineList;
    HashTable hashTable;
    BST bst;
    priority_queue<Alert> alerts;
    int nextId = 1;

public:
    // Add new medicine
    void addMedicine() {
        string name, category;
        int stock, expiry;
        double price;

        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Enter Medicine Name: ";
        getline(cin, name);
        cout << "Enter Category: ";
        getline(cin, category);
        cout << "Enter Stock: ";
        cin >> stock;
        cout << "Enter Price: ";
        cin >> price;
        cout << "Enter Expiry Date (YYYYMMDD): ";
        cin >> expiry;

        auto med = make_shared<Medicine>(nextId++, name, category, stock, price, expiry);
        medicineList.push_back(med);
        hashTable.insert(med);
        bst.insert(med);
        cout << "Medicine Added Successfully!\n";
    }

    // Update existing medicine
    void updateMedicine() {
        int id;
        cout << "Enter Medicine ID to Update: ";
        cin >> id;
        auto med = hashTable.search(id);
        if (!med) {
            cout << "Medicine Not Found!\n";
            return;
        }

        cout << "1. Update Stock\n2. Update Expiry\nChoice: ";
        int ch;
        cin >> ch;

        if (ch == 1) {
            cout << "Enter New Stock: ";
            cin >> med->stock;
        } else if (ch == 2) {
            cout << "Enter New Expiry (YYYYMMDD): ";
            cin >> med->expiryInt;
        }
        cout << "Updated Successfully!\n";
    }

    // Remove medicine
    void removeMedicine() {
        int id;
        cout << "Enter Medicine ID to Remove: ";
        cin >> id;
        hashTable.remove(id);
        medicineList.erase(remove_if(medicineList.begin(), medicineList.end(),
                                     [&](auto &m) { return m->id == id; }),
                           medicineList.end());
        cout << "Medicine Removed!\n";
    }

    // Search by ID or Name
    void searchMedicine() {
        cout << "1. Search by ID\n2. Search by Name\nChoice: ";
        int ch;
        cin >> ch;
        if (ch == 1) {
            int id;
            cout << "Enter ID: ";
            cin >> id;
            auto med = hashTable.search(id);
            if (med)
                med->display();
            else
                cout << "Not Found!\n";
        } else {
            string name;
            cin.ignore();
            cout << "Enter Name: ";
            getline(cin, name);
            auto med = bst.search(name);
            if (med)
                med->display();
            else
                cout << "Not Found!\n";
        }
    }

    // Display medicines
    void displayMedicines(bool sorted = false) {
        cout << left << setw(5) << "ID"
             << setw(20) << "Name"
             << setw(15) << "Category"
             << setw(10) << "Stock"
             << setw(10) << "Price"
             << setw(12) << "Expiry" << endl;
        cout << string(72, '-') << endl;
        if (sorted)
            bst.inorder();
        else
            for (auto &m : medicineList) m->display();
    }

    // Generate alerts
    void generateAlerts() {
        int today = getCurrentDateInt();
        while (!alerts.empty()) alerts.pop();

        for (auto &m : medicineList) {
            if (m->expiryInt - today < 100)
                alerts.push({"Expiry Soon: " + m->name, 1});
            if (m->stock < 5)
                alerts.push({"Low Stock: " + m->name, 2});
        }

        if (alerts.empty()) cout << "No Alerts!\n";
        else {
            cout << "Alerts:\n";
            while (!alerts.empty()) {
                cout << "- " << alerts.top().message << endl;
                alerts.pop();
            }
        }
    }

    // Generate report
    void generateReport() {
        double totalValue = 0;
        int expiredCount = 0;
        int today = getCurrentDateInt();

        for (auto &m : medicineList) {
            totalValue += m->price * m->stock;
            if (m->expiryInt < today) expiredCount++;
        }

        cout << "Total Stock Value: Rs. " << totalValue << endl;
        cout << "Expired Medicines: " << expiredCount << endl;
        cout << "Total Items: " << medicineList.size() << endl;
    }

    // Load sample data for testing
    void loadSampleData() {
        vector<tuple<string, string, int, double, int>> data = {
            {"Paracetamol", "Tablet", 20, 25.5, 20251201},
            {"Amoxicillin", "Capsule", 10, 50.0, 20241130},
            {"Cough Syrup", "Liquid", 5, 80.0, 20251120}
        };
        for (auto &d : data) {
            auto med = make_shared<Medicine>(nextId++, get<0>(d), get<1>(d), get<2>(d), get<3>(d), get<4>(d));
            medicineList.push_back(med);
            hashTable.insert(med);
            bst.insert(med);
        }
        cout << "Sample Data Loaded!\n";
    }

    static int getCurrentDateInt() {
        time_t t = time(nullptr);
        tm *now = localtime(&t);
        return (now->tm_year + 1900) * 10000 + (now->tm_mon + 1) * 100 + now->tm_mday;
    }

    // ------------------------ Main Menu ------------------------
    void mainMenu() {
        int choice;
        do {
            cout << "\n------ Smart Medicine Expiry & Stock Management ------\n";
            cout << "1. Add Medicine\n2. Update Medicine\n3. Remove Medicine\n4. Search by ID\n5. Search by Name\n";
            cout << "6. Display All\n7. Display Sorted (by Name)\n8. Alerts (near expiry / low stock)\n9. Report\n10. Load Sample Data\n0. Exit\n";
            cout << "Enter your choice: ";
            cin >> choice;

            switch (choice) {
                case 1: addMedicine(); break;
                case 2: updateMedicine(); break;
                case 3: removeMedicine(); break;
                case 4:
                case 5: searchMedicine(); break;
                case 6: displayMedicines(); break;
                case 7: displayMedicines(true); break;
                case 8: generateAlerts(); break;
                case 9: generateReport(); break;
                case 10: loadSampleData(); break;
                case 0: cout << "Exiting...\n"; break;
                default: cout << "Invalid Choice!\n";
            }
        } while (choice != 0);
    }
};

// ------------------------ Main Function ------------------------
int main() {
    SmartMedicineSystem system;
    system.mainMenu();
    return 0;
}
