#ifndef WEBSERVER_H
#define WEBSERVER_H

#include "KNNClassifier.h"
#include "VerificationManager.h"

// Serves http://localhost:8080 until "Stop server" is clicked
bool runWebServer(Dataset& data, VerificationManager& manager);

#endif
