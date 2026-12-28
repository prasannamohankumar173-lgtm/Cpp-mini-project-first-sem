#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

// Abstract base class: Abstraction
class TransportEntity {
protected:
    int vehicleId;
    string driverName;
    string currentLoc;
    string destinationLoc;

public:
    TransportEntity(int id, const string& driver, const string& from,
                    const string& to)
        : vehicleId(id), driverName(driver), currentLoc(from),
          destinationLoc(to) {}

    virtual ~TransportEntity() = default;

    int getId() const { return vehicleId; }
    const string& getCurrentLoc() const { return currentLoc; }
    const string& getDestinationLoc() const { return destinationLoc; }

    virtual void display() const = 0;
    virtual string serialize() const = 0;
};

// Derived class: Inheritance and Encapsulation
class GoodsVehicle : public TransportEntity {
private:
    string vehicleType;
    int capacityKg;
    double ratePerKm;
    bool isBooked;

    static bool containsSeparator(const string& value) {
        return value.find('|') != string::npos;
    }

public:
    GoodsVehicle(int id, const string& driver, const string& type,
                 const string& from, const string& to, int capacity,
                 double rate, bool booked = false)
        : TransportEntity(id, driver, from, to), vehicleType(type),
          capacityKg(capacity), ratePerKm(rate), isBooked(booked) {
        if (id <= 0 || capacity <= 0 || rate <= 0.0 ||
            driver.empty() || type.empty() || from.empty() || to.empty()) {
            throw invalid_argument("Invalid vehicle details. All fields must be valid.");
        }
        if (containsSeparator(driver) || containsSeparator(type) ||
            containsSeparator(from) || containsSeparator(to)) {
            throw invalid_argument("The character | is not allowed in vehicle details.");
        }
    }

    int getCapacity() const { return capacityKg; }
    bool getBookingStatus() const { return isBooked; }

    double calculateFare(double distance) const {
        if (distance <= 0.0) {
            throw invalid_argument("Distance must be greater than zero.");
        }
        return distance * ratePerKm;
    }

    void bookVehicle(int weight) {
        if (isBooked) {
            throw runtime_error("Vehicle is already booked.");
        }
        if (weight <= 0 || weight > capacityKg) {
            throw invalid_argument("Load weight exceeds vehicle capacity or is invalid.");
        }
        isBooked = true;
    }

    void cancelBooking() {
        if (!isBooked) {
            throw runtime_error("This vehicle does not have an active booking.");
        }
        isBooked = false;
    }

    void display() const override {
        cout << left << setw(8) << vehicleId
             << setw(18) << driverName
             << setw(16) << vehicleType
             << setw(18) << currentLoc
             << setw(18) << destinationLoc
             << setw(12) << (to_string(capacityKg) + " kg")
             << "Rs." << fixed << setprecision(2) << ratePerKm << '\n';
    }

    string serialize() const override {
        ostringstream out;
        out << vehicleId << '|' << driverName << '|' << vehicleType << '|'
            << currentLoc << '|' << destinationLoc << '|' << capacityKg
            << '|' << setprecision(15) << ratePerKm << '|'
            << (isBooked ? 1 : 0);
        return out.str();
    }

    static GoodsVehicle deserialize(const string& line) {
        string data[8];
        stringstream input(line);
        for (int i = 0; i < 8; ++i) {
            if (!getline(input, data[i], '|')) {
                throw runtime_error("Invalid vehicle record: missing fields.");
            }
        }
        string extra;
        if (getline(input, extra, '|')) {
            throw runtime_error("Invalid vehicle record: too many fields.");
        }

        size_t used = 0;
        int id = stoi(data[0], &used);
        if (used != data[0].size()) throw runtime_error("Invalid vehicle ID in file.");
        int capacity = stoi(data[5], &used);
        if (used != data[5].size()) throw runtime_error("Invalid capacity in file.");
        double rate = stod(data[6], &used);
        if (used != data[6].size()) throw runtime_error("Invalid rate in file.");
        if (data[7] != "0" && data[7] != "1") {
            throw runtime_error("Invalid booking status in file.");
        }

        return GoodsVehicle(id, data[1], data[2], data[3], data[4],
                            capacity, rate, data[7] == "1");
    }
};

class BookingManager {
private:
    vector<GoodsVehicle> fleet;
    const string filename = "vehicles.txt";

    static string toLowerStr(string value) {
        transform(value.begin(), value.end(), value.begin(),
                  [](unsigned char ch) { return static_cast<char>(tolower(ch)); });
        return value;
    }

    static string readText(const string& prompt) {
        string value;
        cout << prompt;
        if (!getline(cin >> ws, value)) {
            throw runtime_error("Input ended.");
        }
        if (value.empty()) {
            throw invalid_argument("Input cannot be empty.");
        }
        return value;
    }

    template <typename T>
    static T readNumber(const string& prompt) {
        T value;
        cout << prompt;
        if (!(cin >> value)) {
            if (cin.eof()) throw runtime_error("Input ended.");
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            throw invalid_argument("Invalid number. Please try again.");
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return value;
    }

    void saveToFile() const {
        ofstream file(filename);
        if (!file.is_open()) {
            throw runtime_error("Unable to open vehicles.txt for saving.");
        }
        for (const auto& vehicle : fleet) {
            file << vehicle.serialize() << '\n';
            if (!file) {
                throw runtime_error("Error occurred while writing vehicle data.");
            }
        }
    }

    void loadFromFile() {
        ifstream file(filename);
        if (!file.is_open()) {
            fleet.emplace_back(101, "Ramesh", "TataAce", "Chennai",
                               "Coimbatore", 1000, 18.0);
            fleet.emplace_back(102, "Suresh", "Bolero", "Madurai",
                               "Trichy", 1500, 22.0);
            fleet.emplace_back(103, "Karthik", "Eicher", "Salem",
                               "Chennai", 4000, 35.0);
            saveToFile();
            return;
        }

        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            try {
                fleet.push_back(GoodsVehicle::deserialize(line));
            } catch (const exception& error) {
                cerr << "Invalid record skipped: " << error.what() << '\n';
            }
        }
        if (file.bad()) {
            throw runtime_error("Error occurred while reading vehicles.txt.");
        }
    }

    int findIndexById(int id) const {
        for (size_t i = 0; i < fleet.size(); ++i) {
            if (fleet[i].getId() == id) return static_cast<int>(i);
        }
        return -1;
    }

public:
    BookingManager() { loadFromFile(); }

    void viewAvailableTrucks() const {
        cout << "\nAVAILABLE RETURNING GOODS VEHICLES\n";
        cout << string(105, '-') << '\n';
        cout << left << setw(8) << "ID" << setw(18) << "Driver"
             << setw(16) << "Vehicle" << setw(18) << "From"
             << setw(18) << "To" << setw(12) << "Capacity"
             << "Return Rate/km\n";
        cout << string(105, '-') << '\n';

        bool found = false;
        for (const auto& vehicle : fleet) {
            if (!vehicle.getBookingStatus()) {
                const TransportEntity* entity = &vehicle;
                entity->display();
                found = true;
            }
        }
        if (!found) cout << "No available trucks found.\n";
        cout << string(105, '-') << '\n';
    }

    void bookTruck() {
        string pickup = readText("Enter Pickup City: ");
        string drop = readText("Enter Drop City: ");
        int weight = readNumber<int>("Enter Goods Weight (kg): ");
        double distance = readNumber<double>("Enter Distance (km): ");

        if (weight <= 0 || distance <= 0.0) {
            throw invalid_argument("Weight and distance must be positive.");
        }

        for (auto& vehicle : fleet) {
            if (!vehicle.getBookingStatus() &&
                toLowerStr(vehicle.getCurrentLoc()) == toLowerStr(pickup) &&
                toLowerStr(vehicle.getDestinationLoc()) == toLowerStr(drop) &&
                vehicle.getCapacity() >= weight) {

                const double fare = vehicle.calculateFare(distance);
                cout << "\nMatching Vehicle Found!\n"
                     << "Vehicle ID: " << vehicle.getId() << '\n'
                     << "Route: " << pickup << " -> " << drop << '\n'
                     << "Estimated Fare: Rs. " << fixed << setprecision(2)
                     << fare << '\n';

                string confirmation = readText("Confirm Booking? (Y/N): ");
                if (confirmation == "Y" || confirmation == "y") {
                    vehicle.bookVehicle(weight);
                    saveToFile();
                    cout << "Booking Confirmed Successfully!\n";
                } else if (confirmation == "N" || confirmation == "n") {
                    cout << "Booking Cancelled.\n";
                } else {
                    cout << "Invalid confirmation. Booking was not made.\n";
                }
                return;
            }
        }
        cout << "No matching available returning truck found for this route and load.\n";
    }

    void registerReturnTrip() {
        int id = readNumber<int>("Enter Vehicle ID: ");
        if (id <= 0 || findIndexById(id) != -1) {
            throw invalid_argument("Vehicle ID must be positive and unique.");
        }

        string driver = readText("Enter Driver Name: ");
        string type = readText("Enter Vehicle Type: ");
        string from = readText("Enter Current Location: ");
        string to = readText("Enter Destination City: ");
        int capacity = readNumber<int>("Enter Load Capacity (kg): ");
        double rate = readNumber<double>("Enter Rate per km (Rs.): ");

        fleet.emplace_back(id, driver, type, from, to, capacity, rate, false);
        saveToFile();
        cout << "Return Trip Registered Successfully!\n";
    }

    void cancelTripBooking() {
        int id = readNumber<int>("Enter Vehicle ID: ");
        int index = findIndexById(id);
        if (index == -1) throw invalid_argument("Vehicle ID not found.");

        fleet[static_cast<size_t>(index)].cancelBooking();
        saveToFile();
        cout << "Booking Cancelled Successfully!\n";
    }
};

int main() {
    try {
        BookingManager manager;
        while (true) {
            cout << "\n==============================================\n"
                 << "       RETURN-LOAD GOODS VEHICLE SYSTEM\n"
                 << "==============================================\n"
                 << "1. View Available Returning Trucks\n"
                 << "2. Book a Goods Vehicle\n"
                 << "3. Register Empty Return Trip\n"
                 << "4. Cancel Booking\n"
                 << "5. Exit\n"
                 << "==============================================\n";

            int choice;
            cout << "Enter your choice: ";
            if (!(cin >> choice)) {
                if (cin.eof()) {
                    cout << "\nInput ended. Exiting program.\n";
                    break;
                }
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Invalid choice. Please enter a number from 1 to 5.\n";
                continue;
            }
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            try {
                switch (choice) {
                    case 1:
                        manager.viewAvailableTrucks();
                        break;
                    case 2:
                        manager.bookTruck();
                        break;
                    case 3:
                        manager.registerReturnTrip();
                        break;
                    case 4:
                        manager.cancelTripBooking();
                        break;
                    case 5:
                        cout << "Thank you for using RETURN-LOAD!\n";
                        return 0;
                    default:
                        cout << "Invalid choice! Select 1 to 5.\n";
                }
            } catch (const exception& error) {
                cout << "Error: " << error.what() << '\n';
                if (cin.eof()) break;
            }
        }
    } catch (const exception& error) {
        cerr << "System Error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
