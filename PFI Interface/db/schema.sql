CREATE DATABASE IF NOT EXISTS pfi
    CHARACTER SET utf8mb4
    COLLATE utf8mb4_unicode_ci;

USE pfi;

CREATE TABLE IF NOT EXISTS utilisateurs (
    id INT UNSIGNED AUTO_INCREMENT PRIMARY KEY,

    nom VARCHAR(100) NOT NULL,
    identifiant VARCHAR(50) NOT NULL UNIQUE,
    mot_de_passe VARCHAR(255) NOT NULL,

    role ENUM(
        'administrateur',
        'contremaitre',
        'operateur',
        'invite'
    ) NOT NULL DEFAULT 'invite',

    actif BOOLEAN NOT NULL DEFAULT TRUE,

    session_active VARCHAR(128) DEFAULT NULL,

    date_creation DATETIME
        NOT NULL DEFAULT CURRENT_TIMESTAMP,

    derniere_connexion DATETIME DEFAULT NULL
);

CREATE TABLE IF NOT EXISTS journal (
    id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,

    utilisateur_id INT UNSIGNED DEFAULT NULL,

    identifiant VARCHAR(50) NOT NULL,

    categorie VARCHAR(50) NOT NULL,

    action VARCHAR(100) NOT NULL,

    details TEXT,

    succes BOOLEAN NOT NULL DEFAULT TRUE,

    date_evenement DATETIME
        NOT NULL DEFAULT CURRENT_TIMESTAMP,

    FOREIGN KEY (utilisateur_id)
        REFERENCES utilisateurs(id)
        ON DELETE SET NULL,

    INDEX idx_date (date_evenement),

    INDEX idx_utilisateur (utilisateur_id)
);

CREATE TABLE IF NOT EXISTS historique_alarmes (
    id BIGINT UNSIGNED AUTO_INCREMENT PRIMARY KEY,

    code VARCHAR(100) NOT NULL,

    description VARCHAR(255),

    date_generation DATETIME
        NOT NULL DEFAULT CURRENT_TIMESTAMP,

    date_reconnaissance DATETIME DEFAULT NULL,

    reconnu_par INT UNSIGNED DEFAULT NULL,

    FOREIGN KEY (reconnu_par)
        REFERENCES utilisateurs(id)
        ON DELETE SET NULL
);