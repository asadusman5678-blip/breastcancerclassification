#include "../include/BreastCancerSample.h"

BreastCancerSample::BreastCancerSample()
    : Sample(), radius(0), texture(0), perimeter(0), label('?') {}

BreastCancerSample::BreastCancerSample(string id, double r, double t, double p, char l)
    : Sample(id), radius(r), texture(t), perimeter(p), label(l) {}

void BreastCancerSample::setRadius(double r)    { radius = r; }
void BreastCancerSample::setTexture(double t)   { texture = t; }
void BreastCancerSample::setPerimeter(double p) { perimeter = p; }
void BreastCancerSample::setLabel(char l)       { label = l; }

double BreastCancerSample::getRadius() const    { return radius; }
double BreastCancerSample::getTexture() const   { return texture; }
double BreastCancerSample::getPerimeter() const { return perimeter; }
char BreastCancerSample::getLabel() const       { return label; }

ostream& operator<<(ostream& out, const BreastCancerSample& s) {
    out << "ID " << s.getID() << " | radius " << s.radius
        << " | texture " << s.texture << " | perimeter " << s.perimeter
        << " | label " << s.label;
    return out;
}
