// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
#pragma once
#include <memory>
#include "panneau/InterfacePanneau.h"
#include "panneau/ControlePanneau.h"
#include "panneau/RegulationBassins.h"

void afficherAideConsole();
void traiterLigneConsole(const std::string& ligne, RegulationBassins& regulation);
class ConsoleInteractive
{
public:
    ConsoleInteractive();
    ~ConsoleInteractive();
    void restaurer();
    void lire(RegulationBassins& regulation);
    void afficher(const PanelReading& lecture, const ControlePanneau& controle,
                  double pidGB, double pidPB, bool pompe, bool alarmeGB,
                  bool alarmePB, bool alarmeVerrouillee, int seuilGB, int seuilPB,
                  int arriveeEC, int arriveeEF);
private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
