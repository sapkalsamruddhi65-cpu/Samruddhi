/* =========================================================
   main.cpp  —  C++ UI/menu layer for Hybrid Inventory Manager
   =========================================================

   Architecture
   ─────────────
   • inventory.c / inventory.h   → C data layer (binary I/O)
   • main.cpp                    → C++ UI layer (classes, STL)

   Compile (GCC/G++ example):
       g++ -std=c++17 -Wall -Wextra -o inventory_manager main.cpp inventory.c
   ========================================================= */

#include "inventory.h"          // C struct + extern "C" prototypes

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <algorithm>
#include <limits>
#include <sstream>
#include <cctype>

/* ── ANSI colour helpers ─────────────────────────────────── */
#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define CYAN    "\033[36m"
#define MAGENTA "\033[35m"
#define WHITE   "\033[97m"

/* ================================================================
   InventoryManager — C++ class wrapping the C data layer
   ================================================================ */
class InventoryManager {
public:
    /* Load from disk on construction */
    InventoryManager() { reload(); }

    /* ── CRUD ─────────────────────────────────────────────── */

    void addItem()
    {
        Item item{};
        item.id = c_next_id();

        std::cout << CYAN << "\n  ── Add New Item ──\n" << RESET;
        item.name[0] = '\0';
        while (item.name[0] == '\0') {
            std::cout << "  Name     : ";
            readString(item.name, MAX_NAME_LEN);
        }

        item.category[0] = '\0';
        while (item.category[0] == '\0') {
            std::cout << "  Category : ";
            readString(item.category, MAX_CAT_LEN);
        }

        item.quantity = promptInt("  Quantity : ", 0);
        item.price    = promptDouble("  Price    : $", 0.0);

        if (c_add_item(&item) == 0) {
            items_.push_back(item);
            std::cout << GREEN << "  ✔ Item #" << item.id << " added.\n" << RESET;
        } else {
            std::cout << RED << "  ✘ Failed to save item.\n" << RESET;
        }
    }

    void listItems(const std::vector<Item> &src, const std::string &title) const
    {
        std::cout << "\n" << BOLD << CYAN << "  " << title << RESET << "\n";
        if (src.empty()) {
            std::cout << "  (no items)\n";
            return;
        }
        printHeader();
        for (const auto &it : src) printRow(it);
        printSeparator();
        std::cout << "  Total: " << src.size() << " item(s)\n";
    }

    void viewAll()      { listItems(items_, "All Inventory Items"); }

    void searchItems()
    {
        std::cout << CYAN << "\n  ── Search ──\n" << RESET;
        std::cout << "  Keyword: ";
        std::string kw;
        std::getline(std::cin, kw);
        toLower(kw);

        std::vector<Item> found;
        for (const auto &it : items_) {
            std::string n = it.name, c = it.category;
            toLower(n); toLower(c);
            if (n.find(kw) != std::string::npos ||
                c.find(kw) != std::string::npos)
                found.push_back(it);
        }
        listItems(found, "Search Results for \"" + kw + "\"");
    }

    void updateItem()
    {
        if (items_.empty()) { std::cout << "  No items to update.\n"; return; }
        viewAll();

        int id = promptInt("\n  Enter ID to update: ", 1);
        int idx = findIndex(id);
        if (idx == -1) { std::cout << RED << "  ✘ ID not found.\n" << RESET; return; }

        Item &it = items_[(size_t)idx];
        std::cout << CYAN << "\n  Updating #" << id << " (leave blank to keep current)\n" << RESET;

        char buf[MAX_NAME_LEN];

        std::cout << "  Name [" << it.name << "]: ";
        readString(buf, MAX_NAME_LEN);
        if (buf[0] != '\0') std::strncpy(it.name, buf, MAX_NAME_LEN);

        std::cout << "  Category [" << it.category << "]: ";
        readString(buf, MAX_CAT_LEN);
        if (buf[0] != '\0') std::strncpy(it.category, buf, MAX_CAT_LEN);

        std::cout << "  Quantity [" << it.quantity << "]: ";
        std::string tmp; std::getline(std::cin, tmp);
        if (!tmp.empty()) it.quantity = std::stoi(tmp);

        std::cout << "  Price [$" << it.price << "]: ";
        std::getline(std::cin, tmp);
        if (!tmp.empty()) it.price = std::stod(tmp);

        if (c_update_item(idx, &it) == 0)
            std::cout << GREEN << "  ✔ Item updated.\n" << RESET;
        else
            std::cout << RED << "  ✘ Update failed.\n" << RESET;
    }

    void deleteItem()
    {
        if (items_.empty()) { std::cout << "  No items to delete.\n"; return; }
        viewAll();

        int id = promptInt("\n  Enter ID to delete: ", 1);
        int idx = findIndex(id);
        if (idx == -1) { std::cout << RED << "  ✘ ID not found.\n" << RESET; return; }

        std::cout << "  Delete \"" << items_[(size_t)idx].name << "\"? (y/N): ";
        std::string confirm; std::getline(std::cin, confirm);
        if (confirm != "y" && confirm != "Y") {
            std::cout << "  Cancelled.\n";
            return;
        }

        if (c_delete_item(idx) == 0) {
            items_.erase(items_.begin() + idx);
            std::cout << GREEN << "  ✔ Item deleted.\n" << RESET;
        } else {
            std::cout << RED << "  ✘ Delete failed.\n" << RESET;
        }
    }

    /* ── Sort ─────────────────────────────────────────────── */

    void sortMenu()
    {
        std::cout << CYAN << "\n  Sort by:\n" << RESET;
        std::cout << "   1. Name (A→Z)\n"
                     "   2. Category (A→Z)\n"
                     "   3. Quantity (low→high)\n"
                     "   4. Price (low→high)\n"
                     "   5. ID\n"
                     "  Choice: ";
        int choice = promptInt("", 1);

        auto sorted = items_;   // copy — don't mutate persistent order

        switch (choice) {
            case 1: std::sort(sorted.begin(), sorted.end(),
                        [](const Item &a, const Item &b){
                            return std::string(a.name) < std::string(b.name); });
                    break;
            case 2: std::sort(sorted.begin(), sorted.end(),
                        [](const Item &a, const Item &b){
                            return std::string(a.category) < std::string(b.category); });
                    break;
            case 3: std::sort(sorted.begin(), sorted.end(),
                        [](const Item &a, const Item &b){ return a.quantity < b.quantity; });
                    break;
            case 4: std::sort(sorted.begin(), sorted.end(),
                        [](const Item &a, const Item &b){ return a.price < b.price; });
                    break;
            case 5: std::sort(sorted.begin(), sorted.end(),
                        [](const Item &a, const Item &b){ return a.id < b.id; });
                    break;
            default: std::cout << "  Invalid choice.\n"; return;
        }

        listItems(sorted, "Sorted Inventory");
    }

    /* ── Stats ────────────────────────────────────────────── */

    void showStats() const
    {
        if (items_.empty()) { std::cout << "  No items.\n"; return; }

        double total_val = 0.0;
        int    total_qty = 0;
        double max_price = -1.0;
        const Item *most_expensive = nullptr;

        for (const auto &it : items_) {
            total_val += it.price * it.quantity;
            total_qty += it.quantity;
            if (it.price > max_price) { max_price = it.price; most_expensive = &it; }
        }

        // Count per category using STL map simulation with vector
        std::vector<std::pair<std::string,int>> cats;
        for (const auto &it : items_) {
            auto f = std::find_if(cats.begin(), cats.end(),
                [&](const std::pair<std::string,int>&p){ return p.first == it.category; });
            if (f == cats.end()) cats.push_back({it.category, 1});
            else f->second++;
        }

        std::cout << CYAN << "\n  ── Inventory Statistics ──\n" << RESET;
        std::cout << "  Total SKUs      : " << items_.size() << "\n";
        std::cout << "  Total quantity  : " << total_qty << "\n";
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "  Total value     : $" << total_val << "\n";
        if (most_expensive)
            std::cout << "  Most expensive  : " << most_expensive->name
                      << " ($" << most_expensive->price << ")\n";
        std::cout << "  Categories      : " << cats.size() << "\n";
        for (const auto &c : cats)
            std::cout << "    • " << c.first << " (" << c.second << ")\n";
    }

    /* ── Low-stock alert ─────────────────────────────────── */
    void lowStockAlert()
    {
        int threshold = promptInt("  Low-stock threshold (quantity ≤): ", 0);
        std::vector<Item> low;
        for (const auto &it : items_)
            if (it.quantity <= threshold) low.push_back(it);
        listItems(low, "Low-Stock Items (qty ≤ " + std::to_string(threshold) + ")");
    }

private:
    std::vector<Item> items_;

    void reload()
    {
        Item *raw = nullptr;
        int   n   = c_load_items(&raw);
        items_.clear();
        if (n > 0) {
            items_.assign(raw, raw + n);
            free(raw);
        }
    }

    int findIndex(int id) const
    {
        for (int i = 0; i < (int)items_.size(); i++)
            if (items_[(size_t)i].id == id) return i;
        return -1;
    }

    /* ── Print helpers ───────────────────────────────────── */
    void printSeparator() const {
        std::cout << "  " << std::string(72, '-') << "\n";
    }
    void printHeader() const {
        printSeparator();
        std::cout << BOLD
            << std::left
            << "  " << std::setw(5)  << "ID"
            <<        std::setw(20) << "Name"
            <<        std::setw(16) << "Category"
            << std::right
            <<        std::setw(8)  << "Qty"
            <<        std::setw(12) << "Price"
            << "\n" << RESET;
        printSeparator();
    }
    void printRow(const Item &it) const {
        std::cout << std::fixed << std::setprecision(2)
            << "  " << std::left
            << std::setw(5)  << it.id
            << std::setw(20) << it.name
            << std::setw(16) << it.category
            << std::right
            << std::setw(8)  << it.quantity
            << std::setw(11) << "$" + std::to_string((int)it.price)
                                   + "." + (it.price - (int)it.price >= 0.1 ?
                                     std::to_string((int)((it.price - (int)it.price)*100)) :
                                     "0" + std::to_string((int)((it.price - (int)it.price)*100)))
            << "\n";
    }

    /* ── Input helpers ───────────────────────────────────── */
    void readString(char *buf, int maxLen) const {
        std::string s;
        std::getline(std::cin, s);
        // trim leading/trailing whitespace
        auto start = s.find_first_not_of(" \t");
        auto end   = s.find_last_not_of(" \t");
        s = (start == std::string::npos) ? "" : s.substr(start, end - start + 1);
        std::strncpy(buf, s.c_str(), (size_t)maxLen - 1);
        buf[maxLen - 1] = '\0';
    }

    int promptInt(const std::string &prompt, int minVal) const {
        int v;
        while (true) {
            if (!prompt.empty()) std::cout << prompt;
            std::string s; std::getline(std::cin, s);
            try {
                v = std::stoi(s);
                if (v >= minVal) break;
                std::cout << "  Please enter a value ≥ " << minVal << "\n";
            } catch (...) {
                std::cout << "  Invalid input.\n";
            }
        }
        return v;
    }

    double promptDouble(const std::string &prompt, double minVal) const {
        double v;
        while (true) {
            std::cout << prompt;
            std::string s; std::getline(std::cin, s);
            try {
                v = std::stod(s);
                if (v >= minVal) break;
                std::cout << "  Please enter a value ≥ " << minVal << "\n";
            } catch (...) {
                std::cout << "  Invalid input.\n";
            }
        }
        return v;
    }

    void toLower(std::string &s) const {
        for (auto &c : s) c = (char)std::tolower((unsigned char)c);
    }
};

/* ================================================================
   Menu
   ================================================================ */
static void printBanner()
{
    std::cout << BOLD << CYAN
        << "\n╔══════════════════════════════════════════╗\n"
           "║     Hybrid Inventory Manager  v1.0       ║\n"
           "║    [ C data layer + C++ UI layer ]       ║\n"
           "╚══════════════════════════════════════════╝\n"
        << RESET;
}

static void printMenu()
{
    std::cout << BOLD << "\n  Main Menu\n" << RESET;
    std::cout
        << "   1. View all items\n"
        << "   2. Add item\n"
        << "   3. Update item\n"
        << "   4. Delete item\n"
        << "   5. Search items\n"
        << "   6. Sort & view\n"
        << "   7. Statistics\n"
        << "   8. Low-stock alert\n"
        << "   0. Exit\n"
        << "  Choice: ";
}

int main()
{
    printBanner();
    InventoryManager mgr;

    while (true) {
        printMenu();
        std::string line;
        std::getline(std::cin, line);

        int choice = -1;
        try { choice = std::stoi(line); } catch (...) {}

        switch (choice) {
            case 1: mgr.viewAll();        break;
            case 2: mgr.addItem();        break;
            case 3: mgr.updateItem();     break;
            case 4: mgr.deleteItem();     break;
            case 5: mgr.searchItems();    break;
            case 6: mgr.sortMenu();       break;
            case 7: mgr.showStats();      break;
            case 8: mgr.lowStockAlert();  break;
            case 0:
                std::cout << GREEN << "\n  Goodbye!\n" << RESET;
                return 0;
            default:
                std::cout << YELLOW << "  Invalid choice.\n" << RESET;
        }
    }
}
