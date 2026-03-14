/*
 * ============================================================
 *   HOSPITAL ERP SYSTEM — C++ Console Application
 *   1st Year Engineering Project
 * ============================================================
 *
 *  MODULES:
 *    1. Patient Management   – Register, search, update, discharge
 *    2. Doctor Scheduling    – Add doctors, assign slots, view schedule
 *    3. Pharmacy             – Add medicines, dispense, stock check
 *    4. Billing              – Auto-generate bills from treatments
 *    5. Reports              – Summary dashboard
 *
 *  HOW TO COMPILE & RUN IN VS CODE:
 *    Terminal → New Terminal, then:
 *      g++ hospital_erp.cpp -o hospital_erp
 *      ./hospital_erp          (Linux/Mac)
 *      hospital_erp.exe        (Windows)
 *
 *  Requires: g++ (MinGW on Windows / GCC on Linux/Mac)
 * ============================================================
 */

#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include <algorithm>
#include <sstream>
#include <limits>

using namespace std;

// ─────────────────────────────────────────────
//  COLOUR CODES (work in most terminals / VSCode)
// ─────────────────────────────────────────────
#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define CYAN    "\033[36m"
#define MAGENTA "\033[35m"
#define BLUE    "\033[34m"

// ─────────────────────────────────────────────
//  UTILITY HELPERS
// ─────────────────────────────────────────────
void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pauseScreen() {
    cout << "\n" << YELLOW << "  Press ENTER to continue..." << RESET;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}

void printLine(const string& seg = "-", int repeat = 60) {
    for (int i = 0; i < repeat; i++) cout << seg;
    cout << "\n";
}

void printHeader(const string& title) {
    cout << "\n" << CYAN << BOLD;
    printLine("=");
    int pad = (60 - (int)title.size()) / 2;
    cout << string(pad, ' ') << title << "\n";
    printLine("=");
    cout << RESET;
}

int getIntInput(const string& prompt, int lo, int hi) {
    int val;
    while (true) {
        cout << YELLOW << prompt << RESET;
        if (cin >> val && val >= lo && val <= hi) {
            cin.ignore();
            return val;
        }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << RED << "  Invalid! Enter a number between " << lo << " and " << hi << ".\n" << RESET;
    }
}

// ─────────────────────────────────────────────
//  DATA STRUCTURES
// ─────────────────────────────────────────────

struct Medicine {
    int    id;
    string name;
    double pricePerUnit;
    int    stock;
};

struct BillItem {
    string description;
    double amount;
};

struct Patient {
    int    id;
    string name;
    int    age;
    string gender;
    string contact;
    string bloodGroup;
    string diagnosis;
    string assignedDoctor;
    bool   discharged;
    vector<BillItem> billItems;   // accumulates charges
    vector<string>   medicines;   // dispensed medicines
};

struct TimeSlot {
    string time;   // e.g. "09:00 AM"
    string status; // "Free" or patient name
};

struct Doctor {
    int    id;
    string name;
    string specialisation;
    string contact;
    vector<TimeSlot> schedule; // 8 daily slots
};

// ─────────────────────────────────────────────
//  GLOBAL DATA STORES
// ─────────────────────────────────────────────
vector<Patient>  patients;
vector<Doctor>   doctors;
vector<Medicine> pharmacy;

int nextPatientId  = 1001;
int nextDoctorId   = 201;
int nextMedicineId = 301;

// ─────────────────────────────────────────────
//  SEED DATA  (so the system isn't empty on launch)
// ─────────────────────────────────────────────
void seedData() {
    // Doctors
    Doctor d1 = {nextDoctorId++, "Dr. Anika Sharma",  "Cardiologist",    "9876543210",
                 {{"09:00 AM","Free"},{"10:00 AM","Free"},{"11:00 AM","Free"},{"12:00 PM","Free"},
                  {"02:00 PM","Free"},{"03:00 PM","Free"},{"04:00 PM","Free"},{"05:00 PM","Free"}}};
    Doctor d2 = {nextDoctorId++, "Dr. Ravi Mehta",    "Neurologist",     "9123456780",
                 {{"09:00 AM","Free"},{"10:00 AM","Free"},{"11:00 AM","Free"},{"12:00 PM","Free"},
                  {"02:00 PM","Free"},{"03:00 PM","Free"},{"04:00 PM","Free"},{"05:00 PM","Free"}}};
    Doctor d3 = {nextDoctorId++, "Dr. Priya Nair",    "Orthopedics",     "9988776655",
                 {{"09:00 AM","Free"},{"10:00 AM","Free"},{"11:00 AM","Free"},{"12:00 PM","Free"},
                  {"02:00 PM","Free"},{"03:00 PM","Free"},{"04:00 PM","Free"},{"05:00 PM","Free"}}};
    doctors = {d1, d2, d3};

    // Medicines
    pharmacy = {
        {nextMedicineId++, "Paracetamol 500mg",  2.50,  200},
        {nextMedicineId++, "Amoxicillin 250mg",  8.00,  150},
        {nextMedicineId++, "Ibuprofen 400mg",    4.00,  180},
        {nextMedicineId++, "Omeprazole 20mg",    6.50,  100},
        {nextMedicineId++, "Metformin 500mg",    3.00,  120},
    };
}

// ─────────────────────────────────────────────
//  PATIENT MODULE
// ─────────────────────────────────────────────

void registerPatient() {
    printHeader("REGISTER NEW PATIENT");
    Patient p;
    p.id         = nextPatientId++;
    p.discharged = false;

    cin.ignore();
    cout << "  Full Name    : "; getline(cin, p.name);
    cout << "  Age          : "; cin >> p.age; cin.ignore();
    cout << "  Gender (M/F) : "; getline(cin, p.gender);
    cout << "  Contact No.  : "; getline(cin, p.contact);
    cout << "  Blood Group  : "; getline(cin, p.bloodGroup);
    cout << "  Diagnosis    : "; getline(cin, p.diagnosis);

    // Show doctor list for assignment
    cout << "\n  --- Available Doctors ---\n";
    for (auto& d : doctors)
        cout << "  [" << d.id << "] " << d.name << " (" << d.specialisation << ")\n";
    cout << "  Enter Doctor ID to assign (0 = none): ";
    int did; cin >> did; cin.ignore();
    for (auto& d : doctors)
        if (d.id == did) { p.assignedDoctor = d.name; break; }
    if (p.assignedDoctor.empty()) p.assignedDoctor = "Unassigned";

    // Admission charge
    p.billItems.push_back({"Admission Fee", 500.00});

    patients.push_back(p);
    cout << GREEN << "\n  ✓ Patient registered! ID: " << p.id << RESET << "\n";
    pauseScreen();
}

void viewAllPatients() {
    printHeader("ALL PATIENTS");
    if (patients.empty()) { cout << RED << "  No patients found.\n" << RESET; pauseScreen(); return; }

    cout << left
         << setw(6)  << "ID"
         << setw(20) << "Name"
         << setw(5)  << "Age"
         << setw(8)  << "Gender"
         << setw(15) << "Doctor"
         << setw(10) << "Status"
         << "\n";
    printLine();
    for (auto& p : patients) {
        cout << left
             << setw(6)  << p.id
             << setw(20) << p.name
             << setw(5)  << p.age
             << setw(8)  << p.gender
             << setw(15) << p.assignedDoctor
             << setw(10) << (p.discharged ? RED "Discharged" RESET : GREEN "Admitted" RESET)
             << "\n";
    }
    pauseScreen();
}

Patient* findPatient(int id) {
    for (auto& p : patients)
        if (p.id == id) return &p;
    return nullptr;
}

void searchPatient() {
    printHeader("SEARCH PATIENT");
    cout << "  Enter Patient ID: ";
    int id; cin >> id; cin.ignore();
    Patient* p = findPatient(id);
    if (!p) { cout << RED << "  Patient not found.\n" << RESET; pauseScreen(); return; }

    printLine();
    cout << BOLD << "  Patient ID   : " << RESET << p->id       << "\n"
         << BOLD << "  Name         : " << RESET << p->name      << "\n"
         << BOLD << "  Age/Gender   : " << RESET << p->age << " / " << p->gender << "\n"
         << BOLD << "  Contact      : " << RESET << p->contact    << "\n"
         << BOLD << "  Blood Group  : " << RESET << p->bloodGroup << "\n"
         << BOLD << "  Diagnosis    : " << RESET << p->diagnosis  << "\n"
         << BOLD << "  Doctor       : " << RESET << p->assignedDoctor << "\n"
         << BOLD << "  Status       : " << RESET << (p->discharged ? "Discharged" : "Admitted") << "\n";

    if (!p->medicines.empty()) {
        cout << BOLD << "  Medicines    : " << RESET;
        for (auto& m : p->medicines) cout << m << "  ";
        cout << "\n";
    }
    pauseScreen();
}

void dischargePatient() {
    printHeader("DISCHARGE PATIENT");
    cout << "  Enter Patient ID: ";
    int id; cin >> id; cin.ignore();
    Patient* p = findPatient(id);
    if (!p) { cout << RED << "  Patient not found.\n" << RESET; pauseScreen(); return; }
    if (p->discharged) { cout << YELLOW << "  Already discharged.\n" << RESET; pauseScreen(); return; }

    p->discharged = true;
    p->billItems.push_back({"Discharge Processing Fee", 200.00});
    cout << GREEN << "  ✓ Patient " << p->name << " discharged successfully.\n" << RESET;
    pauseScreen();
}

void patientMenu() {
    int ch;
    do {
        printHeader("PATIENT MANAGEMENT");
        cout << "  1. Register New Patient\n"
             << "  2. View All Patients\n"
             << "  3. Search Patient by ID\n"
             << "  4. Discharge Patient\n"
             << "  0. Back\n";
        ch = getIntInput("\n  Choose: ", 0, 4);
        switch (ch) {
            case 1: registerPatient(); break;
            case 2: viewAllPatients(); break;
            case 3: searchPatient();   break;
            case 4: dischargePatient();break;
        }
    } while (ch != 0);
}

// ─────────────────────────────────────────────
//  DOCTOR / SCHEDULING MODULE
// ─────────────────────────────────────────────

void addDoctor() {
    printHeader("ADD DOCTOR");
    Doctor d;
    d.id = nextDoctorId++;
    cin.ignore();
    cout << "  Name            : "; getline(cin, d.name);
    cout << "  Specialisation  : "; getline(cin, d.specialisation);
    cout << "  Contact         : "; getline(cin, d.contact);

    string times[] = {"09:00 AM","10:00 AM","11:00 AM","12:00 PM",
                      "02:00 PM","03:00 PM","04:00 PM","05:00 PM"};
    for (auto& t : times) d.schedule.push_back({t, "Free"});

    doctors.push_back(d);
    cout << GREEN << "  ✓ Doctor added! ID: " << d.id << RESET << "\n";
    pauseScreen();
}

void viewDoctors() {
    printHeader("DOCTOR LIST");
    cout << left << setw(6) << "ID" << setw(22) << "Name" << setw(18) << "Specialisation" << "Contact\n";
    printLine();
    for (auto& d : doctors)
        cout << left << setw(6) << d.id << setw(22) << d.name << setw(18) << d.specialisation << d.contact << "\n";
    pauseScreen();
}

void viewSchedule() {
    printHeader("DOCTOR SCHEDULE");
    for (auto& d : doctors) {
        cout << BOLD << "\n  " << d.name << " (" << d.specialisation << ")\n" << RESET;
        for (int i = 0; i < (int)d.schedule.size(); i++) {
            string status = d.schedule[i].status;
            cout << "    [" << (i+1) << "] " << d.schedule[i].time << " — ";
            if (status == "Free") cout << GREEN << "Free" << RESET;
            else                  cout << RED   << status << RESET;
            cout << "\n";
        }
    }
    pauseScreen();
}

void bookAppointment() {
    printHeader("BOOK APPOINTMENT");
    cout << "  Enter Patient ID: ";
    int pid; cin >> pid; cin.ignore();
    Patient* p = findPatient(pid);
    if (!p || p->discharged) { cout << RED << "  Invalid patient.\n" << RESET; pauseScreen(); return; }

    cout << "  Available Doctors:\n";
    for (auto& d : doctors) cout << "    [" << d.id << "] " << d.name << "\n";
    cout << "  Enter Doctor ID: ";
    int did; cin >> did; cin.ignore();

    Doctor* doc = nullptr;
    for (auto& d : doctors) if (d.id == did) { doc = &d; break; }
    if (!doc) { cout << RED << "  Doctor not found.\n" << RESET; pauseScreen(); return; }

    cout << "  Available slots for " << doc->name << ":\n";
    for (int i = 0; i < (int)doc->schedule.size(); i++) {
        if (doc->schedule[i].status == "Free")
            cout << "    [" << (i+1) << "] " << doc->schedule[i].time << "\n";
    }
    cout << "  Select slot number: ";
    int slot; cin >> slot; cin.ignore();
    if (slot < 1 || slot > (int)doc->schedule.size()) { cout << RED << "  Invalid slot.\n" << RESET; pauseScreen(); return; }
    if (doc->schedule[slot-1].status != "Free") { cout << RED << "  Slot already booked.\n" << RESET; pauseScreen(); return; }

    doc->schedule[slot-1].status = p->name;
    p->assignedDoctor = doc->name;
    p->billItems.push_back({"Consultation: " + doc->name, 300.00});

    cout << GREEN << "  ✓ Appointment booked at " << doc->schedule[slot-1].time << RESET << "\n";
    pauseScreen();
}

void doctorMenu() {
    int ch;
    do {
        printHeader("DOCTOR SCHEDULING");
        cout << "  1. Add Doctor\n"
             << "  2. View All Doctors\n"
             << "  3. View Schedules\n"
             << "  4. Book Appointment\n"
             << "  0. Back\n";
        ch = getIntInput("\n  Choose: ", 0, 4);
        switch (ch) {
            case 1: addDoctor();       break;
            case 2: viewDoctors();     break;
            case 3: viewSchedule();    break;
            case 4: bookAppointment(); break;
        }
    } while (ch != 0);
}

// ─────────────────────────────────────────────
//  PHARMACY MODULE
// ─────────────────────────────────────────────

void addMedicine() {
    printHeader("ADD MEDICINE");
    Medicine m;
    m.id = nextMedicineId++;
    cin.ignore();
    cout << "  Medicine Name      : "; getline(cin, m.name);
    cout << "  Price Per Unit (₹) : "; cin >> m.pricePerUnit; cin.ignore();
    cout << "  Stock Quantity     : "; cin >> m.stock; cin.ignore();
    pharmacy.push_back(m);
    cout << GREEN << "  ✓ Medicine added! ID: " << m.id << RESET << "\n";
    pauseScreen();
}

void viewPharmacy() {
    printHeader("PHARMACY STOCK");
    cout << left << setw(6) << "ID" << setw(25) << "Medicine" << setw(12) << "Price/Unit" << "Stock\n";
    printLine();
    for (auto& m : pharmacy) {
        cout << left << setw(6) << m.id << setw(25) << m.name
             << "₹" << setw(11) << fixed << setprecision(2) << m.pricePerUnit;
        if (m.stock < 20) cout << RED << m.stock << " (LOW)" << RESET;
        else              cout << GREEN << m.stock << RESET;
        cout << "\n";
    }
    pauseScreen();
}

void dispenseMedicine() {
    printHeader("DISPENSE MEDICINE");
    cout << "  Patient ID  : ";
    int pid; cin >> pid; cin.ignore();
    Patient* p = findPatient(pid);
    if (!p || p->discharged) { cout << RED << "  Invalid patient.\n" << RESET; pauseScreen(); return; }

    viewPharmacy();
    cout << "  Medicine ID : ";
    int mid; cin >> mid; cin.ignore();
    Medicine* med = nullptr;
    for (auto& m : pharmacy) if (m.id == mid) { med = &m; break; }
    if (!med) { cout << RED << "  Medicine not found.\n" << RESET; pauseScreen(); return; }

    cout << "  Quantity    : ";
    int qty; cin >> qty; cin.ignore();
    if (qty > med->stock) { cout << RED << "  Insufficient stock!\n" << RESET; pauseScreen(); return; }

    med->stock -= qty;
    double cost = qty * med->pricePerUnit;
    p->billItems.push_back({"Medicine: " + med->name + " x" + to_string(qty), cost});
    p->medicines.push_back(med->name + "(x" + to_string(qty) + ")");
    cout << GREEN << "  ✓ Dispensed " << qty << " unit(s) of " << med->name
         << " — ₹" << fixed << setprecision(2) << cost << RESET << "\n";
    pauseScreen();
}

void pharmacyMenu() {
    int ch;
    do {
        printHeader("PHARMACY");
        cout << "  1. Add Medicine\n"
             << "  2. View Stock\n"
             << "  3. Dispense to Patient\n"
             << "  0. Back\n";
        ch = getIntInput("\n  Choose: ", 0, 3);
        switch (ch) {
            case 1: addMedicine();     break;
            case 2: viewPharmacy();    break;
            case 3: dispenseMedicine();break;
        }
    } while (ch != 0);
}

// ─────────────────────────────────────────────
//  BILLING MODULE
// ─────────────────────────────────────────────

void generateBill() {
    printHeader("GENERATE BILL");
    cout << "  Patient ID: ";
    int pid; cin >> pid; cin.ignore();
    Patient* p = findPatient(pid);
    if (!p) { cout << RED << "  Patient not found.\n" << RESET; pauseScreen(); return; }

    printLine("=");
    cout << BOLD << "         CITY GENERAL HOSPITAL\n" << RESET;
    cout << "          Tax Invoice / Bill\n";
    printLine();
    cout << "  Patient  : " << p->name       << "\n"
         << "  ID       : " << p->id         << "\n"
         << "  Age/Sex  : " << p->age << " / " << p->gender << "\n"
         << "  Doctor   : " << p->assignedDoctor << "\n"
         << "  Status   : " << (p->discharged ? "Discharged" : "Admitted") << "\n";
    printLine();
    cout << left << setw(38) << "Description" << right << setw(12) << "Amount (₹)\n";
    printLine("-");

    double total = 0;
    for (auto& item : p->billItems) {
        cout << left << setw(38) << item.description
             << right << setw(12) << fixed << setprecision(2) << item.amount << "\n";
        total += item.amount;
    }
    printLine();
    double tax   = total * 0.05;   // 5% GST
    double grand = total + tax;
    cout << left << setw(38) << "Sub Total"
         << right << setw(12) << fixed << setprecision(2) << total  << "\n"
         << left << setw(38) << "GST (5%)"
         << right << setw(12) << fixed << setprecision(2) << tax    << "\n";
    printLine("-");
    cout << BOLD
         << left << setw(38) << "GRAND TOTAL"
         << right << setw(12) << fixed << setprecision(2) << grand
         << RESET << "\n";
    printLine("=");
    pauseScreen();
}

// ─────────────────────────────────────────────
//  REPORTS / DASHBOARD
// ─────────────────────────────────────────────

void showDashboard() {
    printHeader("HOSPITAL DASHBOARD");
    int admitted   = 0, discharged = 0;
    double revenue = 0;
    for (auto& p : patients) {
        if (p.discharged) discharged++; else admitted++;
        for (auto& b : p.billItems) revenue += b.amount;
    }
    int lowStock = 0;
    for (auto& m : pharmacy) if (m.stock < 20) lowStock++;

    cout << "\n"
         << BOLD << "  ┌─────────────────────────────────────────────┐\n" << RESET
         << "  │  Total Patients     : " << setw(5) << patients.size()    << "                    │\n"
         << "  │  Currently Admitted : " << setw(5) << admitted           << "                    │\n"
         << "  │  Discharged         : " << setw(5) << discharged         << "                    │\n"
         << "  │  Total Doctors      : " << setw(5) << doctors.size()     << "                    │\n"
         << "  │  Medicine Types     : " << setw(5) << pharmacy.size()    << "                    │\n"
         << "  │  Low-Stock Items    : " << setw(5) << lowStock           << "                    │\n"
         << "  │  Total Revenue      : ₹" << setw(10) << fixed << setprecision(2)
                                          << revenue << "              │\n"
         << BOLD << "  └─────────────────────────────────────────────┘\n" << RESET;
    pauseScreen();
}

// ─────────────────────────────────────────────
//  MAIN MENU
// ─────────────────────────────────────────────

void printLogo() {
    cout << CYAN << BOLD;
    printLine("=");
    cout << R"(
   ██╗  ██╗ ██████╗ ███████╗██████╗ ██╗████████╗ █████╗ ██╗
   ██║  ██║██╔═══██╗██╔════╝██╔══██╗██║╚══██╔══╝██╔══██╗██║
   ███████║██║   ██║███████╗██████╔╝██║   ██║   ███████║██║
   ██╔══██║██║   ██║╚════██║██╔═══╝ ██║   ██║   ██╔══██║██║
   ██║  ██║╚██████╔╝███████║██║     ██║   ██║   ██║  ██║███████╗
   ╚═╝  ╚═╝ ╚═════╝ ╚══════╝╚═╝     ╚═╝   ╚═╝   ╚═╝  ╚═╝╚══════╝
             E R P   S Y S T E M   v1.0
)";
    printLine("=");
    cout << RESET;
}

int main() {
    seedData();
    int ch;
    do {
        clearScreen();
        printLogo();
        cout << "\n"
             << "  " << BOLD << "[1]" << RESET << " Patient Management\n"
             << "  " << BOLD << "[2]" << RESET << " Doctor Scheduling\n"
             << "  " << BOLD << "[3]" << RESET << " Pharmacy\n"
             << "  " << BOLD << "[4]" << RESET << " Billing\n"
             << "  " << BOLD << "[5]" << RESET << " Dashboard / Reports\n"
             << "  " << BOLD << "[0]" << RESET << " Exit\n";
        ch = getIntInput("\n  Select Module: ", 0, 5);
        switch (ch) {
            case 1: patientMenu();    break;
            case 2: doctorMenu();     break;
            case 3: pharmacyMenu();   break;
            case 4: generateBill();   break;
            case 5: showDashboard();  break;
            case 0:
                cout << GREEN << "\n  Goodbye! Stay healthy 🏥\n\n" << RESET;
                break;
        }
    } while (ch != 0);
    return 0;
}
