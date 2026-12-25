#include <algorithm>
#include <cmath>
#include "../include/KNNClassifier.h"

static bool closer(const Neighbour& a, const Neighbour& b) {
    return a.distance < b.distance;
}

static double feature(const BreastCancerSample& s, int f) {
    if (f == 0) return s.getRadius();
    if (f == 1) return s.getTexture();
    return s.getPerimeter();
}

void KNNClassifier::fit(const Dataset& data) {
    for (int f = 0; f < 3; f++) {
        double mn = feature(data.get(0), f), mx = mn;
        for (int i = 1; i < data.size(); i++) {
            mn = min(mn, feature(data.get(i), f));
            mx = max(mx, feature(data.get(i), f));
        }
        low[f] = mn;
        range[f] = (mx > mn) ? mx - mn : 1;
    }
}

double KNNClassifier::distance(const BreastCancerSample& a,
                               const BreastCancerSample& b) const {
    double sum = 0;
    for (int f = 0; f < 3; f++) {
        double d = (feature(a, f) - low[f]) / range[f]
                 - (feature(b, f) - low[f]) / range[f];
        sum += d * d;
    }
    return sqrt(sum);
}

vector<Neighbour> KNNClassifier::nearest(const BreastCancerSample& s,
                                         const Dataset& data, int skip) const {
    vector<Neighbour> all;
    for (int i = 0; i < data.size(); i++) {
        if (i == skip) continue;
        Neighbour n = { distance(s, data.get(i)), i };
        all.push_back(n);
    }
    sort(all.begin(), all.end(), closer);
    all.resize(K);
    return all;
}

double KNNClassifier::average(const vector<Neighbour>& n) {
    double sum = 0;
    for (size_t i = 0; i < n.size(); i++) sum += n[i].distance;
    return sum / n.size();
}

// "Far" = farther than what 95% of reference samples see from their own neighbours
double KNNClassifier::farLimit(const Dataset& data) const {
    vector<double> values;
    for (int i = 0; i < data.size(); i++)
        values.push_back(average(nearest(data.get(i), data, i)));
    sort(values.begin(), values.end());
    return values[static_cast<size_t>(0.95 * (values.size() - 1))];
}

Result KNNClassifier::classify(const BreastCancerSample& s, const Dataset& data) {
    fit(data);
    Result r;
    r.neighbours = nearest(s, data, -1);
    r.benignVotes = r.malignantVotes = 0;
    for (int i = 0; i < K; i++) {
        if (data.get(r.neighbours[i].index).getLabel() == 'M') r.malignantVotes++;
        else r.benignVotes++;
    }
    r.label = (r.malignantVotes > r.benignVotes) ? 'M' : 'B';
    r.disagreement = r.benignVotes > 0 && r.malignantVotes > 0;
    r.distant = average(r.neighbours) > farLimit(data);
    return r;
}
