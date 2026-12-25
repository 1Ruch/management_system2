#include <algorithm>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

using namespace std;

struct Room {
    int id{};
    string type;
    double rate{};
    int capacity{};
};

struct Guest {
    int id{};
    string name, phone, email, address;
};

struct Booking {
    int id{}, guestId{}, roomId{};
    string checkIn, checkOut, status; // BOOKED, CHECKED_IN, CHECKED_OUT, CANCELLED
};

struct FoodOrder {
    int id{}, bookingId{}, quantity{};
    string item;
    double unitPrice{};
};

struct Payment {
    int id{}, bookingId{};
    double amount{};
    string method;
};

class HotelManagementSystem {
    vector<Room> rooms;
    vector<Guest> guests;
    vector<Booking> bookings;
    vector<FoodOrder> foodOrders;
    vector<Payment> payments;

    int nextGuestId = 1, nextBookingId = 1;
    int nextOrderId = 1, nextPaymentId = 1;
    const double GST_RATE = 0.05;
    const string DATA_FILE = "data/hotel_data.txt";

    static string readLine(const string& prompt) {
        cout << prompt;
        string value;
        getline(cin, value);
        return value;
    }

    static int readInt(const string& prompt, int minimum = numeric_limits<int>::min()) {
        while (true) {
            cout << prompt;
            int value;
            if (cin >> value && value >= minimum) {
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                return value;
            }
            cout << "Invalid number. Please try again.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }

    static double readDouble(const string& prompt, double minimum = 0.0) {
        while (true) {
            cout << prompt;
            double value;
            if (cin >> value && value >= minimum) {
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                return value;
            }
            cout << "Invalid amount. Please try again.\n";
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        }
    }

    static bool validDate(const string& s) {
        if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
        for (int i = 0; i < 10; ++i) {
            if (i == 4 || i == 7) continue;
            if (!isdigit(static_cast<unsigned char>(s[i]))) return false;
        }
        int y = stoi(s.substr(0, 4)), m = stoi(s.substr(5, 2)), d = stoi(s.substr(8, 2));
        if (y < 2000 || m < 1 || m > 12) return false;
        const int monthDays[] = {31,28,31,30,31,30,31,31,30,31,30,31};
        int maxDay = monthDays[m - 1];
        bool leap = (y % 400 == 0) || (y % 4 == 0 && y % 100 != 0);
        if (m == 2 && leap) maxDay = 29;
        return d >= 1 && d <= maxDay;
    }

    static int dateSerial(const string& s) {
        tm t{};
        t.tm_year = stoi(s.substr(0, 4)) - 1900;
        t.tm_mon = stoi(s.substr(5, 2)) - 1;
        t.tm_mday = stoi(s.substr(8, 2));
        t.tm_isdst = -1;
        return static_cast<int>(mktime(&t) / 86400);
    }

    static int nightsBetween(const string& in, const string& out) {
        return dateSerial(out) - dateSerial(in);
    }

    Room* roomById(int id) {
        for (auto& r : rooms) if (r.id == id) return &r;
        return nullptr;
    }
    Guest* guestById(int id) {
        for (auto& g : guests) if (g.id == id) return &g;
        return nullptr;
    }
    Booking* bookingById(int id) {
        for (auto& b : bookings) if (b.id == id) return &b;
        return nullptr;
    }

    bool roomAvailable(int roomId, const string& in, const string& out) const {
        for (const auto& b : bookings) {
            if (b.roomId == roomId && b.status != "CANCELLED" && b.status != "CHECKED_OUT") {
                // Checkout date is exclusive: a guest may check in on that date.
                if (in < b.checkOut && b.checkIn < out) return false;
            }
        }
        return true;
    }

    double foodTotal(int bookingId) const {
        double total = 0;
        for (const auto& o : foodOrders)
            if (o.bookingId == bookingId) total += o.quantity * o.unitPrice;
        return total;
    }

    double paidTotal(int bookingId) const {
        double total = 0;
        for (const auto& p : payments)
            if (p.bookingId == bookingId) total += p.amount;
        return total;
    }

    double roomCharge(const Booking& b) {
        Room* r = roomById(b.roomId);
        return r ? nightsBetween(b.checkIn, b.checkOut) * r->rate : 0.0;
    }

    void seedRooms() {
        if (!rooms.empty()) return;
        for (int i = 101; i <= 105; ++i) rooms.push_back({i, "Standard", 1500, 2});
        for (int i = 201; i <= 205; ++i) rooms.push_back({i, "Deluxe", 2500, 3});
        for (int i = 301; i <= 303; ++i) rooms.push_back({i, "Suite", 4500, 4});
    }

    void save() const {
        ofstream out(DATA_FILE);
        if (!out) {
            cerr << "Warning: Could not save data to " << DATA_FILE << ".\n";
            return;
        }
        out << rooms.size() << '\n';
        for (const auto& r : rooms)
            out << r.id << ' ' << quoted(r.type) << ' ' << r.rate << ' ' << r.capacity << '\n';
        out << guests.size() << '\n';
        for (const auto& g : guests)
            out << g.id << ' ' << quoted(g.name) << ' ' << quoted(g.phone) << ' '
                << quoted(g.email) << ' ' << quoted(g.address) << '\n';
        out << bookings.size() << '\n';
        for (const auto& b : bookings)
            out << b.id << ' ' << b.guestId << ' ' << b.roomId << ' '
                << quoted(b.checkIn) << ' ' << quoted(b.checkOut) << ' ' << quoted(b.status) << '\n';
        out << foodOrders.size() << '\n';
        for (const auto& o : foodOrders)
            out << o.id << ' ' << o.bookingId << ' ' << quoted(o.item) << ' '
                << o.quantity << ' ' << o.unitPrice << '\n';
        out << payments.size() << '\n';
        for (const auto& p : payments)
            out << p.id << ' ' << p.bookingId << ' ' << p.amount << ' ' << quoted(p.method) << '\n';
        out << nextGuestId << ' ' << nextBookingId << ' ' << nextOrderId << ' ' << nextPaymentId << '\n';
    }

    void load() {
        ifstream in(DATA_FILE);
        if (!in) { seedRooms(); save(); return; }
        size_t n = 0;
        if (!(in >> n)) { seedRooms(); return; }
        for (size_t i = 0; i < n; ++i) {
            Room r; in >> r.id >> quoted(r.type) >> r.rate >> r.capacity; rooms.push_back(r);
        }
        in >> n;
        for (size_t i = 0; i < n; ++i) {
            Guest g; in >> g.id >> quoted(g.name) >> quoted(g.phone)
                >> quoted(g.email) >> quoted(g.address); guests.push_back(g);
        }
        in >> n;
        for (size_t i = 0; i < n; ++i) {
            Booking b; in >> b.id >> b.guestId >> b.roomId >> quoted(b.checkIn)
                >> quoted(b.checkOut) >> quoted(b.status); bookings.push_back(b);
        }
        in >> n;
        for (size_t i = 0; i < n; ++i) {
            FoodOrder o; in >> o.id >> o.bookingId >> quoted(o.item) >> o.quantity >> o.unitPrice;
            foodOrders.push_back(o);
        }
        in >> n;
        for (size_t i = 0; i < n; ++i) {
            Payment p; in >> p.id >> p.bookingId >> p.amount >> quoted(p.method);
            payments.push_back(p);
        }
        in >> nextGuestId >> nextBookingId >> nextOrderId >> nextPaymentId;
        if (!in) cerr << "Warning: Data file may be incomplete. Check data/hotel_data.txt.\n";
        seedRooms();
    }

    void showRooms() const {
        cout << "\nROOM INVENTORY\n" << left << setw(12) << "Room ID"
             << setw(16) << "Type" << setw(14) << "Rate/night" << "Capacity\n";
        cout << string(55, '-') << '\n';
        for (const auto& r : rooms)
            cout << left << setw(12) << r.id << setw(16) << r.type
                 << setw(14) << fixed << setprecision(2) << r.rate << r.capacity << '\n';
    }

    void addRoom() {
        int id = readInt("Room number: ", 1);
        if (roomById(id)) { cout << "That room number already exists.\n"; return; }
        string type = readLine("Room type: ");
        double rate = readDouble("Rate per night (INR): ", 0.01);
        int capacity = readInt("Maximum guests: ", 1);
        if (type.empty()) { cout << "Room type cannot be empty.\n"; return; }
        rooms.push_back({id, type, rate, capacity});
        save();
        cout << "Room added successfully.\n";
    }

    void updateRoom() {
        int id = readInt("Room number to update: ", 1);
        Room* r = roomById(id);
        if (!r) { cout << "Room not found.\n"; return; }
        string type = readLine("New room type: ");
        double rate = readDouble("New rate per night: ", 0.01);
        int capacity = readInt("New capacity: ", 1);
        if (type.empty()) { cout << "Room type cannot be empty.\n"; return; }
        r->type = type; r->rate = rate; r->capacity = capacity;
        save();
        cout << "Room updated.\n";
    }

    void deleteRoom() {
        int id = readInt("Room number to delete: ", 1);
        for (const auto& b : bookings) {
            if (b.roomId == id && (b.status == "BOOKED" || b.status == "CHECKED_IN")) {
                cout << "Cannot delete a room with an active booking.\n"; return;
            }
        }
        auto it = remove_if(rooms.begin(), rooms.end(), [id](const Room& r) { return r.id == id; });
        if (it == rooms.end()) { cout << "Room not found.\n"; return; }
        rooms.erase(it, rooms.end());
        save();
        cout << "Room deleted.\n";
    }

    void registerGuest() {
        Guest g;
        g.id = nextGuestId++;
        g.name = readLine("Full name: ");
        g.phone = readLine("Phone: ");
        g.email = readLine("Email: ");
        g.address = readLine("Address: ");
        if (g.name.empty() || g.phone.empty()) {
            --nextGuestId; cout << "Name and phone are required.\n"; return;
        }
        guests.push_back(g);
        save();
        cout << "Guest registered. Guest ID: " << g.id << '\n';
    }

    void listGuests() const {
        cout << "\nGUEST REGISTER\n";
        cout << left << setw(8) << "ID" << setw(25) << "Name"
             << setw(18) << "Phone" << setw(28) << "Email" << "Address\n";
        cout << string(95, '-') << '\n';
        for (const auto& g : guests)
            cout << left << setw(8) << g.id << setw(25) << g.name
                 << setw(18) << g.phone << setw(28) << g.email << g.address << '\n';
        if (guests.empty()) cout << "No guests registered.\n";
    }

    void searchGuest() const {
        string key = readLine("Enter guest name or phone to search: ");
        bool found = false;
        for (const auto& g : guests) {
            if (g.name.find(key) != string::npos || g.phone.find(key) != string::npos) {
                cout << "ID: " << g.id << "\nName: " << g.name << "\nPhone: " << g.phone
                     << "\nEmail: " << g.email << "\nAddress: " << g.address << "\n\n";
                found = true;
            }
        }
        if (!found) cout << "No matching guest found.\n";
    }

    void createBooking() {
        if (guests.empty()) { cout << "Register a guest first.\n"; return; }
        showRooms();
        int guestId = readInt("Guest ID: ", 1);
        if (!guestById(guestId)) { cout << "Guest not found.\n"; return; }
        int roomId = readInt("Room number: ", 1);
        Room* room = roomById(roomId);
        if (!room) { cout << "Room not found.\n"; return; }

        string inDate = readLine("Check-in date (YYYY-MM-DD): ");
        string outDate = readLine("Check-out date (YYYY-MM-DD): ");
        if (!validDate(inDate) || !validDate(outDate) || nightsBetween(inDate, outDate) <= 0) {
            cout << "Invalid dates. Check-out must be after check-in.\n"; return;
        }
        if (!roomAvailable(roomId, inDate, outDate)) {
            cout << "Room is not available for those dates.\n"; return;
        }

        Booking b{nextBookingId++, guestId, roomId, inDate, outDate, "BOOKED"};
        bookings.push_back(b);
        save();
        cout << "Booking created. Booking ID: " << b.id
             << "\nEstimated room charge: INR " << roomCharge(b) << '\n';
    }

    void listBookings() const {
        cout << "\nBOOKING REGISTER\n";
        cout << left << setw(9) << "Book ID" << setw(9) << "Guest"
             << setw(9) << "Room" << setw(13) << "Check-in"
             << setw(13) << "Check-out" << "Status\n";
        cout << string(68, '-') << '\n';
        for (const auto& b : bookings)
            cout << left << setw(9) << b.id << setw(9) << b.guestId
                 << setw(9) << b.roomId << setw(13) << b.checkIn
                 << setw(13) << b.checkOut << b.status << '\n';
        if (bookings.empty()) cout << "No bookings found.\n";
    }

    void updateBookingStatus(const string& target) {
        int id = readInt("Booking ID: ", 1);
        Booking* b = bookingById(id);
        if (!b) { cout << "Booking not found.\n"; return; }
        if (target == "CHECKED_IN" && b->status != "BOOKED") {
            cout << "Only booked reservations can be checked in.\n"; return;
        }
        if (target == "CHECKED_OUT" && b->status != "CHECKED_IN") {
            cout << "Only checked-in guests can check out.\n"; return;
        }
        if (target == "CANCELLED" && b->status != "BOOKED") {
            cout << "Only a booked reservation can be cancelled.\n"; return;
        }
        b->status = target;
        save();
        cout << "Booking status updated to " << target << ".\n";
    }

    void addFoodOrder() {
        int bookingId = readInt("Booking ID: ", 1);
        Booking* b = bookingById(bookingId);
        if (!b || (b->status != "BOOKED" && b->status != "CHECKED_IN")) {
            cout << "Active booking not found.\n"; return;
        }
        cout << "\nRESTAURANT MENU\n"
             << "1. Breakfast      INR 150\n"
             << "2. Lunch          INR 250\n"
             << "3. Dinner         INR 300\n"
             << "4. Tea/Coffee     INR  60\n"
             << "5. Sandwich       INR 120\n"
             << "6. Custom item\n";
        int choice = readInt("Select item: ", 1);
        string item;
        double price = 0;
        switch (choice) {
            case 1: item = "Breakfast"; price = 150; break;
            case 2: item = "Lunch"; price = 250; break;
            case 3: item = "Dinner"; price = 300; break;
            case 4: item = "Tea/Coffee"; price = 60; break;
            case 5: item = "Sandwich"; price = 120; break;
            case 6:
                item = readLine("Item name: ");
                price = readDouble("Unit price: ", 0.01);
                if (item.empty()) { cout << "Item name required.\n"; return; }
                break;
            default: cout << "Invalid menu choice.\n"; return;
        }
        int qty = readInt("Quantity: ", 1);
        foodOrders.push_back({nextOrderId++, bookingId, qty, item, price});
        save();
        cout << "Food order added. Total: INR " << qty * price << '\n';
    }

    void printInvoice() {
        int id = readInt("Booking ID for invoice: ", 1);
        Booking* b = bookingById(id);
        if (!b) { cout << "Booking not found.\n"; return; }
        Guest* g = guestById(b->guestId);
        Room* r = roomById(b->roomId);
        double room = roomCharge(*b);
        double food = foodTotal(id);
        double subtotal = room + food;
        double tax = subtotal * GST_RATE;
        double total = subtotal + tax;
        double paid = paidTotal(id);

        cout << "\n============================================\n"
             << "             HOTEL INVOICE\n"
             << "============================================\n";
        cout << "Invoice / Booking ID : " << b->id << '\n';
        cout << "Guest                : " << (g ? g->name : "Unknown") << '\n';
        cout << "Room                 : " << b->roomId
             << (r ? " (" + r->type + ")" : "") << '\n';
        cout << "Stay                 : " << b->checkIn << " to " << b->checkOut
             << " (" << nightsBetween(b->checkIn, b->checkOut) << " nights)\n";
        cout << "--------------------------------------------\n";
        cout << left << setw(28) << "Room charges" << "INR " << fixed << setprecision(2) << room << '\n';
        for (const auto& o : foodOrders) {
            if (o.bookingId == id)
                cout << left << setw(28) << (o.item + " x" + to_string(o.quantity))
                     << "INR " << o.quantity * o.unitPrice << '\n';
        }
        cout << "--------------------------------------------\n";
        cout << left << setw(28) << "Subtotal" << "INR " << subtotal << '\n';
        cout << left << setw(28) << "GST (5%)" << "INR " << tax << '\n';
        cout << left << setw(28) << "Grand total" << "INR " << total << '\n';
        cout << left << setw(28) << "Amount paid" << "INR " << paid << '\n';
        cout << left << setw(28) << "Balance due" << "INR " << max(0.0, total - paid) << '\n';
        cout << "============================================\n";
    }

    void recordPayment() {
        int id = readInt("Booking ID: ", 1);
        Booking* b = bookingById(id);
        if (!b) { cout << "Booking not found.\n"; return; }
        double subtotal = roomCharge(*b) + foodTotal(id);
        double total = subtotal * (1.0 + GST_RATE);
        double balance = total - paidTotal(id);
        if (balance <= 0.005) { cout << "This booking is already fully paid.\n"; return; }
        cout << "Outstanding balance: INR " << fixed << setprecision(2) << balance << '\n';
        double amount = readDouble("Payment amount: ", 0.01);
        if (amount > balance + 0.005) { cout << "Payment cannot exceed balance due.\n"; return; }
        cout << "1. Cash\n2. UPI\n3. Card\n4. Bank transfer\n";
        int methodChoice = readInt("Payment method: ", 1);
        string method;
        switch (methodChoice) {
            case 1: method = "Cash"; break;
            case 2: method = "UPI"; break;
            case 3: method = "Card"; break;
            case 4: method = "Bank transfer"; break;
            default: cout << "Invalid payment method.\n"; return;
        }
        payments.push_back({nextPaymentId++, id, amount, method});
        save();
        cout << "Payment recorded successfully.\n";
    }

    void revenueReport() const {
        double revenue = 0;
        for (const auto& p : payments) revenue += p.amount;
        int active = 0, checkedIn = 0, checkedOut = 0, cancelled = 0;
        for (const auto& b : bookings) {
            if (b.status == "BOOKED") ++active;
            else if (b.status == "CHECKED_IN") ++checkedIn;
            else if (b.status == "CHECKED_OUT") ++checkedOut;
            else if (b.status == "CANCELLED") ++cancelled;
        }
        cout << "\n========== HOTEL SUMMARY REPORT ==========\n"
             << "Total rooms       : " << rooms.size() << '\n'
             << "Registered guests : " << guests.size() << '\n'
             << "Total bookings    : " << bookings.size() << '\n'
             << "Booked            : " << active << '\n'
             << "Checked in        : " << checkedIn << '\n'
             << "Checked out       : " << checkedOut << '\n'
             << "Cancelled         : " << cancelled << '\n'
             << "Food orders       : " << foodOrders.size() << '\n'
             << "Payments received : INR " << fixed << setprecision(2) << revenue << '\n';
    }

    void roomMenu() {
        while (true) {
            cout << "\n--- ROOM MANAGEMENT ---\n"
                 << "1. View rooms\n2. Add room\n3. Update room\n4. Delete room\n0. Back\n";
            int c = readInt("Choice: ");
            if (c == 0) return;
            if (c == 1) showRooms();
            else if (c == 2) addRoom();
            else if (c == 3) updateRoom();
            else if (c == 4) deleteRoom();
            else cout << "Invalid choice.\n";
        }
    }

    void guestMenu() {
        while (true) {
            cout << "\n--- GUEST MANAGEMENT ---\n"
                 << "1. Register guest\n2. View guests\n3. Search guest\n0. Back\n";
            int c = readInt("Choice: ");
            if (c == 0) return;
            if (c == 1) registerGuest();
            else if (c == 2) listGuests();
            else if (c == 3) searchGuest();
            else cout << "Invalid choice.\n";
        }
    }

    void bookingMenu() {
        while (true) {
            cout << "\n--- BOOKING MANAGEMENT ---\n"
                 << "1. Create booking\n2. View bookings\n3. Check in\n"
                 << "4. Check out\n5. Cancel booking\n0. Back\n";
            int c = readInt("Choice: ");
            if (c == 0) return;
            if (c == 1) createBooking();
            else if (c == 2) listBookings();
            else if (c == 3) updateBookingStatus("CHECKED_IN");
            else if (c == 4) updateBookingStatus("CHECKED_OUT");
            else if (c == 5) updateBookingStatus("CANCELLED");
            else cout << "Invalid choice.\n";
        }
    }

public:
    void run() {
        load();
        // Basic demonstration login. Change these credentials before submission.
        const string ADMIN_USER = "admin";
        const string ADMIN_PASS = "admin123";

        cout << "============================================\n"
             << "          HOTEL MANAGEMENT SYSTEM\n"
             << "============================================\n";
        for (int attempt = 1; attempt <= 3; ++attempt) {
            string username = readLine("Admin username: ");
            string password = readLine("Admin password: ");
            if (username == ADMIN_USER && password == ADMIN_PASS) break;
            cout << "Incorrect credentials. Attempts left: " << 3 - attempt << '\n';
            if (attempt == 3) { cout << "Access denied.\n"; return; }
        }

        while (true) {
            cout << "\n============== MAIN MENU ==============\n"
                 << "1. Room management\n"
                 << "2. Guest management\n"
                 << "3. Booking management\n"
                 << "4. Restaurant / food orders\n"
                 << "5. Generate invoice\n"
                 << "6. Record payment\n"
                 << "7. Revenue and hotel report\n"
                 << "8. Save data\n"
                 << "0. Save and exit\n"
                 << "=======================================\n";
            int choice = readInt("Enter choice: ");
            switch (choice) {
                case 1: roomMenu(); break;
                case 2: guestMenu(); break;
                case 3: bookingMenu(); break;
                case 4: addFoodOrder(); break;
                case 5: printInvoice(); break;
                case 6: recordPayment(); break;
                case 7: revenueReport(); break;
                case 8: save(); cout << "Data saved.\n"; break;
                case 0: save(); cout << "Data saved. Thank you!\n"; return;
                default: cout << "Invalid choice. Try again.\n";
            }
        }
    }
};

int main() {
    HotelManagementSystem system;
    system.run();
    return 0;
}
