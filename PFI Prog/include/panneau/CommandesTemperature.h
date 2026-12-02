
#pragma once

#include "panneau/InterfacePanneau.h"
#include "panneau/RegulationTemperature.h"

bool fermerCommandesTemperature(
    InterfacePanneau& panneau
);

bool appliquerCommandesTemperature(
    InterfacePanneau& panneau,
    const CommandesTemperature& commandes
);

