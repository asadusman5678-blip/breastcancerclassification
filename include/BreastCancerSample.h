#ifndef BREASTCANCERSAMPLE_H
#define BREASTCANCERSAMPLE_H

#include <iostream>
#include "Sample.h"

class BreastCancerSample : public Sample {   // inheritance
private:
    double radius;
    double texture;
    double perimeter;
    char label;              // 'B', 'M' or '?' (not yet known)

public:
    BreastCancerSample();
    BreastCancerSample(string id, double r, double t, double p, char l);

    void setRadius(double r);
    void setTexture(double t);
    void setPerimeter(double p);
    void setLabel(char l);

    double getRadius() const;
    double getTexture() const;
    double getPerimeter() const;
    char getLabel() const;

    friend ostream& operator<<(ostream& out, const BreastCancerSample& s);
};

#endif
