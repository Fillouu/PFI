#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "SerialPort.h"
#include "balance/MesuresBalance.h"

class LecteurBalance
{
public:
    bool connecter(const std::string& port);
    void deconnecter();

    bool estConnecte() const;

    bool lire(MesuresBalance& mesures);

    std::string obtenirErreur() const;

    static bool decoderTrame(
        const unsigned char* trame,
        std::size_t taille,
        MesuresBalance& mesures
    );

    static unsigned char calculerChecksum(
        const unsigned char* donnees,
        std::size_t taille
    );

private:
    SerialPort portSerie_;

    std::vector<unsigned char> tampon_;

    std::string erreur_;
};
