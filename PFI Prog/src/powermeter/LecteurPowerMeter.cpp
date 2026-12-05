// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "powermeter/LecteurPowerMeter.h"
#include "Elkor.h"

#include <stdexcept>
#include <cstring>
#include <cmath>
#include <limits>

std::uint16_t LecteurPowerMeter::obtenirAdresseRegistre(
    TypeMesure type)
{
    switch (type)
    {
        case TypeMesure::VAN:
            return ADD_REG_VOLTAGE_A_N;

        case TypeMesure::VBN:
            return ADD_REG_VOLTAGE_B_N;

        case TypeMesure::VAB:
            return ADD_REG_VOLTAGE_A_B;

        case TypeMesure::IA:
            return ADD_REG_COURANT_A;

        case TypeMesure::IB:
            return ADD_REG_COURANT_B;

        case TypeMesure::KW:
            return ADD_REG_TOTAL_REAL_POWER;

        case TypeMesure::FP:
            return ADD_POWER_FACTOR_A;

        case TypeMesure::KWH:
            return ADD_REG_TOTAL_ENERGY_CONSUMPTION;
    }

    throw std::invalid_argument("Type de mesure invalide");
}

std::array<unsigned char, 8>
LecteurPowerMeter::construireRequete(TypeMesure type)
{
    const std::uint16_t adresse =
        obtenirAdresseRegistre(type);

    std::array<unsigned char, 8> trame{};

    trame[0] = ELKOR_ADDR;
    trame[1] = 0x03;

    trame[2] = (adresse >> 8) & 0xFF;
    trame[3] = adresse & 0xFF;

    trame[4] = 0x00;
    trame[5] = 0x02;

    const unsigned int crc =
        calculerCRC(trame.data(), 6);

    trame[6] = (crc >> 8) & 0xFF;
    trame[7] = crc & 0xFF;

    return trame;
}

bool LecteurPowerMeter::decoderReponse(
    const unsigned char* trame,
    std::size_t taille,
    float& valeur)
{
    // Verification de la longueur.
    if (trame == nullptr || taille != 9)
    {
        return false;
    }

    // Verification de l'adresse et de la fonction.
    if (trame[0] != ELKOR_ADDR ||
        trame[1] != 0x03 ||
        trame[2] != 0x04)
    {
        return false;
    }

    // Verification du CRC.
    std::array<unsigned char, 7> donnees{};

    std::memcpy(donnees.data(), trame, 7);

    const unsigned int crc =
        calculerCRC(donnees.data(), 7);

    if (trame[7] != ((crc >> 8) & 0xFF) ||
        trame[8] != (crc & 0xFF))
    {
        return false;
    }

    // Reconstruction des 32 bits de la mesure.
    const std::uint32_t bits =
        (static_cast<std::uint32_t>(trame[3]) << 24) |
        (static_cast<std::uint32_t>(trame[4]) << 16) |
        (static_cast<std::uint32_t>(trame[5]) << 8) |
         static_cast<std::uint32_t>(trame[6]);

    static_assert(sizeof(float) == 4,
        "Un float doit contenir 32 bits");

    static_assert(std::numeric_limits<float>::is_iec559,
        "Le format IEEE 754 est requis");

    float mesure = 0.0f;

    std::memcpy(&mesure, &bits, sizeof(mesure));

    // Rejeter les valeurs NaN et infinies.
    if (!std::isfinite(mesure))
    {
        return false;
    }

    valeur = mesure;

    return true;
}

bool LecteurPowerMeter::ouvrir(const char* chemin)
{
    erreur = "";

    if (!port.open(chemin, 9600, 'N'))
    {
        erreur = port.lastError();
        return false;
    }

    return true;
}

void LecteurPowerMeter::fermer()
{
    port.close();
}

bool LecteurPowerMeter::estOuvert() const
{
    return port.isOpen();
}

const char* LecteurPowerMeter::obtenirErreur() const
{
    return erreur;
}

bool LecteurPowerMeter::lireMesure(
    TypeMesure type,
    float& valeur)
{
    erreur = "";

    if (!port.isOpen())
    {
        erreur = "Port serie ferme";
        return false;
    }

    const auto requete = construireRequete(type);

    // Supprimer les anciennes donnees recues.
    if (!port.flushInput())
    {
        erreur = port.lastError();
        return false;
    }

    // Envoyer la requete Modbus.
    if (!port.write(requete.data(), requete.size()))
    {
        erreur = port.lastError();
        return false;
    }

    // Recevoir la reponse Modbus.
    std::array<unsigned char, 256> reponse{};

    const int taille = port.readUntilSilence(
        reponse.data(),
        reponse.size(),
        200,
        5
    );

    if (taille < 0)
    {
        erreur = port.lastError();
        return false;
    }

    if (taille == 0)
    {
        erreur = "Aucune reponse du Power Meter";
        return false;
    }

    if (!decoderReponse(
        reponse.data(),
        static_cast<std::size_t>(taille),
        valeur))
    {
        erreur = "Reponse Modbus invalide";
        return false;
    }

    return true;
}

bool LecteurPowerMeter::lireMesures(
    MesuresPowerMeter& mesures)
{
    MesuresPowerMeter nouvellesMesures;

    // Lecture des tensions.
    if (!lireMesure(TypeMesure::VAN, nouvellesMesures.van) ||
        !lireMesure(TypeMesure::VBN, nouvellesMesures.vbn) ||
        !lireMesure(TypeMesure::VAB, nouvellesMesures.vab))
    {
        mesures.valide = false;
        return false;
    }

    // Lecture des courants.
    if (!lireMesure(TypeMesure::IA, nouvellesMesures.ia) ||
        !lireMesure(TypeMesure::IB, nouvellesMesures.ib))
    {
        mesures.valide = false;
        return false;
    }

    // Lecture de la puissance, du facteur de puissance
    // et de l'energie consommee.
    if (!lireMesure(TypeMesure::KW, nouvellesMesures.kw) ||
        !lireMesure(TypeMesure::FP, nouvellesMesures.fp) ||
        !lireMesure(TypeMesure::KWH, nouvellesMesures.kwh))
    {
        mesures.valide = false;
        return false;
    }

    // Toutes les mesures ont ete recues correctement.
    nouvellesMesures.valide = true;

    mesures = nouvellesMesures;

    return true;
}
// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA