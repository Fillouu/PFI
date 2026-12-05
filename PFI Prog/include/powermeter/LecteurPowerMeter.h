// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#pragma once

#include <array>
#include <cstdint>
#include <cstddef>

#include "SerialPort.h"
#include "powermeter/MesuresPowerMeter.h"

class LecteurPowerMeter
{
public:
    bool ouvrir(const char* chemin);

    void fermer();

    bool estOuvert() const;

    const char* obtenirErreur() const;

    bool lireMesures(MesuresPowerMeter& mesures);

    bool lireMesure(
        TypeMesure type,
        float& valeur
    );

    static std::uint16_t obtenirAdresseRegistre(
        TypeMesure type
    );

    static std::array<unsigned char, 8> construireRequete(
        TypeMesure type
    );

    static bool decoderReponse(
        const unsigned char* trame,
        std::size_t taille,
        float& valeur
    );

private:
    SerialPort port;

    const char* erreur = "";
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA