#ifndef VERIFICATIONMANAGER_H
#define VERIFICATIONMANAGER_H

#include "Dataset.h"

class VerificationManager {
private:
    Dataset& reference;        // the growing dataset
    Dataset pending;           // classified, waiting for a verified label
    Dataset blocked;           // test samples: must never be added
    string referencePath, pendingPath, historyPath;

public:
    VerificationManager(Dataset& ref, const string& refPath,
                        const string& pendPath, const string& histPath);
    bool protect(const string& testPath);
    bool addPending(const BreastCancerSample& s, char predicted);
    bool verify(const string& id, char actual, const string& source);
    const Dataset& getPending() const;
};

#endif
