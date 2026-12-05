// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

// Identification de la mesure demandee au Power Meter.
enum class TypeMesure
{
    VAN,
    VBN,
    VAB,
    IA,
    IB,
    KW,
    FP,
    KWH
};

// Structure contenant les mesures du Power Meter.
struct MesuresPowerMeter
{
    float van = 0.0f;
    float vbn = 0.0f;
    float vab = 0.0f;

    float ia = 0.0f;
    float ib = 0.0f;

    float kw = 0.0f;
    float fp = 0.0f;
    float kwh = 0.0f;

    bool valide = false;
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA