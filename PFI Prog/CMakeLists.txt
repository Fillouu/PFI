
cmake_minimum_required(VERSION 3.7.2)

project(PFI_Programmation_Temps_Reel LANGUAGES CXX)

# ========================================
# Configuration du compilateur C++17
# Compatible avec CMake 3.7.2
# ========================================

if(NOT CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang|AppleClang")
    message(FATAL_ERROR
        "Ce projet demande GCC ou Clang avec C++17 sur Linux, WSL ou Raspberry Pi."
    )
endif()

include(CheckCXXCompilerFlag)

check_cxx_compiler_flag(
    "-std=c++17"
    COMPILER_SUPPORTS_CXX17
)

if(NOT COMPILER_SUPPORTS_CXX17)
    message(FATAL_ERROR
        "Compilateur trop ancien : C++17 non pris en charge."
    )
endif()

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++17")

# ========================================
# Bibliotheques systeme
# ========================================

find_package(Threads REQUIRED)

find_path(
    MOSQUITTO_INCLUDE_DIR
    NAMES mosquitto.h
)

find_library(
    MOSQUITTO_LIB
    NAMES mosquitto
)

if(NOT MOSQUITTO_INCLUDE_DIR OR NOT MOSQUITTO_LIB)
    message(FATAL_ERROR
        "Bibliotheque Mosquitto introuvable. Installer libmosquitto-dev."
    )
endif()

# ========================================
# Bibliotheque du professeur
# ========================================

add_library(bibliotheque_panneau
    bibliotheque/Panneau.cpp
    bibliotheque/SerialPort.cpp
    bibliotheque/Mutex.cpp
    bibliotheque/Thread.cpp
)

target_include_directories(bibliotheque_panneau PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/bibliotheque
)

target_link_libraries(bibliotheque_panneau PUBLIC
    Threads::Threads
)

# ========================================
# Interface du panneau RAM
# ========================================

add_library(interface_panneau
    src/panneau/InterfacePanneau.cpp
)

target_include_directories(interface_panneau PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(interface_panneau PUBLIC
    bibliotheque_panneau
)

# ========================================
# Controle du panneau RAM
# ========================================

add_library(controle_panneau
    src/panneau/ControlePanneau.cpp
)

target_include_directories(controle_panneau PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# ========================================
# Client MQTT
# ========================================

add_library(client_mqtt
    src/commun/ClientMqtt.cpp
)

target_include_directories(client_mqtt PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${MOSQUITTO_INCLUDE_DIR}
)

target_link_libraries(client_mqtt PUBLIC
    ${MOSQUITTO_LIB}
)

# ========================================
# Regulation PID des bassins
# ========================================

add_library(regulation_bassins
    src/panneau/Pid.cpp
    src/panneau/RegulationBassins.cpp
    src/panneau/RegulationTemperature.cpp
)

target_include_directories(regulation_bassins PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# ========================================
# Programme principal du panneau RAM
# ========================================

add_executable(panneau_ram
    src/panneau/main.cpp
    src/panneau/ApplicationPanneau.cpp
    src/panneau/GestionSecurites.cpp
    src/panneau/CommandesManuelles.cpp
    src/panneau/CommandesAutomatiques.cpp
    src/panneau/CommandesTemperature.cpp
    src/panneau/ConsolePanneau.cpp
    src/panneau/CommunicationPanneau.cpp
    src/panneau/DemandesPanneau.cpp
    src/panneau/HistoriquePid.cpp
    src/panneau/GestionAlarmes.cpp
)

target_link_libraries(panneau_ram PRIVATE
    interface_panneau
    client_mqtt
    controle_panneau
    regulation_bassins
    Threads::Threads
)

# Autorisation thermique permanente du panneau reel.
# Activer uniquement apres validation des protections physiques.
option(PFI_THERMIQUE_VALIDEE
    "Autoriser la regulation thermique du panneau reel"
    OFF
)

if(PFI_THERMIQUE_VALIDEE)
    target_compile_definitions(panneau_ram PRIVATE
        PFI_THERMIQUE_VALIDEE=1
    )
endif()

# ========================================
# Bibliotheque du Power Meter
# ========================================

add_library(lecteur_powermeter
    src/powermeter/LecteurPowerMeter.cpp
    bibliotheque/Elkor.cpp
)

target_include_directories(lecteur_powermeter PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/bibliotheque
)

target_link_libraries(lecteur_powermeter PUBLIC
    bibliotheque_panneau
)

# ========================================
# Programme principal du Power Meter
# ========================================

add_executable(powermeter
    src/powermeter/main.cpp
    src/powermeter/ControlePowerMeter.cpp
    src/powermeter/CommunicationPowerMeter.cpp
    src/powermeter/GestionAlarmePowerMeter.cpp
)

target_link_libraries(powermeter PRIVATE
    lecteur_powermeter
    client_mqtt
    Threads::Threads
)


# ========================================
# Lecteur de la balance Toledo Panther
# ========================================

add_library(lecteur_balance
    src/balance/LecteurBalance.cpp
)

target_include_directories(lecteur_balance PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/bibliotheque
)

target_link_libraries(lecteur_balance PUBLIC
    bibliotheque_panneau
)


# ========================================
# Controle et communication de la balance
# ========================================

add_library(controle_balance
    src/balance/ControleBalance.cpp
)

target_link_libraries(controle_balance PUBLIC
    lecteur_balance
)

add_library(communication_balance
    src/balance/CommunicationBalance.cpp
)

target_include_directories(communication_balance PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(communication_balance PUBLIC
    client_mqtt
)


# ========================================
# Programme principal de la balance
# ========================================

add_executable(balance
    src/balance/main.cpp
    src/balance/GestionAlarmeBalance.cpp
)

target_link_libraries(balance PRIVATE
    controle_balance
    communication_balance
    client_mqtt
    Threads::Threads
)


# ========================================
# Lecteur RS-232 du melangeur
# ========================================

add_library(lecteur_melangeur
    src/melangeur/LecteurMelangeur.cpp
)

target_include_directories(lecteur_melangeur PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/bibliotheque
)

target_link_libraries(lecteur_melangeur PUBLIC
    bibliotheque_panneau
)


# ========================================
# Controle du melangeur
# ========================================

add_library(controle_melangeur
    src/melangeur/ControleMelangeur.cpp
)

target_include_directories(controle_melangeur PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(controle_melangeur PUBLIC
    lecteur_melangeur
)


# ========================================
# Communication MQTT du melangeur
# ========================================

add_library(communication_melangeur
    src/melangeur/CommunicationMelangeur.cpp
)

target_include_directories(communication_melangeur PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(communication_melangeur PUBLIC
    client_mqtt
    Threads::Threads
)


# ========================================
# Gestion des recettes du melangeur
# ========================================

add_library(gestion_recettes
    src/melangeur/GestionRecettes.cpp
)

target_include_directories(gestion_recettes PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)


# ========================================
# Gestion du dosage du melangeur
# ========================================

add_library(gestion_dosage
    src/melangeur/GestionDosage.cpp
)

target_include_directories(gestion_dosage PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)


# ========================================
# Synchronisation avec l'aspirateur
# ========================================

add_library(synchronisation_aspiration
    src/melangeur/SynchronisationAspiration.cpp
)

target_include_directories(synchronisation_aspiration PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)


# ========================================
# Gestion des alarmes du melangeur
# ========================================

add_library(gestion_alarme_melangeur
    src/melangeur/GestionAlarmeMelangeur.cpp
)

target_include_directories(gestion_alarme_melangeur PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(gestion_alarme_melangeur PUBLIC
    client_mqtt
)


# ========================================
# Tests unitaires
# ========================================

include(CTest)

if(BUILD_TESTING)


    # Test du calcul PID
    add_executable(test_pid_unitaire
        tests/test_pid.cpp
    )

    target_link_libraries(test_pid_unitaire PRIVATE
        regulation_bassins
    )

    add_test(
        NAME pid_unitaire
        COMMAND test_pid_unitaire
    )


    # Test de la regulation des bassins
    add_executable(test_regulation_unitaire
        tests/test_regulation_bassins.cpp
    )

    target_link_libraries(test_regulation_unitaire PRIVATE
        regulation_bassins
    )

    add_test(
        NAME regulation_unitaire
        COMMAND test_regulation_unitaire
    )


    # Test de la regulation avec les purges
    add_executable(test_regulation_purge
        tests/test_regulation_purge.cpp
        src/panneau/GestionAlarmes.cpp
    )

    target_link_libraries(test_regulation_purge PRIVATE
        regulation_bassins
    )

    add_test(
        NAME regulation_purge
        COMMAND test_regulation_purge
    )


    # Test de la derivee du PID
    add_executable(test_pid_derivation
        tests/test_pid_derivation.cpp
    )

    target_link_libraries(test_pid_derivation PRIVATE
        regulation_bassins
    )

    add_test(
        NAME pid_derivation
        COMMAND test_pid_derivation
    )


    # Test de la regulation de temperature
    add_executable(test_regulation_temperature
        tests/test_regulation_temperature.cpp
    )

    target_link_libraries(
        test_regulation_temperature PRIVATE
        regulation_bassins
    )

    add_test(
        NAME regulation_temperature
        COMMAND test_regulation_temperature
    )


    # Tests du protocole Modbus RTU
    add_executable(test_modbus
        tests/test_modbus.cpp
    )

    target_link_libraries(test_modbus PRIVATE
        lecteur_powermeter
    )

    add_test(
        NAME modbus_unitaire
        COMMAND test_modbus
    )


    # Tests unitaires de la balance Toledo Panther.
    add_executable(test_balance
        tests/test_balance.cpp
    )

    target_link_libraries(test_balance PRIVATE
        lecteur_balance
    )

    add_test(
        NAME balance_unitaire
        COMMAND test_balance
    )


    # Tests unitaires du melangeur
    add_executable(test_melangeur
        tests/test_melangeur.cpp
    )

    target_link_libraries(test_melangeur PRIVATE
        lecteur_melangeur
    )

    add_test(
        NAME melangeur_unitaire
        COMMAND test_melangeur
    )


    # Tests unitaires des recettes
    add_executable(test_recettes
        tests/test_recettes.cpp
    )

    target_link_libraries(test_recettes PRIVATE
        gestion_recettes
    )

    add_test(
        NAME recettes_unitaire
        COMMAND test_recettes
    )


    # Tests unitaires du dosage
    add_executable(test_dosage
        tests/test_dosage.cpp
    )

    target_link_libraries(test_dosage PRIVATE
        gestion_dosage
    )

    add_test(
        NAME dosage_unitaire
        COMMAND test_dosage
    )


    # Tests des mesures MQTT pour le dosage
    add_executable(test_mesures_dosage
        tests/test_mesures_dosage.cpp
    )

    target_link_libraries(test_mesures_dosage PRIVATE
        communication_melangeur
    )

    add_test(
        NAME mesures_dosage_unitaire
        COMMAND test_mesures_dosage
    )


    # Tests de synchronisation aspiration
    add_executable(test_synchronisation_aspiration
        tests/test_synchronisation_aspiration.cpp
    )

    target_link_libraries(test_synchronisation_aspiration PRIVATE
        synchronisation_aspiration
    )

    add_test(
        NAME synchronisation_aspiration_unitaire
        COMMAND test_synchronisation_aspiration
    )


    

endif()

# ========================================
# Programme principal du melangeur
# ========================================

if(NOT TARGET gestion_alarme_melangeur)

    add_library(gestion_alarme_melangeur
        src/melangeur/GestionAlarmeMelangeur.cpp
    )

    target_include_directories(
        gestion_alarme_melangeur PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
    )

    target_link_libraries(
        gestion_alarme_melangeur PUBLIC
        client_mqtt
    )

endif()

add_executable(melangeur
    src/melangeur/main.cpp
    src/melangeur/ApplicationMelangeur.cpp
)

target_link_libraries(melangeur PRIVATE
    controle_melangeur
    communication_melangeur
    gestion_recettes
    gestion_dosage
    synchronisation_aspiration
    gestion_alarme_melangeur
    client_mqtt
    Threads::Threads
)