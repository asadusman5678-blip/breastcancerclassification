#include <cstdlib>
#include <iostream>
#include <sstream>
#include "../include/KNNClassifier.h"
#include "../include/VerificationManager.h"
#include "../include/Experiment.h"
#include "../include/WebServer.h"

using namespace std;

static string ask(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) exit(0);        // input closed
    return line;
}

static double askNumber(const string& prompt) {
    while (true) {
        istringstream in(ask(prompt));
        double value;
        char extra;
        if (in >> value && !(in >> extra) && value > 0) return value;
        cout << "Enter a positive number.\n";
    }
}

static const char* name(char label) {
    return label == 'M' ? "Malignant" : "Benign";
}

static void classify(const BreastCancerSample& s, const Dataset& data,
                     KNNClassifier& knn, VerificationManager& manager) {
    Result r = knn.classify(s, data);
    cout << "\nNearest neighbours:\n";
    for (size_t i = 0; i < r.neighbours.size(); i++)
        cout << "  " << data.get(r.neighbours[i].index)
             << " | distance " << r.neighbours[i].distance << '\n';
    cout << "Votes: " << r.benignVotes << " benign, "
         << r.malignantVotes << " malignant\n"
         << "Prediction: " << name(r.label) << '\n';
    if (r.disagreement) cout << "REVIEW: neighbours disagree.\n";
    if (r.distant) cout << "REVIEW: sample is far from the reference data.\n";
    cout << "(Educational use only, not a diagnosis.)\n";

    if (manager.addPending(s, r.label))
        cout << "Saved as pending verification.\n";
    else
        cout << "Not added to pending (ID already used, or a test sample).\n";
}

int main() {
    const string workingPath = "data/working.csv";
    Dataset data, pool;

    // Work on a copy so the original 40 samples stay unchanged
    if (!data.load(workingPath)) {
        if (!data.load("data/reference.csv") || !data.save(workingPath)) {
            cout << "Cannot set up data. Run the program from the project folder.\n";
            return 1;
        }
    }
    VerificationManager manager(data, workingPath, "data/pending.csv",
                                "data/history.csv");
    if (data.size() < 4 || !pool.load("data/expansion_pool.csv")
            || !manager.protect("data/test.csv")) {
        cout << "A data file is missing or too small.\n";
        return 1;
    }
    KNNClassifier knn;

    while (true) {
        cout << "\n=== Breast Cancer Classification (" << data.size()
             << " reference samples) ===\n"
             << "1. Classify a new sample\n2. Classify a sample from the expansion pool\n"
             << "3. Verify a pending sample\n4. Show reference data\n"
             << "5. Run experiments\n6. Start web interface\n0. Exit\n";
        string choice = ask("Choice: ");

        if (choice == "0") break;
        else if (choice == "1") {
            string id = ask("Sample ID: ");
            if (id.empty() || id.find_first_of(", \t") != string::npos) {
                cout << "ID cannot be empty or contain spaces or commas.\n";
                continue;
            }
            double r = askNumber("Mean radius: ");
            double t = askNumber("Mean texture: ");
            double p = askNumber("Mean perimeter: ");
            classify(BreastCancerSample(id, r, t, p, '?'), data, knn, manager);
        } else if (choice == "2") {
            cout << "Unused pool IDs:";
            for (int i = 0; i < pool.size(); i++)
                if (data.find(pool.get(i).getID()) < 0)
                    cout << ' ' << pool.get(i).getID();
            cout << '\n';
            int i = pool.find(ask("Sample ID: "));
            if (i < 0) { cout << "ID not found.\n"; continue; }
            BreastCancerSample s = pool.get(i);
            s.setLabel('?');                  // hide the true label
            classify(s, data, knn, manager);
        } else if (choice == "3") {
            const Dataset& waiting = manager.getPending();
            if (waiting.size() == 0) { cout << "Nothing pending.\n"; continue; }
            for (int i = 0; i < waiting.size(); i++)
                cout << "  " << waiting.get(i).getID() << " (predicted "
                     << name(waiting.get(i).getLabel()) << ")\n";
            string id = ask("ID to verify: ");
            if (waiting.find(id) < 0) { cout << "ID not found.\n"; continue; }
            char actual = '?';
            string source;
            int i = pool.find(id);
            if (i >= 0) {
                actual = pool.get(i).getLabel();
                source = "expansion_pool record";
                cout << "Recorded label: " << name(actual) << '\n';
                if (ask("Add to reference data? (y/n): ") != "y") continue;
            } else {
                string answer = ask("Verified label (B/M, blank to cancel): ");
                if (answer == "B" || answer == "b") actual = 'B';
                else if (answer == "M" || answer == "m") actual = 'M';
                else continue;
                source = ask("Who or what verified it: ");
            }
            cout << (manager.verify(id, actual, source)
                     ? "Added to reference data.\n" : "Not added.\n");
        } else if (choice == "4") {
            for (int i = 0; i < data.size(); i++) cout << data.get(i) << '\n';
        } else if (choice == "5") {
            if (!runExperiments()) cout << "Could not read the data files.\n";
        } else if (choice == "6") {
            if (!runWebServer(data, manager))
                cout << "Could not start (is port 8080 in use?).\n";
        } else cout << "Invalid choice.\n";
    }
    return 0;
}
