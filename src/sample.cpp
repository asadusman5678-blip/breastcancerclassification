#include "../include/Sample.h"

Sample::Sample() {
    id = "";
}

Sample::Sample(string sampleID) {
    id = sampleID;
}

void Sample::setID(string sampleID) {
    id = sampleID;
}

string Sample::getID() const {
    return id;
}
