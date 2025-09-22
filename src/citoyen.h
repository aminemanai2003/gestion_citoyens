/*
 * citoyen.h - Header pour la gestion des citoyens
 * 
 * Ce fichier contient toutes les structures de données et les prototypes
 * des fonctions nécessaires pour la gestion d'un système de citoyens.
 * Il inclut les opérations CRUD (Create, Read, Update, Delete), 
 * les fonctionnalités de recherche, le calcul de factures et les statistiques.
 * 
 * Base de données: Fichier texte avec séparateur d'espace
 * Format: ID NOM PRENOM EMAIL TELEPHONE DATE_NAISSANCE SEXE VILLE ADRESSE MOTDEPASSE
 * 
 * Auteur: Système de Gestion des Citoyens
 * Date: Septembre 2025
 */

#ifndef CITOYEN_H
#define CITOYEN_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gtk/gtk.h>

/* =================================================================
 *                    CONSTANTES ET DÉFINITIONS
 * ================================================================= */

#define MAX_STRING 100          /* Taille maximale des chaînes */
#define MAX_ADRESSE 200         /* Taille maximale pour l'adresse */
#define MAX_CITOYENS 1000       /* Nombre maximum de citoyens */
#define FICHIER_CITOYENS "citoyens.txt"  /* Nom du fichier base de données */
#define TAUX_TVA 0.19           /* Taux de TVA (19%) */

/* Types de recherche disponibles */
typedef enum {
    RECHERCHE_NOM = 0,
    RECHERCHE_PRENOM,
    RECHERCHE_EMAIL,
    RECHERCHE_VILLE,
    RECHERCHE_TELEPHONE,
    RECHERCHE_TOUS
} TypeRecherche;

/* Types de tri disponibles */
typedef enum {
    TRI_ID_ASC = 0,
    TRI_ID_DESC,
    TRI_NOM_ASC,
    TRI_NOM_DESC,
    TRI_EMAIL_ASC,
    TRI_DATE_AJOUT
} TypeTri;

/* =================================================================
 *                    STRUCTURES DE DONNÉES
 * ================================================================= */

/**
 * Structure représentant un citoyen
 * Contient tous les champs nécessaires pour identifier et gérer un citoyen
 */
typedef struct {
    int id;                              /* ID unique auto-généré */
    char nom[MAX_STRING];                /* Nom de famille */
    char prenom[MAX_STRING];             /* Prénom */
    char email[MAX_STRING];              /* Adresse email (unique) */
    char telephone[20];                  /* Numéro de téléphone */
    char date_naissance[11];             /* Date au format DD/MM/YYYY */
    char sexe[10];                       /* "Homme" ou "Femme" */
    char ville[MAX_STRING];              /* Ville de résidence */
    char adresse[MAX_ADRESSE];           /* Adresse complète */
    char mot_de_passe[MAX_STRING];       /* Mot de passe crypté */
} Citoyen;

/**
 * Structure pour les critères de recherche
 * Permet de définir des recherches multicritères
 */
typedef struct {
    TypeRecherche type;                  /* Type de recherche */
    char critere[MAX_STRING];            /* Valeur à rechercher */
    gboolean filtrage_temps_reel;        /* Filtrage en temps réel activé */
} CritereRecherche;

/**
 * Structure pour les paramètres de calcul de facture
 */
typedef struct {
    int mois;                           /* Mois (1-12) */
    int annee;                          /* Année */
    double taux_base;                   /* Taux de base en DT/unité */
    double montant_base;                /* Montant calculé avant taxe */
    double montant_tva;                 /* Montant TVA */
    double montant_total;               /* Montant total à payer */
} ParametresFacture;

/**
 * Structure pour les statistiques système
 */
typedef struct {
    int nb_total_citoyens;              /* Nombre total de citoyens */
    int nb_hommes;                      /* Nombre d'hommes */
    int nb_femmes;                      /* Nombre de femmes */
    char ville_populaire[MAX_STRING];   /* Ville la plus représentée */
    double facture_moyenne;             /* Facture moyenne */
    double facture_totale;              /* Total de toutes les factures */
    double facture_max;                 /* Facture la plus élevée */
    double facture_min;                 /* Facture la plus basse */
} StatistiquesSysteme;

/* =================================================================
 *                    FONCTIONS UTILITAIRES
 * ================================================================= */

/**
 * Génère un ID unique pour un nouveau citoyen
 * @return int - Nouvel ID unique
 */
int generer_id_unique(void);

/**
 * Valide le format d'une adresse email
 * @param email - Adresse email à valider
 * @return gboolean - TRUE si valide, FALSE sinon
 */
gboolean valider_email(const char *email);

/**
 * Valide le format d'un numéro de téléphone
 * @param telephone - Numéro à valider
 * @return gboolean - TRUE si valide, FALSE sinon
 */
gboolean valider_telephone(const char *telephone);

/**
 * Crypte un mot de passe (simple hash)
 * @param mot_de_passe - Mot de passe en clair
 * @param resultat - Buffer pour stocker le résultat crypté
 */
void crypter_mot_de_passe(const char *mot_de_passe, char *resultat);

/**
 * Nettoie une chaîne de caractères (supprime espaces en début/fin)
 * @param str - Chaîne à nettoyer
 */
void nettoyer_chaine(char *str);

/* =================================================================
 *                    OPÉRATIONS CRUD (Create, Read, Update, Delete)
 * ================================================================= */

/**
 * Ajoute un nouveau citoyen dans le système
 * @param citoyen - Structure contenant les informations du citoyen
 * @return gboolean - TRUE si ajout réussi, FALSE sinon
 */
gboolean ajouter_citoyen(const Citoyen *citoyen);

/**
 * Lit tous les citoyens depuis le fichier
 * @param citoyens - Array pour stocker les citoyens lus
 * @param max_citoyens - Taille maximale du tableau
 * @return int - Nombre de citoyens lus
 */
int lire_tous_citoyens(Citoyen citoyens[], int max_citoyens);

/**
 * Trouve un citoyen par son ID
 * @param id - ID du citoyen à trouver
 * @param citoyen - Structure pour stocker le résultat
 * @return gboolean - TRUE si trouvé, FALSE sinon
 */
gboolean trouver_citoyen_par_id(int id, Citoyen *citoyen);

/**
 * Trouve un citoyen par son email (pour authentification)
 * @param email - Email du citoyen
 * @param citoyen - Structure pour stocker le résultat
 * @return gboolean - TRUE si trouvé, FALSE sinon
 */
gboolean trouver_citoyen_par_email(const char *email, Citoyen *citoyen);

/**
 * Met à jour les informations d'un citoyen
 * @param citoyen - Structure contenant les nouvelles informations
 * @return gboolean - TRUE si modification réussie, FALSE sinon
 */
gboolean modifier_citoyen(const Citoyen *citoyen);

/**
 * Supprime un citoyen du système
 * @param id - ID du citoyen à supprimer
 * @return gboolean - TRUE si suppression réussie, FALSE sinon
 */
gboolean supprimer_citoyen(int id);

/* =================================================================
 *                    FONCTIONS DE RECHERCHE
 * ================================================================= */

/**
 * Recherche des citoyens selon des critères
 * @param critere - Critères de recherche
 * @param resultats - Array pour stocker les résultats
 * @param max_resultats - Taille maximale du tableau de résultats
 * @return int - Nombre de résultats trouvés
 */
int rechercher_citoyens(const CritereRecherche *critere, Citoyen resultats[], int max_resultats);

/**
 * Recherche multicritères avec plusieurs champs
 * @param nom - Critère nom (NULL si pas de filtre)
 * @param prenom - Critère prénom (NULL si pas de filtre)  
 * @param ville - Critère ville (NULL si pas de filtre)
 * @param resultats - Array pour stocker les résultats
 * @param max_resultats - Taille maximale du tableau
 * @return int - Nombre de résultats trouvés
 */
int rechercher_multicriteres(const char *nom, const char *prenom, const char *ville, 
                            Citoyen resultats[], int max_resultats);

/**
 * Trie un tableau de citoyens selon le critère spécifié
 * @param citoyens - Tableau de citoyens à trier
 * @param nb_citoyens - Nombre de citoyens dans le tableau
 * @param type_tri - Type de tri à appliquer
 */
void trier_citoyens(Citoyen citoyens[], int nb_citoyens, TypeTri type_tri);

/* =================================================================
 *                    CALCUL DE FACTURES
 * ================================================================= */

/**
 * Calcule la facture mensuelle pour un citoyen
 * @param id_citoyen - ID du citoyen
 * @param parametres - Paramètres de calcul (mois, année, taux)
 * @return gboolean - TRUE si calcul réussi, FALSE sinon
 */
gboolean calculer_facture_citoyen(int id_citoyen, ParametresFacture *parametres);

/**
 * Calcule une facture basique avec TVA
 * @param montant_base - Montant de base
 * @param parametres - Structure pour stocker tous les montants calculés
 */
void calculer_facture_base(double montant_base, ParametresFacture *parametres);

/**
 * Sauvegarde une facture calculée dans un fichier
 * @param id_citoyen - ID du citoyen concerné
 * @param parametres - Paramètres de la facture
 * @return gboolean - TRUE si sauvegarde réussie
 */
gboolean sauvegarder_facture(int id_citoyen, const ParametresFacture *parametres);

/* =================================================================
 *                    STATISTIQUES
 * ================================================================= */

/**
 * Génère les statistiques complètes du système
 * @param stats - Structure pour stocker les statistiques
 * @return gboolean - TRUE si génération réussie
 */
gboolean generer_statistiques(StatistiquesSysteme *stats);

/**
 * Calcule les statistiques démographiques (hommes/femmes par ville)
 * @param stats - Structure pour stocker les résultats
 */
void calculer_statistiques_demographiques(StatistiquesSysteme *stats);

/**
 * Calcule les statistiques financières (factures)
 * @param stats - Structure pour stocker les résultats
 */
void calculer_statistiques_financieres(StatistiquesSysteme *stats);

/* =================================================================
 *                    AUTHENTIFICATION
 * ================================================================= */

/**
 * Authentifie un citoyen avec email et mot de passe
 * @param email - Email du citoyen
 * @param mot_de_passe - Mot de passe en clair
 * @param citoyen - Structure pour stocker les infos si authentifié
 * @return gboolean - TRUE si authentification réussie
 */
gboolean authentifier_citoyen(const char *email, const char *mot_de_passe, Citoyen *citoyen);

/**
 * Chiffre un mot de passe simple
 */
void chiffrer_mot_de_passe(const char *password, char *encrypted, size_t buffer_size);

/**
 * Déchiffre un mot de passe simple
 */
void dechiffrer_mot_de_passe(const char *encrypted, char *password, size_t buffer_size);

/**
 * Génère un captcha mathématique
 */
void generer_captcha(char *question, int *reponse);

/**
 * Vérifie si un email existe déjà dans le système
 * @param email - Email à vérifier
 * @param id_ignore - ID à ignorer (pour modification)
 * @return gboolean - TRUE si email existe déjà
 */
gboolean email_existe(const char *email, int id_ignore);

/* =================================================================
 *                    GESTION FICHIERS
 * ================================================================= */

/**
 * Initialise le fichier de données s'il n'existe pas
 * @return gboolean - TRUE si initialisation réussie
 */
gboolean initialiser_fichier_donnees(void);

/**
 * Sauvegarde tous les citoyens dans le fichier
 * @param citoyens - Tableau de citoyens à sauvegarder
 * @param nb_citoyens - Nombre de citoyens
 * @return gboolean - TRUE si sauvegarde réussie
 */
gboolean sauvegarder_tous_citoyens(const Citoyen citoyens[], int nb_citoyens);

/**
 * Crée une sauvegarde du fichier de données
 * @param nom_sauvegarde - Nom du fichier de sauvegarde
 * @return gboolean - TRUE si sauvegarde créée
 */
gboolean creer_sauvegarde(const char *nom_sauvegarde);

/* =================================================================
 *                    FONCTIONS D'AIDE ET DÉBOGAGE
 * ================================================================= */

/**
 * Affiche les informations d'un citoyen (debug)
 * @param citoyen - Citoyen à afficher
 */
void afficher_citoyen_debug(const Citoyen *citoyen);

/**
 * Valide la cohérence d'une structure Citoyen
 * @param citoyen - Structure à valider
 * @param message_erreur - Buffer pour message d'erreur
 * @return gboolean - TRUE si structure valide
 */
gboolean valider_structure_citoyen(const Citoyen *citoyen, char *message_erreur);

/**
 * Génère des données de test pour le développement
 * @param nb_citoyens - Nombre de citoyens de test à créer
 * @return gboolean - TRUE si génération réussie
 */
gboolean generer_donnees_test(int nb_citoyens);

#endif /* CITOYEN_H */