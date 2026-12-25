#include <algorithm>
#include <iostream>
#include <random>
#include "../include/Experiment.h"
#include "../include/KNNClassifier.h"

struct Score { int tp, tn, fp, fn, flagged; };   // positive = malignant

static Score evaluate(const Dataset& train, const Dataset& test) {
    KNNClassifier knn;
    Score s = {0, 0, 0, 0, 0};
    for (int i = 0; i < test.size(); i++) {
        Result r = knn.classify(test.get(i), train);
        bool actual = test.get(i).getLabel() == 'M';
        bool predicted = r.label == 'M';
        if (actual && predicted) s.tp++;
        else if (actual) s.fn++;
        else if (predicted) s.fp++;
        else s.tn++;
        if (r.needsReview()) s.flagged++;
    }
    return s;
}

static void report(const char* title, int size, const Score& s) {
    int total = s.tp + s.tn + s.fp + s.fn;
    cout << '\n' << title << " (" << size << " reference samples)\n"
         << "  Correct: " << s.tp + s.tn << "/" << total
         << "  Accuracy: " << 100.0 * (s.tp + s.tn) / total << "%\n"
         << "  Flagged for review: " << s.flagged << '\n'
         << "                 predicted M   predicted B\n"
         << "  actual M            " << s.tp << "             " << s.fn << '\n'
         << "  actual B            " << s.fp << "             " << s.tn << '\n';
}

static void shuffleOrder(vector<int>& order, mt19937& rng) {
    for (size_t i = order.size() - 1; i > 0; i--)
        swap(order[i], order[rng() % (i + 1)]);
}

bool runExperiments() {
    Dataset reference, pool, test;
    if (!reference.load("data/reference.csv") || !pool.load("data/expansion_pool.csv")
            || !test.load("data/test.csv") || reference.size() < 4
            || pool.size() == 0 || test.size() == 0)
        return false;

    // Experiment 3 uses the pool samples the baseline model is unsure about
    KNNClassifier knn;
    Dataset uncertain = reference;
    for (int i = 0; i < pool.size(); i++)
        if (knn.classify(pool.get(i), reference).needsReview())
            uncertain.add(pool.get(i));
    int added = uncertain.size() - reference.size();

    vector<int> order;
    for (int i = 0; i < pool.size(); i++) order.push_back(i);
    mt19937 rng(42);
    double sum = 0;
    Dataset firstRandom;
    for (int trial = 0; trial < 100; trial++) {
        shuffleOrder(order, rng);
        Dataset random = reference;
        for (int i = 0; i < added; i++) random.add(pool.get(order[i]));
        if (trial == 0) firstRandom = random;
        Score s = evaluate(random, test);
        sum += 100.0 * (s.tp + s.tn) / test.size();
    }

    report("Experiment 1: baseline", reference.size(), evaluate(reference, test));
    report("Experiment 2: random expansion", firstRandom.size(),
           evaluate(firstRandom, test));
    cout << "  Average accuracy of 100 random selections: " << sum / 100 << "%\n";
    report("Experiment 3: uncertain samples added", uncertain.size(),
           evaluate(uncertain, test));
    return true;
}
