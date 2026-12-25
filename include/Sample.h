#ifndef SAMPLE_H
#define SAMPLE_H

#include <string>
using namespace std;

class Sample {
private:
    string id;

public:
    Sample();
    Sample(string sampleID);

    void setID(string sampleID);
    string getID() const;
};

#endif
