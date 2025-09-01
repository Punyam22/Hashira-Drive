#include <iostream>
#include <vector>
#include <string>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <exception>
#include "nlohmann/json.hpp" 

using namespace std;
using json = nlohmann::json;

long long stringToDecimal(const string& value, int base) {
    long long result = 0;
    long long power = 1;
    
    // Process from right to left
    for (int i = value.length() - 1; i >= 0; i--) {
        char digit = value[i];
        int digitValue;
        
        if (digit >= '0' && digit <= '9') {
            digitValue = digit - '0';
        } else if (digit >= 'A' && digit <= 'F') {
            digitValue = digit - 'A' + 10;
        } else if (digit >= 'a' && digit <= 'f') {
            digitValue = digit - 'a' + 10;
        } else {
            throw invalid_argument("Invalid character in number: " + string(1, digit));
        }
        
        if (digitValue >= base) {
            throw invalid_argument("Digit value " + to_string(digitValue) + " exceeds base " + to_string(base));
        }
        
        result += digitValue * power;
        power *= base;
    }
    
    return result;
}

// Multiply two polynomials represented as coefficient vectors
vector<long long> multiplyPolynomials(const vector<long long>& A, const vector<long long>& B) {
    if (A.empty() || B.empty()) {
        return vector<long long>();
    }
    
    vector<long long> result(A.size() + B.size() - 1, 0);
    
    for (size_t i = 0; i < A.size(); i++) {
        for (size_t j = 0; j < B.size(); j++) {
            result[i + j] += A[i] * B[j];
        }
    }
    
    return result;
}

// Construct polynomial from roots using iterative multiplication
vector<long long> constructPolynomial(const vector<long long>& roots) {
    if (roots.empty()) {
        return {1}; // Polynomial "1"
    }
    
    // Start with polynomial (x - root[0])
    vector<long long> result = {1, -roots[0]};
    
    // Multiply by (x - root[i]) for each remaining root
    for (size_t i = 1; i < roots.size(); i++) {
        vector<long long> factor = {1, -roots[i]};
        result = multiplyPolynomials(result, factor);
    }
    
    return result;
}

// Structure to hold root data
struct RootData {
    int base;
    string value;
    long long decimal_value;
};

// Parse JSON file and extract root data
bool parseJsonFile(const string& filename, int& n, int& k, vector<RootData>& rootData) {
    try {
        // Open and read JSON file
        ifstream jsonFile(filename);
        if (!jsonFile.is_open()) {
            cerr << "Error: Could not open file '" << filename << "'" << endl;
            return false;
        }
        
        json jsonData;
        jsonFile >> jsonData;
        jsonFile.close();
        
        // Extract n and k
        if (!jsonData.contains("n") || !jsonData.contains("k")) {
            cerr << "Error: JSON must contain 'n' and 'k' fields" << endl;
            return false;
        }
        
        n = jsonData["n"];
        k = jsonData["k"];
        
        // Validate n and k
        if (k <= 0 || n <= 0 || k > n) {
            cerr << "Error: Invalid values for n=" << n << " and k=" << k << endl;
            return false;
        }
        
        // Extract roots
        if (!jsonData.contains("roots")) {
            cerr << "Error: JSON must contain 'roots' section" << endl;
            return false;
        }
        
        json roots = jsonData["roots"];
        rootData.clear();
        
        // Parse each root entry
        for (auto& [key, root] : roots.items()) {
            if (!root.contains("base") || !root.contains("value")) {
                cerr << "Warning: Root entry '" << key << "' missing 'base' or 'value', skipping" << endl;
                continue;
            }
            
            RootData data;
            
            // Parse base (can be string or integer)
            if (root["base"].is_string()) {
                data.base = stoi(root["base"].get<string>());
            } else {
                data.base = root["base"];
            }
            
            data.value = root["value"];
            
            // Validate base
            if (data.base < 2 || data.base > 16) {
                cerr << "Warning: Invalid base " << data.base << " for root '" << key << "', skipping" << endl;
                continue;
            }
            
            // Convert to decimal
            try {
                data.decimal_value = stringToDecimal(data.value, data.base);
                rootData.push_back(data);
            } catch (const exception& e) {
                cerr << "Warning: Could not convert root '" << key << "' (" 
                     << data.value << " in base " << data.base << "): " << e.what() << endl;
            }
        }
        
        cout << "Successfully parsed JSON file:" << endl;
        cout << "n = " << n << ", k = " << k << endl;
        cout << "Found " << rootData.size() << " valid roots" << endl;
        
        return true;
        
    } catch (const json::parse_error& e) {
        cerr << "Error: JSON parsing failed - " << e.what() << endl;
        return false;
    } catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
        return false;
    }
}

// Display polynomial in readable form
void displayPolynomial(const vector<long long>& coefficients) {
    cout << "Polynomial: ";
    bool first = true;
    
    for (size_t i = 0; i < coefficients.size(); i++) {
        if (coefficients[i] == 0) continue;
        
        if (!first && coefficients[i] > 0) cout << "+";
        first = false;
        
        int degree = coefficients.size() - 1 - i;
        
        if (degree == 0) {
            cout << coefficients[i];
        } else if (degree == 1) {
            if (coefficients[i] == 1) cout << "x";
            else if (coefficients[i] == -1) cout << "-x";
            else cout << coefficients[i] << "x";
        } else {
            if (coefficients[i] == 1) cout << "x^" << degree;
            else if (coefficients[i] == -1) cout << "-x^" << degree;
            else cout << coefficients[i] << "x^" << degree;
        }
    }
    if (first) cout << "0"; // All coefficients were zero
    cout << endl;
}

int main(int argc, char* argv[]) {
    // Determine input filename
    string filename = "input.json";
    if (argc > 1) {
        filename = argv[1];
    }
    
    cout << "Polynomial Root Solver" << endl;
    cout << "=====================" << endl;
    cout << "Reading from file: " << filename << endl << endl;
    
    // Parse JSON input
    int n, k;
    vector<RootData> rootData;
    
    if (!parseJsonFile(filename, n, k, rootData)) {
        cerr << "Failed to parse input file. Please check the file format and try again." << endl;
        return 1;
    }
    
    // Check if we have enough roots
    if (static_cast<int>(rootData.size()) < k) {
        cerr << "Error: Need at least " << k << " valid roots, but only found " 
             << rootData.size() << endl;
        return 1;
    }
    
    // Display converted roots
    cout << "\nRoot conversions:" << endl;
    for (size_t i = 0; i < rootData.size() && i < static_cast<size_t>(k); i++) {
        cout << rootData[i].value << " (base " << rootData[i].base << ") = " 
             << rootData[i].decimal_value << " (decimal)" << endl;
    }
    
    // Select exactly k roots for polynomial construction
    vector<long long> selectedRoots;
    for (int i = 0; i < k; i++) {
        selectedRoots.push_back(rootData[i].decimal_value);
    }
    
    cout << "\nUsing roots: ";
    for (long long root : selectedRoots) {
        cout << root << " ";
    }
    cout << endl;
    
    // Construct polynomial
    vector<long long> coefficients = constructPolynomial(selectedRoots);
    
    // Output results
    cout << "\nResults:" << endl;
    cout << "========" << endl;
    
    cout << "Polynomial coefficients (highest degree to constant): ";
    for (size_t i = 0; i < coefficients.size(); i++) {
        cout << coefficients[i];
        if (i < coefficients.size() - 1) cout << ", ";
    }
    cout << endl;
    
    displayPolynomial(coefficients);
    
    // Verification
    cout << "\nVerification:" << endl;
    cout << "Degree of polynomial: " << (coefficients.size() - 1) << endl;
    cout << "Number of roots used: " << k << endl;
    
    return 0;
}
