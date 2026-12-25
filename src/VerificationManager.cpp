#include <fstream>
#include "../include/VerificationManager.h"

VerificationManager::VerificationManager(Dataset& ref, const string& refPath,
        const string& pendPath, const string& histPath)
    : reference(ref), referencePath(refPath),
      pendingPath(pendPath), historyPath(histPath) {
    pending.load(pendingPath);               // may not exist yet
}

bool VerificationManager::protect(const string& testPath) {
    return blocked.load(testPath);
}

// The pending label stores the PREDICTION until it is verified
bool VerificationManager::addPending(const BreastCancerSample& s, char predicted) {
    string id = s.getID();
    if (reference.find(id) >= 0 || blocked.find(id) >= 0 || pending.find(id) >= 0)
        return false;
    BreastCancerSample copy = s;
    copy.setLabel(predicted);
    pending.add(copy);
    return pending.save(pendingPath);
}

bool VerificationManager::verify(const string& id, char actual, const string& source) {
    int i = pending.find(id);
    if (i < 0 || (actual != 'B' && actual != 'M') || source.empty()) return false;

    BreastCancerSample s = pending.get(i);
    char predicted = s.getLabel();
    s.setLabel(actual);

    Dataset updated = reference;
    updated.add(s);
    if (!updated.save(referencePath)) return false;
    reference = updated;
    pending.remove(id);
    pending.save(pendingPath);

    bool isNew = !ifstream(historyPath.c_str());
    ofstream log(historyPath.c_str(), ios::app);
    if (isNew) log << "id,predicted,verified,corrected,source\n";
    string clean = source;
    for (size_t k = 0; k < clean.size(); k++)
        if (clean[k] == ',') clean[k] = ';';
    log << id << ',' << predicted << ',' << actual << ','
        << (predicted == actual ? "no" : "yes") << ',' << clean << '\n';
    return true;
}

const Dataset& VerificationManager::getPending() const { return pending; }
