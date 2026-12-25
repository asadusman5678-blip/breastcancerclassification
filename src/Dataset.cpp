#include <fstream>
#include <sstream>
#include "../include/Dataset.h"

bool Dataset::load(const string& path) {
    ifstream in(path.c_str());
    if (!in) return false;
    samples.clear();

    string line;
    getline(in, line);                     // skip header
    while (getline(in, line)) {
        for (size_t i = 0; i < line.size(); i++)
            if (line[i] == ',' || line[i] == '\r') line[i] = ' ';

        istringstream row(line);
        string id;
        double r, t, p;
        char label;
        if (row >> id >> r >> t >> p >> label)   // bad rows are skipped
            add(BreastCancerSample(id, r, t, p, label));
    }
    return true;
}

bool Dataset::save(const string& path) const {
    ofstream out(path.c_str());
    if (!out) return false;
    out.precision(10);
    out << "id,radius,texture,perimeter,label\n";
    for (int i = 0; i < size(); i++) {
        const BreastCancerSample& s = samples[i];
        out << s.getID() << ',' << s.getRadius() << ',' << s.getTexture() << ','
            << s.getPerimeter() << ',' << s.getLabel() << '\n';
    }
    out.close();
    return !out.fail();
}

void Dataset::add(const BreastCancerSample& s) { samples.push_back(s); }

bool Dataset::remove(const string& id) {
    int i = find(id);
    if (i < 0) return false;
    samples.erase(samples.begin() + i);
    return true;
}

int Dataset::find(const string& id) const {
    for (int i = 0; i < size(); i++)
        if (samples[i].getID() == id) return i;
    return -1;
}

int Dataset::size() const { return static_cast<int>(samples.size()); }
const BreastCancerSample& Dataset::get(int i) const { return samples[i]; }
