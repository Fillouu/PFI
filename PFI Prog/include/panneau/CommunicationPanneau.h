// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA
#pragma once
#include <map>
#include <string>
#include "commun/ClientMqtt.h"
#include "panneau/InterfacePanneau.h"
#include "panneau/ControlePanneau.h"

void traiterCommandeMqtt(const std::string& topic, const std::string& message);

class PublicationPanneau
{
public:
    explicit PublicationPanneau(ClientMqtt& client) : mqtt(client) {}
    bool operator()(const std::string& topic, const std::string& valeur);
private:
    ClientMqtt& mqtt;
    std::map<std::string, std::string> derniersEtats;
};

void publierMesures(PublicationPanneau& publierEtat,const PanelReading& lecture,const ControlePanneau& controle,
    bool pompeAppliquee,int arriveeEC,int arriveeEF
);

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA