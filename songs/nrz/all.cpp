
#include <iostream>
#include <string>
#include <vector>
using namespace std;

// 1. Unipolar NRZ
void unipolarNRZ(string bits) {
    cout << "Unipolar NRZ: ";
    for (char bit : bits) {
        cout << (bit == '1' ? "+V " : "0 ");
    }
    cout << endl;
}

// 2. Polar NRZ
void polarNRZ(string bits) {
    cout << "Polar NRZ: ";
    for (char bit : bits) {
        cout << (bit == '1' ? "+V " : "-V ");
    }
    cout << endl;
}

// 3. NRZ-L
void nrzL(string bits) {
    int level = 1;

    cout << "NRZ-L: ";
    for (char bit : bits) {
        cout << (bit == '1' ? "-V " : "+V ");
    }
    cout << endl;
}

// 4. NRZ-I
void nrzI(string bits) {
    int level = -1;

    cout << "NRZ-I: ";
    for (char bit : bits) {
        if (bit == '1')
            level = -level;

        cout << (level == 1 ? "+V " : "-V ");
    }
    cout << endl;
}

// 5. Bipolar AMI
void bipolarAMI(string bits) {
    int lastLevel = -1;

    cout << "Bipolar AMI: ";
    for (char bit : bits) {
        if (bit == '1') {
            lastLevel = -lastLevel;
            cout << (lastLevel == 1 ? "+V " : "-V ");
        } else {
            cout << "0 ";
        }
    }
    cout << endl;
}

// 6. Manchester Encoding
void manchester(string bits) {
    cout << "Manchester: ";
    for (char bit : bits) {
        if (bit == '1')
            cout << "L H ";
        else
            cout << "H L ";
    }
    cout << endl;
}

// 7. Differential Manchester
void differentialManchester(string bits) {
    int level = 1;

    cout << "Differential Manchester: ";

    for (char bit : bits) {
        // 0 = transition at beginning
        if (bit == '0')
            level = -level;

        cout << (level == 1 ? "H " : "L ");

        // Mandatory transition in middle
        level = -level;

        cout << (level == 1 ? "H " : "L ");
    }

    cout << endl;
}

int main() {
    string bits;
    int choice;

    cout << "===== LINE ENCODING TECHNIQUES =====\n";
    cout << "Enter binary data: ";
    cin >> bits;

    // Validate binary input
    for (char bit : bits) {
        if (bit != '0' && bit != '1') {
            cout << "Invalid input! Enter only 0s and 1s.\n";
            return 0;
        }
    }

    do {
        cout << "\n========== MENU ==========\n";
        cout << "1. Unipolar NRZ\n";
        cout << "2. Polar NRZ\n";
        cout << "3. NRZ-L\n";
        cout << "4. NRZ-I\n";
        cout << "5. Bipolar AMI\n";
        cout << "6. Manchester Encoding\n";
        cout << "7. Differential Manchester Encoding\n";
        cout << "0. Exit\n";

        cout << "Enter your choice: ";
        cin >> choice;

        switch (choice) {
            case 1:
                unipolarNRZ(bits);
                break;

            case 2:
                polarNRZ(bits);
                break;

            case 3:
                nrzL(bits);
                break;

            case 4:
                nrzI(bits);
                break;

            case 5:
                bipolarAMI(bits);
                break;

            case 6:
                manchester(bits);
                break;

            case 7:
                differentialManchester(bits);
                break;

            case 0:
                cout << "Exiting program...\n";
                break;

            default:
                cout << "Invalid choice! Try again.\n";
        }

    } while (choice != 0);

    return 0;
}
