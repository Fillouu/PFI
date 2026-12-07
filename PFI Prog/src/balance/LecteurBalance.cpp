
#include "balance/LecteurBalance.h"

#include <algorithm>
#include <chrono>

namespace
{
    constexpr std::size_t TAILLE_TRAME = 18;

    constexpr unsigned char STX = 0x02;
    constexpr unsigned char CR = 0x0D;

    constexpr int BAUDS = 9600;

    constexpr int DELAI_REPONSE_MS = 100;
    constexpr int DELAI_SILENCE_MS = 5;
    constexpr int DELAI_LECTURE_MS = 500;

    // Convertit les six caracteres ASCII en nombre.
    bool decoderNombre(
        const unsigned char* donnees,
        std::size_t taille,
        double& valeur)
    {
        valeur = 0.0;

        bool chiffreTrouve = false;

        for (std::size_t i = 0; i < taille; ++i)
        {
            unsigned char c = donnees[i];

            if (c == ' ' && !chiffreTrouve)
                continue;

            if (c < '0' || c > '9')
                return false;

            chiffreTrouve = true;

            valeur = valeur * 10.0 + (c - '0');
        }

        return chiffreTrouve;
    }
}

bool LecteurBalance::connecter(const std::string& port)
{
    deconnecter();

    if (!portSerie_.open(port.c_str(), BAUDS, 'E', 7))
    {
        erreur_ = portSerie_.lastError();
        return false;
    }

    erreur_.clear();

    return true;
}

void LecteurBalance::deconnecter()
{
    portSerie_.close();
    tampon_.clear();
}

bool LecteurBalance::estConnecte() const
{
    return portSerie_.isOpen();
}

std::string LecteurBalance::obtenirErreur() const
{
    return erreur_;
}

unsigned char LecteurBalance::calculerChecksum(
    const unsigned char* donnees,
    std::size_t taille)
{
    unsigned int somme = 0;

    for (std::size_t i = 0; i < taille; ++i)
    {
        somme += donnees[i] & 0x7F;
    }

    return static_cast<unsigned char>(
        (128 - (somme & 0x7F)) & 0x7F
    );
}

bool LecteurBalance::decoderTrame(
    const unsigned char* trame,
    std::size_t taille,
    MesuresBalance& mesures)
{
    mesures = MesuresBalance{};

    if (trame == nullptr || taille != TAILLE_TRAME)
        return false;

    // Verification du debut et de la fin.
    if (trame[0] != STX || trame[16] != CR)
        return false;

    // Verification des caracteres de 7 bits.
    for (std::size_t i = 0; i < taille; ++i)
    {
        if (trame[i] > 0x7F)
            return false;
    }

    // Verification du checksum.
    if (calculerChecksum(trame, 17) != trame[17])
        return false;

    const unsigned char statutA = trame[1];
    const unsigned char statutB = trame[2];

    double facteur = 1.0;

    // Position de la virgule decimale.
    switch (statutA & 0x07)
    {
        case 1:
            facteur = 10.0;
            break;

        case 2:
            facteur = 1.0;
            break;

        case 3:
            facteur = 0.1;
            break;

        case 4:
            facteur = 0.01;
            break;

        case 5:
            facteur = 0.001;
            break;

        default:
            return false;
    }

    // Decodage du statut B.
    mesures.net = (statutB & 0x01) != 0;

    const bool negatif = (statutB & 0x02) != 0;

    mesures.surcapacite = (statutB & 0x04) != 0;
    mesures.mouvement = (statutB & 0x08) != 0;

    mesures.unite = (statutB & 0x10) ? "kg" : "lb";

    // Une mesure en surcapacite ne doit pas
    // etre utilisee pour le dosage.
    if (mesures.surcapacite)
        return true;

    double poidsBrut = 0.0;
    double tareBrute = 0.0;

    if (!decoderNombre(trame + 4, 6, poidsBrut))
        return false;

    if (!decoderNombre(trame + 10, 6, tareBrute))
        return false;

    mesures.poids = poidsBrut * facteur;
    mesures.tare = tareBrute * facteur;

    if (negatif)
        mesures.poids = -mesures.poids;

    mesures.valide = true;

    return true;
}

bool LecteurBalance::lire(MesuresBalance& mesures)
{
    mesures = MesuresBalance{};

    if (!portSerie_.isOpen())
    {
        erreur_ = "Port serie non ouvert";
        return false;
    }

    const auto debut = std::chrono::steady_clock::now();

    while (std::chrono::steady_clock::now() - debut <
           std::chrono::milliseconds(DELAI_LECTURE_MS))
    {
        unsigned char reception[128];

        const int nombreOctets =
            portSerie_.readUntilSilence(
                reception,
                sizeof reception,
                DELAI_REPONSE_MS,
                DELAI_SILENCE_MS
            );

        if (nombreOctets < 0)
        {
            erreur_ = portSerie_.lastError();

            deconnecter();

            return false;
        }

        if (nombreOctets == 0)
            continue;

        tampon_.insert(
            tampon_.end(),
            reception,
            reception + nombreOctets
        );

        bool trameTrouvee = false;

        while (tampon_.size() >= TAILLE_TRAME)
        {
            // Recherche du debut de trame.
            auto position = std::find(
                tampon_.begin(),
                tampon_.end(),
                STX
            );

            tampon_.erase(
                tampon_.begin(),
                position
            );

            if (tampon_.size() < TAILLE_TRAME)
                break;

            MesuresBalance nouvellesMesures;

            if (decoderTrame(
                    tampon_.data(),
                    TAILLE_TRAME,
                    nouvellesMesures))
            {
                mesures = nouvellesMesures;

                tampon_.erase(
                    tampon_.begin(),
                    tampon_.begin() + TAILLE_TRAME
                );

                trameTrouvee = true;
            }
            else
            {
                // Trame invalide : avancer d'un octet
                // pour retrouver la synchronisation.
                tampon_.erase(tampon_.begin());
            }
        }

        if (trameTrouvee)
        {
            erreur_.clear();
            return true;
        }
    }

    erreur_ = "Aucune trame valide recue de la balance";

    return false;
}
