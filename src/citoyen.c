/*
 * citoyen.c - Implémentation des fonctions de gestion des citoyens
 * 
 * Ce fichier contient l'implémentation complète de toutes les fonctions
 * définies dans citoyen.h pour la gestion d'un système de citoyens.
 * 
 * Fonctionnalités implémentées:
 * - CRUD (Create, Read, Update, Delete) complet
 * - Recherche simple et multicritères
 * - Calcul de factures avec TVA
 * - Statistiques démographiques et financières
 * - Authentification et validation
 * - Gestion de fichiers texte avec séparateurs d'espace
 * 
 * Format fichier: ID NOM PRENOM EMAIL TELEPHONE DATE_NAISSANCE SEXE VILLE ADRESSE MOTDEPASSE
 * 
 * Auteur: Système de Gestion des Citoyens
 * Date: Septembre 2025
 */

#include "citoyen.h"
#include <time.h>
#include <math.h>
#include <ctype.h>

/* =================================================================
 *                    VARIABLES GLOBALES PRIVÉES
 * ================================================================= */

static int dernier_id_utilise = 0;  /* Cache pour l'ID le plus élevé */

/* =================================================================
 *                    FONCTIONS DE CHIFFREMENT SIMPLE
 * ================================================================= */

/**
 * Chiffre un mot de passe avec un décalage simple (Caesar cipher)
 * @param password - mot de passe en clair
 * @param encrypted - buffer pour stocker le mot de passe chiffré
 * @param buffer_size - taille du buffer
 */
void chiffrer_mot_de_passe(const char *password, char *encrypted, size_t buffer_size) {
    int i;
    const int decalage = 7; /* Décalage simple */
    
    for (i = 0; i < strlen(password) && i < buffer_size - 1; i++) {
        encrypted[i] = password[i] + decalage;
    }
    encrypted[i] = '\0';
}

/**
 * Déchiffre un mot de passe 
 * @param encrypted - mot de passe chiffré
 * @param password - buffer pour stocker le mot de passe en clair
 * @param buffer_size - taille du buffer
 */
void dechiffrer_mot_de_passe(const char *encrypted, char *password, size_t buffer_size) {
    int i;
    const int decalage = 7; /* Même décalage */
    
    for (i = 0; i < strlen(encrypted) && i < buffer_size - 1; i++) {
        password[i] = encrypted[i] - decalage;
    }
    password[i] = '\0';
}

/**
 * Génère un captcha mathématique simple
 * @param question - buffer pour la question
 * @param reponse - pointeur vers la réponse
 */
void generer_captcha(char *question, int *reponse) {
    int a = rand() % 10 + 1;  /* 1 à 10 */
    int b = rand() % 10 + 1;  /* 1 à 10 */
    int operation = rand() % 3; /* 0=addition, 1=soustraction, 2=multiplication */
    
    switch (operation) {
        case 0:
            sprintf(question, "%d + %d = ?", a, b);
            *reponse = a + b;
            break;
        case 1:
            if (a < b) { int temp = a; a = b; b = temp; } /* s'assurer que a >= b */
            sprintf(question, "%d - %d = ?", a, b);
            *reponse = a - b;
            break;
        case 2:
            sprintf(question, "%d × %d = ?", a, b);
            *reponse = a * b;
            break;
        default:
            sprintf(question, "%d + %d = ?", a, b);
            *reponse = a + b;
    }
}

/* =================================================================
 *                    FONCTIONS UTILITAIRES
 * ================================================================= */

/**
 * Génère un ID unique pour un nouveau citoyen
 * Lit tous les IDs existants et retourne le suivant
 * @return int - Nouvel ID unique
 */
int generer_id_unique(void) {
    FILE *fichier;
    Citoyen citoyen_temp;
    int id_max = 0;
    
    // Ouvrir le fichier en lecture pour trouver l'ID maximum
    fichier = fopen(FICHIER_CITOYENS, "r");
    if (fichier != NULL) {
        // Lire chaque ligne pour trouver l'ID le plus élevé
        while (fscanf(fichier, "%d %s %s %s %s %s %s %s %s %s",
                     &citoyen_temp.id, citoyen_temp.nom, citoyen_temp.prenom,
                     citoyen_temp.email, citoyen_temp.telephone, citoyen_temp.date_naissance,
                     citoyen_temp.sexe, citoyen_temp.ville, citoyen_temp.adresse,
                     citoyen_temp.mot_de_passe) == 10) {
            if (citoyen_temp.id > id_max) {
                id_max = citoyen_temp.id;
            }
        }
        fclose(fichier);
    }
    
    dernier_id_utilise = id_max + 1;
    return dernier_id_utilise;
}

/**
 * Valide le format d'une adresse email
 * Vérifie la présence d'un @ et d'un point après
 * @param email - Adresse email à valider
 * @return gboolean - TRUE si valide, FALSE sinon
 */
gboolean valider_email(const char *email) {
    if (email == NULL || strlen(email) < 5) {
        return FALSE;
    }
    
    // Rechercher le caractère @
    char *arobase = strchr(email, '@');
    if (arobase == NULL || arobase == email) {
        return FALSE; // Pas d'@ ou @ au début
    }
    
    // Rechercher un point après l'@
    char *point = strchr(arobase, '.');
    if (point == NULL || point == arobase + 1 || point[1] == '\0') {
        return FALSE; // Pas de point après @ ou point juste après @ ou point à la fin
    }
    
    // Vérifier qu'il n'y a pas d'espaces
    if (strchr(email, ' ') != NULL) {
        return FALSE;
    }
    
    return TRUE;
}

/**
 * Valide le format d'un numéro de téléphone
 * Accepte les formats: +216XXXXXXXX, 216XXXXXXXX, 0XXXXXXX, XXXXXXXX
 * @param telephone - Numéro à valider
 * @return gboolean - TRUE si valide, FALSE sinon
 */
gboolean valider_telephone(const char *telephone) {
    if (telephone == NULL || strlen(telephone) < 8) {
        return FALSE;
    }
    
    int i = 0;
    int longueur = strlen(telephone);
    
    // Vérifier le format international
    if (telephone[0] == '+') {
        i = 1; // Commencer après le +
        if (longueur < 12 || longueur > 15) {
            return FALSE;
        }
    } else if (telephone[0] == '0') {
        // Format national tunisien
        if (longueur != 8) {
            return FALSE;
        }
    } else if (longueur == 8) {
        // Format sans le 0
        // OK, continue la vérification
    } else {
        return FALSE;
    }
    
    // Vérifier que le reste sont des chiffres
    for (; i < longueur; i++) {
        if (!isdigit(telephone[i])) {
            return FALSE;
        }
    }
    
    return TRUE;
}

/**
 * Crypte un mot de passe (simple hash pour cet exemple)
 * Utilise un hash simple basé sur la somme des caractères
 * @param mot_de_passe - Mot de passe en clair
 * @param resultat - Buffer pour stocker le résultat crypté
 */
void crypter_mot_de_passe(const char *mot_de_passe, char *resultat) {
    if (mot_de_passe == NULL || resultat == NULL) {
        return;
    }
    
    unsigned long hash = 5381;
    int c;
    const char *str = mot_de_passe;
    
    // Algorithme djb2 hash simple
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c; // hash * 33 + c
    }
    
    sprintf(resultat, "%lu", hash);
}

/**
 * Nettoie une chaîne de caractères (supprime espaces début/fin)
 * @param str - Chaîne à nettoyer
 */
void nettoyer_chaine(char *str) {
    if (str == NULL) return;
    
    // Supprimer les espaces au début
    int debut = 0;
    while (str[debut] == ' ' || str[debut] == '\t' || str[debut] == '\n') {
        debut++;
    }
    
    // Décaler la chaîne
    int i;
    for (i = 0; str[debut + i] != '\0'; i++) {
        str[i] = str[debut + i];
    }
    str[i] = '\0';
    
    // Supprimer les espaces à la fin
    int fin = strlen(str) - 1;
    while (fin >= 0 && (str[fin] == ' ' || str[fin] == '\t' || str[fin] == '\n')) {
        str[fin] = '\0';
        fin--;
    }
}

/* =================================================================
 *                    OPÉRATIONS CRUD
 * ================================================================= */

/**
 * Ajoute un nouveau citoyen dans le système
 * Génère automatiquement un ID unique et valide les données
 * @param citoyen - Structure contenant les informations du citoyen
 * @return gboolean - TRUE si ajout réussi, FALSE sinon
 */
gboolean ajouter_citoyen(const Citoyen *citoyen) {
    FILE *fichier;
    Citoyen nouveau_citoyen;
    char mot_de_passe_crypte[MAX_STRING];
    
    if (citoyen == NULL) {
        g_print("Erreur: citoyen NULL\n");
        return FALSE;
    }
    
    // Valider les données obligatoires
    if (strlen(citoyen->nom) == 0 || strlen(citoyen->prenom) == 0 || 
        strlen(citoyen->email) == 0) {
        g_print("Erreur: Champs obligatoires manquants\n");
        return FALSE;
    }
    
    // Valider l'email
    if (!valider_email(citoyen->email)) {
        g_print("Erreur: Format email invalide\n");
        return FALSE;
    }
    
    // Vérifier que l'email n'existe pas déjà
    if (email_existe(citoyen->email, -1)) {
        g_print("Erreur: Email déjà existant\n");
        return FALSE;
    }
    
    // Préparer le nouveau citoyen
    nouveau_citoyen = *citoyen;
    nouveau_citoyen.id = generer_id_unique();
    
    // Crypter le mot de passe
    crypter_mot_de_passe(citoyen->mot_de_passe, mot_de_passe_crypte);
    strcpy(nouveau_citoyen.mot_de_passe, mot_de_passe_crypte);
    
    // Initialiser le fichier s'il n'existe pas
    initialiser_fichier_donnees();
    
    // Ouvrir le fichier en mode ajout
    fichier = fopen(FICHIER_CITOYENS, "a");
    if (fichier == NULL) {
        g_print("Erreur: Impossible d'ouvrir le fichier %s\n", FICHIER_CITOYENS);
        return FALSE;
    }
    
    // Écrire les données (remplacer espaces par _ dans l'adresse)
    char adresse_formatee[MAX_ADRESSE];
    strcpy(adresse_formatee, nouveau_citoyen.adresse);
    
    // Remplacer les espaces par des underscores dans l'adresse
    for (int i = 0; adresse_formatee[i] != '\0'; i++) {
        if (adresse_formatee[i] == ' ') {
            adresse_formatee[i] = '_';
        }
    }
    
    fprintf(fichier, "%d %s %s %s %s %s %s %s %s %s\n",
            nouveau_citoyen.id,
            nouveau_citoyen.nom,
            nouveau_citoyen.prenom,
            nouveau_citoyen.email,
            nouveau_citoyen.telephone,
            nouveau_citoyen.date_naissance,
            nouveau_citoyen.sexe,
            nouveau_citoyen.ville,
            adresse_formatee,
            nouveau_citoyen.mot_de_passe);
    
    fclose(fichier);
    g_print("Citoyen ajouté avec succès. ID: %d\n", nouveau_citoyen.id);
    return TRUE;
}

/**
 * Lit tous les citoyens depuis le fichier
 * @param citoyens - Array pour stocker les citoyens lus
 * @param max_citoyens - Taille maximale du tableau
 * @return int - Nombre de citoyens lus
 */
int lire_tous_citoyens(Citoyen citoyens[], int max_citoyens) {
    FILE *fichier;
    int nb_lus = 0;
    char adresse_temp[MAX_ADRESSE];
    
    if (citoyens == NULL || max_citoyens <= 0) {
        return 0;
    }
    
    fichier = fopen(FICHIER_CITOYENS, "r");
    if (fichier == NULL) {
        g_print("Fichier %s non trouvé, aucun citoyen chargé\n", FICHIER_CITOYENS);
        return 0;
    }
    
    // Lire ligne par ligne
    while (nb_lus < max_citoyens && 
           fscanf(fichier, "%d %s %s %s %s %s %s %s %s %s",
                  &citoyens[nb_lus].id,
                  citoyens[nb_lus].nom,
                  citoyens[nb_lus].prenom,
                  citoyens[nb_lus].email,
                  citoyens[nb_lus].telephone,
                  citoyens[nb_lus].date_naissance,
                  citoyens[nb_lus].sexe,
                  citoyens[nb_lus].ville,
                  adresse_temp,
                  citoyens[nb_lus].mot_de_passe) == 10) {
        
        // Reconvertir les underscores en espaces pour l'adresse
        strcpy(citoyens[nb_lus].adresse, adresse_temp);
        for (int i = 0; citoyens[nb_lus].adresse[i] != '\0'; i++) {
            if (citoyens[nb_lus].adresse[i] == '_') {
                citoyens[nb_lus].adresse[i] = ' ';
            }
        }
        
        nb_lus++;
    }
    
    fclose(fichier);
    g_print("%d citoyens chargés depuis le fichier\n", nb_lus);
    return nb_lus;
}

/**
 * Trouve un citoyen par son ID
 * @param id - ID du citoyen à trouver
 * @param citoyen - Structure pour stocker le résultat
 * @return gboolean - TRUE si trouvé, FALSE sinon
 */
gboolean trouver_citoyen_par_id(int id, Citoyen *citoyen) {
    FILE *fichier;
    Citoyen citoyen_temp;
    char adresse_temp[MAX_ADRESSE];
    
    if (citoyen == NULL || id <= 0) {
        return FALSE;
    }
    
    fichier = fopen(FICHIER_CITOYENS, "r");
    if (fichier == NULL) {
        return FALSE;
    }
    
    // Rechercher le citoyen avec l'ID correspondant
    while (fscanf(fichier, "%d %s %s %s %s %s %s %s %s %s",
                  &citoyen_temp.id,
                  citoyen_temp.nom,
                  citoyen_temp.prenom,
                  citoyen_temp.email,
                  citoyen_temp.telephone,
                  citoyen_temp.date_naissance,
                  citoyen_temp.sexe,
                  citoyen_temp.ville,
                  adresse_temp,
                  citoyen_temp.mot_de_passe) == 10) {
        
        if (citoyen_temp.id == id) {
            *citoyen = citoyen_temp;
            
            // Reconvertir les underscores en espaces pour l'adresse
            strcpy(citoyen->adresse, adresse_temp);
            for (int i = 0; citoyen->adresse[i] != '\0'; i++) {
                if (citoyen->adresse[i] == '_') {
                    citoyen->adresse[i] = ' ';
                }
            }
            
            fclose(fichier);
            return TRUE;
        }
    }
    
    fclose(fichier);
    return FALSE;
}

/**
 * Trouve un citoyen par son email (pour authentification)
 * @param email - Email du citoyen
 * @param citoyen - Structure pour stocker le résultat
 * @return gboolean - TRUE si trouvé, FALSE sinon
 */
gboolean trouver_citoyen_par_email(const char *email, Citoyen *citoyen) {
    FILE *fichier;
    Citoyen citoyen_temp;
    char adresse_temp[MAX_ADRESSE];
    
    if (email == NULL || citoyen == NULL) {
        return FALSE;
    }
    
    fichier = fopen(FICHIER_CITOYENS, "r");
    if (fichier == NULL) {
        return FALSE;
    }
    
    // Rechercher le citoyen avec l'email correspondant
    while (fscanf(fichier, "%d %s %s %s %s %s %s %s %s %s",
                  &citoyen_temp.id,
                  citoyen_temp.nom,
                  citoyen_temp.prenom,
                  citoyen_temp.email,
                  citoyen_temp.telephone,
                  citoyen_temp.date_naissance,
                  citoyen_temp.sexe,
                  citoyen_temp.ville,
                  adresse_temp,
                  citoyen_temp.mot_de_passe) == 10) {
        
        if (strcmp(citoyen_temp.email, email) == 0) {
            *citoyen = citoyen_temp;
            
            // Reconvertir les underscores en espaces pour l'adresse
            strcpy(citoyen->adresse, adresse_temp);
            for (int i = 0; citoyen->adresse[i] != '\0'; i++) {
                if (citoyen->adresse[i] == '_') {
                    citoyen->adresse[i] = ' ';
                }
            }
            
            fclose(fichier);
            return TRUE;
        }
    }
    
    fclose(fichier);
    return FALSE;
}

/**
 * Met à jour les informations d'un citoyen
 * @param citoyen - Structure contenant les nouvelles informations
 * @return gboolean - TRUE si modification réussie, FALSE sinon
 */
gboolean modifier_citoyen(const Citoyen *citoyen) {
    Citoyen citoyens[MAX_CITOYENS];
    int nb_citoyens, i;
    gboolean trouve = FALSE;
    
    if (citoyen == NULL || citoyen->id <= 0) {
        g_print("Erreur: citoyen invalide pour modification\n");
        return FALSE;
    }
    
    // Valider les nouvelles données
    if (!valider_email(citoyen->email)) {
        g_print("Erreur: Format email invalide\n");
        return FALSE;
    }
    
    // Vérifier que l'email n'est pas utilisé par un autre citoyen
    if (email_existe(citoyen->email, citoyen->id)) {
        g_print("Erreur: Email déjà utilisé par un autre citoyen\n");
        return FALSE;
    }
    
    // Charger tous les citoyens
    nb_citoyens = lire_tous_citoyens(citoyens, MAX_CITOYENS);
    
    // Trouver et modifier le citoyen
    for (i = 0; i < nb_citoyens; i++) {
        if (citoyens[i].id == citoyen->id) {
            // Conserver l'ID et le mot de passe existants
            int id_original = citoyens[i].id;
            char mot_de_passe_original[MAX_STRING];
            strcpy(mot_de_passe_original, citoyens[i].mot_de_passe);
            
            citoyens[i] = *citoyen;
            citoyens[i].id = id_original;
            
            // Si un nouveau mot de passe est fourni, le crypter
            if (strlen(citoyen->mot_de_passe) > 0 && 
                strcmp(citoyen->mot_de_passe, mot_de_passe_original) != 0) {
                crypter_mot_de_passe(citoyen->mot_de_passe, citoyens[i].mot_de_passe);
            } else {
                strcpy(citoyens[i].mot_de_passe, mot_de_passe_original);
            }
            
            trouve = TRUE;
            break;
        }
    }
    
    if (!trouve) {
        g_print("Erreur: Citoyen avec ID %d non trouvé\n", citoyen->id);
        return FALSE;
    }
    
    // Sauvegarder tous les citoyens
    if (sauvegarder_tous_citoyens(citoyens, nb_citoyens)) {
        g_print("Citoyen ID %d modifié avec succès\n", citoyen->id);
        return TRUE;
    }
    
    return FALSE;
}

/**
 * Supprime un citoyen du système
 * @param id - ID du citoyen à supprimer
 * @return gboolean - TRUE si suppression réussie, FALSE sinon
 */
gboolean supprimer_citoyen(int id) {
    Citoyen citoyens[MAX_CITOYENS];
    int nb_citoyens, i, j;
    gboolean trouve = FALSE;
    
    if (id <= 0) {
        g_print("Erreur: ID invalide\n");
        return FALSE;
    }
    
    // Charger tous les citoyens
    nb_citoyens = lire_tous_citoyens(citoyens, MAX_CITOYENS);
    
    // Trouver et supprimer le citoyen (décaler le tableau)
    for (i = 0; i < nb_citoyens; i++) {
        if (citoyens[i].id == id) {
            trouve = TRUE;
            
            // Décaler tous les éléments suivants
            for (j = i; j < nb_citoyens - 1; j++) {
                citoyens[j] = citoyens[j + 1];
            }
            nb_citoyens--;
            break;
        }
    }
    
    if (!trouve) {
        g_print("Erreur: Citoyen avec ID %d non trouvé\n", id);
        return FALSE;
    }
    
    // Sauvegarder le tableau modifié
    if (sauvegarder_tous_citoyens(citoyens, nb_citoyens)) {
        g_print("Citoyen ID %d supprimé avec succès\n", id);
        return TRUE;
    }
    
    return FALSE;
}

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
int rechercher_citoyens(const CritereRecherche *critere, Citoyen resultats[], int max_resultats) {
    Citoyen tous_citoyens[MAX_CITOYENS];
    int nb_citoyens, nb_resultats = 0;
    int i;
    char critere_lower[MAX_STRING];
    char champ_lower[MAX_STRING];
    
    if (critere == NULL || resultats == NULL || max_resultats <= 0) {
        return 0;
    }
    
    // Charger tous les citoyens
    nb_citoyens = lire_tous_citoyens(tous_citoyens, MAX_CITOYENS);
    
    // Convertir le critère en minuscules pour recherche insensible à la casse
    strcpy(critere_lower, critere->critere);
    for (i = 0; critere_lower[i] != '\0'; i++) {
        critere_lower[i] = tolower(critere_lower[i]);
    }
    
    // Parcourir tous les citoyens
    for (i = 0; i < nb_citoyens && nb_resultats < max_resultats; i++) {
        gboolean correspond = FALSE;
        
        switch (critere->type) {
            case RECHERCHE_NOM:
                strcpy(champ_lower, tous_citoyens[i].nom);
                for (int j = 0; champ_lower[j] != '\0'; j++) {
                    champ_lower[j] = tolower(champ_lower[j]);
                }
                correspond = (strstr(champ_lower, critere_lower) != NULL);
                break;
                
            case RECHERCHE_PRENOM:
                strcpy(champ_lower, tous_citoyens[i].prenom);
                for (int j = 0; champ_lower[j] != '\0'; j++) {
                    champ_lower[j] = tolower(champ_lower[j]);
                }
                correspond = (strstr(champ_lower, critere_lower) != NULL);
                break;
                
            case RECHERCHE_EMAIL:
                strcpy(champ_lower, tous_citoyens[i].email);
                for (int j = 0; champ_lower[j] != '\0'; j++) {
                    champ_lower[j] = tolower(champ_lower[j]);
                }
                correspond = (strstr(champ_lower, critere_lower) != NULL);
                break;
                
            case RECHERCHE_VILLE:
                strcpy(champ_lower, tous_citoyens[i].ville);
                for (int j = 0; champ_lower[j] != '\0'; j++) {
                    champ_lower[j] = tolower(champ_lower[j]);
                }
                correspond = (strstr(champ_lower, critere_lower) != NULL);
                break;
                
            case RECHERCHE_TELEPHONE:
                correspond = (strstr(tous_citoyens[i].telephone, critere->critere) != NULL);
                break;
                
            case RECHERCHE_TOUS:
                // Rechercher dans tous les champs
                strcpy(champ_lower, tous_citoyens[i].nom);
                for (int j = 0; champ_lower[j] != '\0'; j++) {
                    champ_lower[j] = tolower(champ_lower[j]);
                }
                if (strstr(champ_lower, critere_lower) != NULL) {
                    correspond = TRUE;
                } else {
                    strcpy(champ_lower, tous_citoyens[i].prenom);
                    for (int j = 0; champ_lower[j] != '\0'; j++) {
                        champ_lower[j] = tolower(champ_lower[j]);
                    }
                    if (strstr(champ_lower, critere_lower) != NULL) {
                        correspond = TRUE;
                    } else if (strstr(tous_citoyens[i].email, critere->critere) != NULL ||
                              strstr(tous_citoyens[i].telephone, critere->critere) != NULL) {
                        correspond = TRUE;
                    }
                }
                break;
        }
        
        if (correspond) {
            resultats[nb_resultats] = tous_citoyens[i];
            nb_resultats++;
        }
    }
    
    g_print("Recherche terminée: %d résultat(s) trouvé(s)\n", nb_resultats);
    return nb_resultats;
}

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
                            Citoyen resultats[], int max_resultats) {
    Citoyen tous_citoyens[MAX_CITOYENS];
    int nb_citoyens, nb_resultats = 0;
    int i;
    
    if (resultats == NULL || max_resultats <= 0) {
        return 0;
    }
    
    // Charger tous les citoyens
    nb_citoyens = lire_tous_citoyens(tous_citoyens, MAX_CITOYENS);
    
    // Parcourir tous les citoyens
    for (i = 0; i < nb_citoyens && nb_resultats < max_resultats; i++) {
        gboolean correspond = TRUE;
        
        // Vérifier chaque critère s'il est fourni
        if (nom != NULL && strlen(nom) > 0) {
            char nom_lower[MAX_STRING], critere_nom_lower[MAX_STRING];
            strcpy(nom_lower, tous_citoyens[i].nom);
            strcpy(critere_nom_lower, nom);
            
            for (int j = 0; nom_lower[j] != '\0'; j++) {
                nom_lower[j] = tolower(nom_lower[j]);
            }
            for (int j = 0; critere_nom_lower[j] != '\0'; j++) {
                critere_nom_lower[j] = tolower(critere_nom_lower[j]);
            }
            
            if (strstr(nom_lower, critere_nom_lower) == NULL) {
                correspond = FALSE;
            }
        }
        
        if (correspond && prenom != NULL && strlen(prenom) > 0) {
            char prenom_lower[MAX_STRING], critere_prenom_lower[MAX_STRING];
            strcpy(prenom_lower, tous_citoyens[i].prenom);
            strcpy(critere_prenom_lower, prenom);
            
            for (int j = 0; prenom_lower[j] != '\0'; j++) {
                prenom_lower[j] = tolower(prenom_lower[j]);
            }
            for (int j = 0; critere_prenom_lower[j] != '\0'; j++) {
                critere_prenom_lower[j] = tolower(critere_prenom_lower[j]);
            }
            
            if (strstr(prenom_lower, critere_prenom_lower) == NULL) {
                correspond = FALSE;
            }
        }
        
        if (correspond && ville != NULL && strlen(ville) > 0) {
            char ville_lower[MAX_STRING], critere_ville_lower[MAX_STRING];
            strcpy(ville_lower, tous_citoyens[i].ville);
            strcpy(critere_ville_lower, ville);
            
            for (int j = 0; ville_lower[j] != '\0'; j++) {
                ville_lower[j] = tolower(ville_lower[j]);
            }
            for (int j = 0; critere_ville_lower[j] != '\0'; j++) {
                critere_ville_lower[j] = tolower(critere_ville_lower[j]);
            }
            
            if (strstr(ville_lower, critere_ville_lower) == NULL) {
                correspond = FALSE;
            }
        }
        
        if (correspond) {
            resultats[nb_resultats] = tous_citoyens[i];
            nb_resultats++;
        }
    }
    
    g_print("Recherche multicritères terminée: %d résultat(s) trouvé(s)\n", nb_resultats);
    return nb_resultats;
}

/**
 * Fonction de comparaison pour le tri par ID croissant
 */
static int comparer_id_asc(const void *a, const void *b) {
    const Citoyen *c1 = (const Citoyen *)a;
    const Citoyen *c2 = (const Citoyen *)b;
    return c1->id - c2->id;
}

/**
 * Fonction de comparaison pour le tri par ID décroissant
 */
static int comparer_id_desc(const void *a, const void *b) {
    const Citoyen *c1 = (const Citoyen *)a;
    const Citoyen *c2 = (const Citoyen *)b;
    return c2->id - c1->id;
}

/**
 * Fonction de comparaison pour le tri par nom croissant
 */
static int comparer_nom_asc(const void *a, const void *b) {
    const Citoyen *c1 = (const Citoyen *)a;
    const Citoyen *c2 = (const Citoyen *)b;
    return strcmp(c1->nom, c2->nom);
}

/**
 * Fonction de comparaison pour le tri par nom décroissant
 */
static int comparer_nom_desc(const void *a, const void *b) {
    const Citoyen *c1 = (const Citoyen *)a;
    const Citoyen *c2 = (const Citoyen *)b;
    return strcmp(c2->nom, c1->nom);
}

/**
 * Fonction de comparaison pour le tri par email croissant
 */
static int comparer_email_asc(const void *a, const void *b) {
    const Citoyen *c1 = (const Citoyen *)a;
    const Citoyen *c2 = (const Citoyen *)b;
    return strcmp(c1->email, c2->email);
}

/**
 * Trie un tableau de citoyens selon le critère spécifié
 * @param citoyens - Tableau de citoyens à trier
 * @param nb_citoyens - Nombre de citoyens dans le tableau
 * @param type_tri - Type de tri à appliquer
 */
void trier_citoyens(Citoyen citoyens[], int nb_citoyens, TypeTri type_tri) {
    if (citoyens == NULL || nb_citoyens <= 0) {
        return;
    }
    
    switch (type_tri) {
        case TRI_ID_ASC:
            qsort(citoyens, nb_citoyens, sizeof(Citoyen), comparer_id_asc);
            break;
        case TRI_ID_DESC:
            qsort(citoyens, nb_citoyens, sizeof(Citoyen), comparer_id_desc);
            break;
        case TRI_NOM_ASC:
            qsort(citoyens, nb_citoyens, sizeof(Citoyen), comparer_nom_asc);
            break;
        case TRI_NOM_DESC:
            qsort(citoyens, nb_citoyens, sizeof(Citoyen), comparer_nom_desc);
            break;
        case TRI_EMAIL_ASC:
            qsort(citoyens, nb_citoyens, sizeof(Citoyen), comparer_email_asc);
            break;
        case TRI_DATE_AJOUT:
        default:
            // Tri par défaut (ID croissant)
            qsort(citoyens, nb_citoyens, sizeof(Citoyen), comparer_id_asc);
            break;
    }
}

/* =================================================================
 *                    CALCUL DE FACTURES
 * ================================================================= */

/**
 * Calcule la facture mensuelle pour un citoyen
 * @param id_citoyen - ID du citoyen
 * @param parametres - Paramètres de calcul (mois, année, taux)
 * @return gboolean - TRUE si calcul réussi, FALSE sinon
 */
gboolean calculer_facture_citoyen(int id_citoyen, ParametresFacture *parametres) {
    Citoyen citoyen;
    double montant_base;
    
    if (parametres == NULL || id_citoyen <= 0) {
        return FALSE;
    }
    
    // Vérifier que le citoyen existe
    if (!trouver_citoyen_par_id(id_citoyen, &citoyen)) {
        g_print("Erreur: Citoyen avec ID %d non trouvé\n", id_citoyen);
        return FALSE;
    }
    
    // Calcul basique du montant (taux * facteur selon le mois)
    // En pratique, cela pourrait dépendre de la consommation, des services, etc.
    
    // Facteur saisonnier simple
    double facteur_mois = 1.0;
    if (parametres->mois >= 6 && parametres->mois <= 8) {
        facteur_mois = 1.3; // Été (climatisation)
    } else if (parametres->mois >= 12 || parametres->mois <= 2) {
        facteur_mois = 1.2; // Hiver (chauffage)
    }
    
    montant_base = parametres->taux_base * 100 * facteur_mois; // Base * 100 unités
    
    // Calculer avec TVA
    calculer_facture_base(montant_base, parametres);
    
    g_print("Facture calculée pour le citoyen %s %s (ID: %d)\n", 
            citoyen.prenom, citoyen.nom, id_citoyen);
    g_print("Montant total: %.2f DT\n", parametres->montant_total);
    
    return TRUE;
}

/**
 * Calcule une facture basique avec TVA
 * @param montant_base - Montant de base
 * @param parametres - Structure pour stocker tous les montants calculés
 */
void calculer_facture_base(double montant_base, ParametresFacture *parametres) {
    if (parametres == NULL) {
        return;
    }
    
    parametres->montant_base = montant_base;
    parametres->montant_tva = montant_base * TAUX_TVA;
    parametres->montant_total = montant_base + parametres->montant_tva;
    
    g_print("Calcul facture - Base: %.2f DT, TVA: %.2f DT, Total: %.2f DT\n",
            parametres->montant_base, parametres->montant_tva, parametres->montant_total);
}

/**
 * Sauvegarde une facture calculée dans un fichier
 * @param id_citoyen - ID du citoyen concerné
 * @param parametres - Paramètres de la facture
 * @return gboolean - TRUE si sauvegarde réussie
 */
gboolean sauvegarder_facture(int id_citoyen, const ParametresFacture *parametres) {
    FILE *fichier;
    time_t timestamp;
    struct tm *date_info;
    char nom_fichier[100];
    char date_str[50];
    
    if (parametres == NULL || id_citoyen <= 0) {
        return FALSE;
    }
    
    // Générer un nom de fichier unique
    time(&timestamp);
    date_info = localtime(&timestamp);
    strftime(date_str, sizeof(date_str), "%Y%m%d_%H%M%S", date_info);
    
    sprintf(nom_fichier, "facture_%d_%s.txt", id_citoyen, date_str);
    
    fichier = fopen(nom_fichier, "w");
    if (fichier == NULL) {
        g_print("Erreur: Impossible de créer le fichier facture %s\n", nom_fichier);
        return FALSE;
    }
    
    // Écrire la facture
    fprintf(fichier, "========================================\n");
    fprintf(fichier, "           FACTURE MENSUELLE           \n");
    fprintf(fichier, "========================================\n");
    fprintf(fichier, "ID Citoyen: %d\n", id_citoyen);
    fprintf(fichier, "Période: %d/%d\n", parametres->mois, parametres->annee);
    fprintf(fichier, "Taux de base: %.2f DT/unité\n", parametres->taux_base);
    fprintf(fichier, "----------------------------------------\n");
    fprintf(fichier, "Montant de base:     %8.2f DT\n", parametres->montant_base);
    fprintf(fichier, "TVA (19%%):           %8.2f DT\n", parametres->montant_tva);
    fprintf(fichier, "----------------------------------------\n");
    fprintf(fichier, "TOTAL À PAYER:       %8.2f DT\n", parametres->montant_total);
    fprintf(fichier, "========================================\n");
    
    fclose(fichier);
    g_print("Facture sauvegardée dans %s\n", nom_fichier);
    return TRUE;
}

/* =================================================================
 *                    STATISTIQUES
 * ================================================================= */

/**
 * Génère les statistiques complètes du système
 * @param stats - Structure pour stocker les statistiques
 * @return gboolean - TRUE si génération réussie
 */
gboolean generer_statistiques(StatistiquesSysteme *stats) {
    if (stats == NULL) {
        return FALSE;
    }
    
    // Initialiser la structure
    memset(stats, 0, sizeof(StatistiquesSysteme));
    
    // Calculer les statistiques démographiques
    calculer_statistiques_demographiques(stats);
    
    // Calculer les statistiques financières
    calculer_statistiques_financieres(stats);
    
    g_print("Statistiques générées avec succès\n");
    g_print("Nombre total de citoyens: %d\n", stats->nb_total_citoyens);
    g_print("Hommes: %d, Femmes: %d\n", stats->nb_hommes, stats->nb_femmes);
    g_print("Ville la plus populaire: %s\n", stats->ville_populaire);
    
    return TRUE;
}

/**
 * Calcule les statistiques démographiques (hommes/femmes par ville)
 * @param stats - Structure pour stocker les résultats
 */
void calculer_statistiques_demographiques(StatistiquesSysteme *stats) {
    Citoyen citoyens[MAX_CITOYENS];
    int nb_citoyens, i;
    char villes[50][MAX_STRING]; // Jusqu'à 50 villes différentes
    int compteur_villes[50];
    int nb_villes_distinctes = 0;
    int ville_max_index = 0;
    
    if (stats == NULL) {
        return;
    }
    
    // Charger tous les citoyens
    nb_citoyens = lire_tous_citoyens(citoyens, MAX_CITOYENS);
    stats->nb_total_citoyens = nb_citoyens;
    
    // Initialiser les compteurs de villes
    for (i = 0; i < 50; i++) {
        compteur_villes[i] = 0;
    }
    
    // Parcourir tous les citoyens
    for (i = 0; i < nb_citoyens; i++) {
        // Compter hommes/femmes
        if (strcmp(citoyens[i].sexe, "Homme") == 0) {
            stats->nb_hommes++;
        } else if (strcmp(citoyens[i].sexe, "Femme") == 0) {
            stats->nb_femmes++;
        }
        
        // Compter les villes
        int ville_trouvee = -1;
        for (int j = 0; j < nb_villes_distinctes; j++) {
            if (strcmp(villes[j], citoyens[i].ville) == 0) {
                ville_trouvee = j;
                break;
            }
        }
        
        if (ville_trouvee == -1 && nb_villes_distinctes < 50) {
            // Nouvelle ville
            strcpy(villes[nb_villes_distinctes], citoyens[i].ville);
            compteur_villes[nb_villes_distinctes] = 1;
            nb_villes_distinctes++;
        } else if (ville_trouvee >= 0) {
            compteur_villes[ville_trouvee]++;
        }
    }
    
    // Trouver la ville la plus populaire
    int max_habitants = 0;
    for (i = 0; i < nb_villes_distinctes; i++) {
        if (compteur_villes[i] > max_habitants) {
            max_habitants = compteur_villes[i];
            ville_max_index = i;
        }
    }
    
    if (nb_villes_distinctes > 0) {
        strcpy(stats->ville_populaire, villes[ville_max_index]);
    } else {
        strcpy(stats->ville_populaire, "Aucune");
    }
}

/**
 * Calcule les statistiques financières (factures)
 * @param stats - Structure pour stocker les résultats
 */
void calculer_statistiques_financieres(StatistiquesSysteme *stats) {
    // Pour cet exemple, nous utilisons des valeurs simulées
    // Dans une vraie application, ces données viendraient d'un fichier de factures
    
    if (stats == NULL) {
        return;
    }
    
    if (stats->nb_total_citoyens > 0) {
        // Valeurs simulées basées sur le nombre de citoyens
        stats->facture_moyenne = 85.50 + (rand() % 5000) / 100.0; // Entre 85.50 et 135.50 DT
        stats->facture_totale = stats->facture_moyenne * stats->nb_total_citoyens;
        stats->facture_max = stats->facture_moyenne * 2.5;
        stats->facture_min = stats->facture_moyenne * 0.3;
    } else {
        stats->facture_moyenne = 0.0;
        stats->facture_totale = 0.0;
        stats->facture_max = 0.0;
        stats->facture_min = 0.0;
    }
}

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
gboolean authentifier_citoyen(const char *email, const char *mot_de_passe, Citoyen *citoyen) {
    Citoyen citoyen_trouve;
    char mot_de_passe_crypte[MAX_STRING];
    
    if (email == NULL || mot_de_passe == NULL || citoyen == NULL) {
        return FALSE;
    }
    
    // Trouver le citoyen par email
    if (!trouver_citoyen_par_email(email, &citoyen_trouve)) {
        g_print("Email non trouvé\n");
        return FALSE;
    }
    
    // Crypter le mot de passe fourni
    crypter_mot_de_passe(mot_de_passe, mot_de_passe_crypte);
    
    // Comparer avec le mot de passe stocké
    if (strcmp(citoyen_trouve.mot_de_passe, mot_de_passe_crypte) == 0) {
        *citoyen = citoyen_trouve;
        g_print("Authentification réussie pour %s %s\n", 
                citoyen->prenom, citoyen->nom);
        return TRUE;
    }
    
    g_print("Mot de passe incorrect\n");
    return FALSE;
}

/**
 * Vérifie si un email existe déjà dans le système
 * @param email - Email à vérifier
 * @param id_ignore - ID à ignorer (pour modification)
 * @return gboolean - TRUE si email existe déjà
 */
gboolean email_existe(const char *email, int id_ignore) {
    Citoyen citoyen_trouve;
    
    if (email == NULL) {
        return FALSE;
    }
    
    // Chercher l'email
    if (trouver_citoyen_par_email(email, &citoyen_trouve)) {
        // Si on trouve l'email et que ce n'est pas l'ID à ignorer
        if (id_ignore == -1 || citoyen_trouve.id != id_ignore) {
            return TRUE; // Email existe déjà
        }
    }
    
    return FALSE; // Email disponible
}

/* =================================================================
 *                    GESTION FICHIERS
 * ================================================================= */

/**
 * Initialise le fichier de données s'il n'existe pas
 * @return gboolean - TRUE si initialisation réussie
 */
gboolean initialiser_fichier_donnees(void) {
    FILE *fichier;
    
    // Tenter d'ouvrir le fichier en lecture
    fichier = fopen(FICHIER_CITOYENS, "r");
    if (fichier != NULL) {
        // Le fichier existe déjà
        fclose(fichier);
        return TRUE;
    }
    
    // Créer le fichier vide
    fichier = fopen(FICHIER_CITOYENS, "w");
    if (fichier == NULL) {
        g_print("Erreur: Impossible de créer le fichier %s\n", FICHIER_CITOYENS);
        return FALSE;
    }
    
    // Écrire un commentaire d'en-tête
    fprintf(fichier, "# Fichier de données des citoyens\n");
    fprintf(fichier, "# Format: ID NOM PRENOM EMAIL TELEPHONE DATE_NAISSANCE SEXE VILLE ADRESSE MOTDEPASSE\n");
    
    fclose(fichier);
    g_print("Fichier %s initialisé\n", FICHIER_CITOYENS);
    return TRUE;
}

/**
 * Sauvegarde tous les citoyens dans le fichier
 * @param citoyens - Tableau de citoyens à sauvegarder
 * @param nb_citoyens - Nombre de citoyens
 * @return gboolean - TRUE si sauvegarde réussie
 */
gboolean sauvegarder_tous_citoyens(const Citoyen citoyens[], int nb_citoyens) {
    FILE *fichier;
    int i;
    char adresse_formatee[MAX_ADRESSE];
    
    if (citoyens == NULL || nb_citoyens < 0) {
        return FALSE;
    }
    
    fichier = fopen(FICHIER_CITOYENS, "w");
    if (fichier == NULL) {
        g_print("Erreur: Impossible d'ouvrir %s pour écriture\n", FICHIER_CITOYENS);
        return FALSE;
    }
    
    // Réécrire tous les citoyens
    for (i = 0; i < nb_citoyens; i++) {
        // Convertir les espaces en underscores pour l'adresse
        strcpy(adresse_formatee, citoyens[i].adresse);
        for (int j = 0; adresse_formatee[j] != '\0'; j++) {
            if (adresse_formatee[j] == ' ') {
                adresse_formatee[j] = '_';
            }
        }
        
        fprintf(fichier, "%d %s %s %s %s %s %s %s %s %s\n",
                citoyens[i].id,
                citoyens[i].nom,
                citoyens[i].prenom,
                citoyens[i].email,
                citoyens[i].telephone,
                citoyens[i].date_naissance,
                citoyens[i].sexe,
                citoyens[i].ville,
                adresse_formatee,
                citoyens[i].mot_de_passe);
    }
    
    fclose(fichier);
    g_print("Sauvegarde de %d citoyens terminée\n", nb_citoyens);
    return TRUE;
}

/**
 * Crée une sauvegarde du fichier de données
 * @param nom_sauvegarde - Nom du fichier de sauvegarde
 * @return gboolean - TRUE si sauvegarde créée
 */
gboolean creer_sauvegarde(const char *nom_sauvegarde) {
    FILE *source, *destination;
    char buffer[1024];
    size_t bytes;
    
    if (nom_sauvegarde == NULL) {
        return FALSE;
    }
    
    source = fopen(FICHIER_CITOYENS, "r");
    if (source == NULL) {
        g_print("Erreur: Impossible d'ouvrir le fichier source %s\n", FICHIER_CITOYENS);
        return FALSE;
    }
    
    destination = fopen(nom_sauvegarde, "w");
    if (destination == NULL) {
        g_print("Erreur: Impossible de créer le fichier %s\n", nom_sauvegarde);
        fclose(source);
        return FALSE;
    }
    
    // Copier le contenu
    while ((bytes = fread(buffer, 1, sizeof(buffer), source)) > 0) {
        fwrite(buffer, 1, bytes, destination);
    }
    
    fclose(source);
    fclose(destination);
    
    g_print("Sauvegarde créée: %s\n", nom_sauvegarde);
    return TRUE;
}

/* =================================================================
 *                    FONCTIONS D'AIDE ET DÉBOGAGE
 * ================================================================= */

/**
 * Affiche les informations d'un citoyen (debug)
 * @param citoyen - Citoyen à afficher
 */
void afficher_citoyen_debug(const Citoyen *citoyen) {
    if (citoyen == NULL) {
        g_print("Citoyen NULL\n");
        return;
    }
    
    g_print("=== CITOYEN DEBUG ===\n");
    g_print("ID: %d\n", citoyen->id);
    g_print("Nom: %s\n", citoyen->nom);
    g_print("Prénom: %s\n", citoyen->prenom);
    g_print("Email: %s\n", citoyen->email);
    g_print("Téléphone: %s\n", citoyen->telephone);
    g_print("Date naissance: %s\n", citoyen->date_naissance);
    g_print("Sexe: %s\n", citoyen->sexe);
    g_print("Ville: %s\n", citoyen->ville);
    g_print("Adresse: %s\n", citoyen->adresse);
    g_print("Mot de passe: [crypté] %s\n", citoyen->mot_de_passe);
    g_print("====================\n");
}

/**
 * Valide la cohérence d'une structure Citoyen
 * @param citoyen - Structure à valider
 * @param message_erreur - Buffer pour message d'erreur
 * @return gboolean - TRUE si structure valide
 */
gboolean valider_structure_citoyen(const Citoyen *citoyen, char *message_erreur) {
    if (citoyen == NULL) {
        if (message_erreur) strcpy(message_erreur, "Structure citoyen NULL");
        return FALSE;
    }
    
    // Vérifier les champs obligatoires
    if (strlen(citoyen->nom) == 0) {
        if (message_erreur) strcpy(message_erreur, "Nom requis");
        return FALSE;
    }
    
    if (strlen(citoyen->prenom) == 0) {
        if (message_erreur) strcpy(message_erreur, "Prénom requis");
        return FALSE;
    }
    
    if (!valider_email(citoyen->email)) {
        if (message_erreur) strcpy(message_erreur, "Format email invalide");
        return FALSE;
    }
    
    if (strlen(citoyen->telephone) > 0 && !valider_telephone(citoyen->telephone)) {
        if (message_erreur) strcpy(message_erreur, "Format téléphone invalide");
        return FALSE;
    }
    
    // Vérifier le sexe
    if (strcmp(citoyen->sexe, "Homme") != 0 && strcmp(citoyen->sexe, "Femme") != 0) {
        if (message_erreur) strcpy(message_erreur, "Sexe doit être 'Homme' ou 'Femme'");
        return FALSE;
    }
    
    if (message_erreur) strcpy(message_erreur, "Structure valide");
    return TRUE;
}

/**
 * Génère des données de test pour le développement
 * @param nb_citoyens - Nombre de citoyens de test à créer
 * @return gboolean - TRUE si génération réussie
 */
gboolean generer_donnees_test(int nb_citoyens) {
    const char *noms[] = {"Ben Ali", "Trabelsi", "Bouazizi", "Marzouki", "Essebsi", "Karoui", "Jomaa", "Chahed"};
    const char *prenoms[] = {"Mohamed", "Ahmed", "Fatima", "Aïcha", "Salim", "Leila", "Omar", "Nadia"};
    const char *villes[] = {"Tunis", "Sfax", "Sousse", "Kairouan", "Bizerte", "Gabès", "Ariana", "Monastir"};
    const char *sexes[] = {"Homme", "Femme"};
    
    int nb_noms = sizeof(noms) / sizeof(noms[0]);
    int nb_prenoms = sizeof(prenoms) / sizeof(prenoms[0]);
    int nb_villes = sizeof(villes) / sizeof(villes[0]);
    
    srand(time(NULL)); // Initialiser le générateur aléatoire
    
    for (int i = 0; i < nb_citoyens; i++) {
        Citoyen citoyen_test;
        
        // Générer des données aléatoires
        strcpy(citoyen_test.nom, noms[rand() % nb_noms]);
        strcpy(citoyen_test.prenom, prenoms[rand() % nb_prenoms]);
        
        // Email unique
        sprintf(citoyen_test.email, "%s.%s%d@example.tn", 
                citoyen_test.prenom, citoyen_test.nom, i + 1);
        
        // Téléphone
        sprintf(citoyen_test.telephone, "216%d%d%d%d%d%d%d%d", 
                rand() % 10, rand() % 10, rand() % 10, rand() % 10,
                rand() % 10, rand() % 10, rand() % 10, rand() % 10);
        
        // Date de naissance aléatoire
        sprintf(citoyen_test.date_naissance, "%02d/%02d/%d", 
                (rand() % 28) + 1, (rand() % 12) + 1, 1950 + (rand() % 50));
        
        // Sexe aléatoire
        strcpy(citoyen_test.sexe, sexes[rand() % 2]);
        
        // Ville aléatoire
        strcpy(citoyen_test.ville, villes[rand() % nb_villes]);
        
        // Adresse
        sprintf(citoyen_test.adresse, "%d Rue de la %s", (rand() % 200) + 1, citoyen_test.ville);
        
        // Mot de passe par défaut
        strcpy(citoyen_test.mot_de_passe, "123456");
        
        // Ajouter le citoyen
        if (!ajouter_citoyen(&citoyen_test)) {
            g_print("Erreur lors de la génération du citoyen %d\n", i + 1);
            return FALSE;
        }
    }
    
    g_print("Génération de %d citoyens de test terminée\n", nb_citoyens);
    return TRUE;
}