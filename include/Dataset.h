#ifndef DATASET_H
#define DATASET_H

#include <vector>
#include "BreastCancerSample.h"

class Dataset {
private:
    vector<BreastCancerSample> samples;   // composition

public:
    bool load(const string& path);        // false if the file cannot be read
    bool save(const string& path) const;
    void add(const BreastCancerSample& s);
    bool remove(const string& id);
    int find(const string& id) const;     // index, or -1
    int size() const;
    const BreastCancerSample& get(int i) const;
};

#endif
