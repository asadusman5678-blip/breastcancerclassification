#ifndef KNNCLASSIFIER_H
#define KNNCLASSIFIER_H

#include <vector>
#include "Dataset.h"

struct Neighbour {
    double distance;
    int index;               // position in the dataset
};

struct Result {
    char label;
    int benignVotes, malignantVotes;
    bool disagreement;       // vote was not unanimous
    bool distant;            // neighbours are unusually far away
    vector<Neighbour> neighbours;
    bool needsReview() const { return disagreement || distant; }
};

class KNNClassifier {
private:
    static const int K = 3;
    double low[3], range[3];                 // min-max scaling

    void fit(const Dataset& data);
    double distance(const BreastCancerSample& a, const BreastCancerSample& b) const;
    vector<Neighbour> nearest(const BreastCancerSample& s, const Dataset& data,
                              int skip) const;
    static double average(const vector<Neighbour>& n);
    double farLimit(const Dataset& data) const;

public:
    // data must contain at least 4 samples
    Result classify(const BreastCancerSample& s, const Dataset& data);
};

#endif
