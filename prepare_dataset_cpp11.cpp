#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

// Temporary record for dataset preparation.
struct Record {
    string id, label, radius, texture, perimeter;
};

vector<string> splitCSV(const string& line) {
    vector<string> fields;
    string field;
    stringstream stream(line);

    while (getline(stream, field, ',')) {
        fields.push_back(field);
    }
    return fields;
}

bool validMeasurement(const string& value) {
    istringstream input(value);
    double number;
    char extra;
    return (input >> number) && !(input >> extra)
           && isfinite(number) && number > 0;
}

void saveCSV(const string& path, const vector<Record>& records) {
    ofstream out(path.c_str());

    if (!out) {
        throw runtime_error("Cannot create " + path
                            + ". Check that the data folder exists.");
    }

    out << "id,radius,texture,perimeter,label\n";

    for (const Record& r : records) {
        out << r.id << ',' << r.radius << ',' << r.texture
            << ',' << r.perimeter << ',' << r.label << '\n';
    }

    out.close();
    if (!out) {
        throw runtime_error("Error writing " + path);
    }
}

void printSummary(const string& name, const vector<Record>& records) {
    int benign = 0, malignant = 0;

    for (const Record& r : records) {
        if (r.label == "B")
            benign++;
        else
            malignant++;
    }

    cout << name << ": " << records.size() << " samples ("
         << benign << " benign, " << malignant << " malignant)\n";
}

int main() {
    try {
        ifstream input("wdbc.data");
        if (!input) {
            throw runtime_error("Place wdbc.data beside this program.");
        }

        vector<Record> benign, malignant;
        set<string> ids;
        string line;
        int lineNumber = 0;

        // Original columns: ID, label, mean radius, mean texture,
        // mean perimeter, followed by 27 other measurements.
        while (getline(input, line)) {
            lineNumber++;

            if (!line.empty() && line.back() == '\r')
                line.pop_back();

            vector<string> f = splitCSV(line);

            if (f.size() != 32 || f[0].empty() ||
                (f[1] != "B" && f[1] != "M") ||
                !validMeasurement(f[2]) ||
                !validMeasurement(f[3]) ||
                !validMeasurement(f[4])) {
                ostringstream message;
                message << "Invalid record on line " << lineNumber;
                throw runtime_error(message.str());
            }

            if (!ids.insert(f[0]).second) {
                throw runtime_error("Duplicate sample ID: " + f[0]);
            }

            Record r = {f[0], f[1], f[2], f[3], f[4]};

            if (r.label == "B")
                benign.push_back(r);
            else
                malignant.push_back(r);
        }

        if (ids.size() != 569 || benign.size() != 357 ||
            malignant.size() != 212) {
            throw runtime_error("Unexpected dataset size or label counts.");
        }

        // Shuffle records using a fixed seed.
        mt19937 rng(42);
        shuffle(benign.begin(), benign.end(), rng);
        shuffle(malignant.begin(), malignant.end(), rng);

        vector<Record> reference, expansion, testing;

        // Select balanced, non-overlapping groups.
        for (int i = 0; i < 40; i++) {
            vector<Record>* destination;

            if (i < 20)
                destination = &reference;
            else if (i < 30)
                destination = &expansion;
            else
                destination = &testing;

            destination->push_back(benign[i]);
            destination->push_back(malignant[i]);
        }

        shuffle(reference.begin(), reference.end(), rng);
        shuffle(expansion.begin(), expansion.end(), rng);
        shuffle(testing.begin(), testing.end(), rng);

        // Do not overwrite existing datasets.
        const string paths[] = {
            "data/reference.csv",
            "data/expansion_pool.csv",
            "data/test.csv"
        };

        for (const string& path : paths) {
            ifstream existing(path.c_str());
            if (existing) {
                throw runtime_error("Output already exists: " + path
                                    + ". Back it up before running again.");
            }
        }

        saveCSV(paths[0], reference);
        saveCSV(paths[1], expansion);
        saveCSV(paths[2], testing);

        cout << "WISCONSIN DIAGNOSTIC DATASET PREPARATION\n";
        cout << "Original samples: " << ids.size() << "\n";
        cout << "Original labels: " << benign.size() << " benign, "
             << malignant.size() << " malignant\n";
        cout << "Validation: selected features and labels valid; unique IDs.\n";
        cout << "Random seed: 42\n\n";

        printSummary("reference.csv", reference);
        printSummary("expansion_pool.csv", expansion);
        printSummary("test.csv", testing);

        cout << "\nTotal selected: "
             << reference.size() + expansion.size() + testing.size()
             << "\nSaved in data/\n";

        return 0;
    }
    catch (const exception& e) {
        cerr << "Error: " << e.what() << '\n';
        return 1;
    }
}
