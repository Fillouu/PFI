// DEBUT DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA

#include "commun/ClientMqtt.h"

#include <iostream>

ClientMqtt::ClientMqtt(const std::string& identifiant)
    : client(nullptr), connecte(false)
{
    mosquitto_lib_init();

    client = mosquitto_new(identifiant.c_str(), true, nullptr);

    if (client != nullptr)
    {
        mosquitto_user_data_set(client, this);

        mosquitto_connect_callback_set(
            client,
            ClientMqtt::connexionEtablie
        );

        mosquitto_disconnect_callback_set(
            client,
            ClientMqtt::perteConnexion
        );

        mosquitto_message_callback_set(
            client,
            ClientMqtt::receptionMessage
        );
    }

    if (client == nullptr)
    {
        std::cerr << "Erreur creation client MQTT." << std::endl;
    }
}

ClientMqtt::~ClientMqtt()
{
    deconnecter();

    if (client != nullptr)
    {
        mosquitto_destroy(client);
    }

    mosquitto_lib_cleanup();
}

bool ClientMqtt::connecter(const std::string& adresse, int port)
{
    if (client == nullptr)
    {
        return false;
    }

    liaisonPerdue.store(true);

    int resultat = mosquitto_connect(
        client,
        adresse.c_str(),
        port,
        60
    );

    if (resultat != MOSQ_ERR_SUCCESS)
    {
        std::cerr << "Erreur MQTT : "
                  << mosquitto_strerror(resultat)
                  << std::endl;

        return false;
    }

    resultat = mosquitto_loop_start(client);

    if (resultat != MOSQ_ERR_SUCCESS)
    {
        std::cerr << "Erreur boucle MQTT : "
                  << mosquitto_strerror(resultat)
                  << std::endl;

        mosquitto_disconnect(client);
        return false;
    }

    connecte = true;

    std::cout << "Connexion MQTT demarree." << std::endl;

    return true;
}

bool ClientMqtt::publier(const std::string& topic,
                         const std::string& message,
                         bool retained)
{
    if (!estConnecte() || client == nullptr)
    {
        return false;
    }

    int resultat = mosquitto_publish(
        client,
        nullptr,
        topic.c_str(),
        static_cast<int>(message.size()),
        message.c_str(),
        retained ? 1 : 0,
        retained
    );

    return resultat == MOSQ_ERR_SUCCESS;
}

void ClientMqtt::deconnecter()
{
    if (connecte && client != nullptr)
    {
        mosquitto_disconnect(client);
        mosquitto_loop_stop(client, false);

        connecte = false;
    }
}

bool ClientMqtt::estConnecte() const
{
    return connecte && !liaisonPerdue.load();
}

bool ClientMqtt::abonner(const std::string& topic)
{
    if (client == nullptr || !connecte)
    {
        return false;
    }

    int resultat = mosquitto_subscribe(
        client,
        nullptr,
        topic.c_str(),
        0
    );

    return resultat == MOSQ_ERR_SUCCESS;
}

void ClientMqtt::definirGestionnaire(
    GestionnaireMessage gestionnaire)
{
    gestionnaireMessage = gestionnaire;
}

void ClientMqtt::receptionMessage(
    struct mosquitto*,
    void* contexte,
    const struct mosquitto_message* message)
{
    if (contexte == nullptr || message == nullptr ||
        message->topic == nullptr)
    {
        return;
    }

    ClientMqtt* mqtt = static_cast<ClientMqtt*>(contexte);

    std::string topic(message->topic);

    std::string contenu;

    if (message->payload != nullptr && message->payloadlen > 0)
    {
        contenu.assign(
            static_cast<const char*>(message->payload),
            static_cast<std::size_t>(message->payloadlen)
        );
    }

    if (mqtt->gestionnaireMessage != nullptr)
    {
        mqtt->gestionnaireMessage(topic, contenu);
    }
}

void ClientMqtt::perteConnexion(
    struct mosquitto*,
    void* contexte,
    int code)
{
    if (code != 0 && contexte)
    {
        static_cast<ClientMqtt*>(contexte)
            ->liaisonPerdue.store(true);
    }
}

void ClientMqtt::connexionEtablie(
    struct mosquitto*,
    void* contexte,
    int code)
{
    if (contexte != nullptr)
    {
        ClientMqtt* mqtt =
            static_cast<ClientMqtt*>(contexte);

        mqtt->liaisonPerdue.store(code != 0);
    }
}

// FIN DU FICHIER CONTENANT DES MODIFICATIONS AVEC L'AIDE D'UNE IA