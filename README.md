# 🚗 PARKY - Système de Gestion des Citoyens

[![GTK](https://img.shields.io/badge/GTK-2.0-blue.svg)](https://www.gtk.org/)
[![C](https://img.shields.io/badge/C-99-green.svg)](https://en.wikipedia.org/wiki/C99)
[![License](https://img.shields.io/badge/License-GPL--3.0-orange.svg)](LICENSE)
[![Tunisia](https://img.shields.io/badge/Made%20in-Tunisia%20🇹🇳-red.svg)](https://en.wikipedia.org/wiki/Tunisia)

Une application de bureau professionnelle pour la gestion des citoyens avec système d'authentification, CRUD complet et recherche avancée. Développée en C avec GTK+ 2.0.

## 📋 Fonctionnalités

### 🔐 Système d'Authentification
- **Connexion sécurisée** avec chiffrement des mots de passe (algorithme djb2)
- **Inscription** avec validation complète des données
- **Système de captcha** pour la sécurité

### 👥 Gestion des Citoyens (CRUD)
- ✅ **Ajouter** un nouveau citoyen
- ✅ **Modifier** les informations existantes
- ✅ **Supprimer** un citoyen
- ✅ **Afficher** tous les citoyens dans un TreeView

### 🔍 Recherche Multi-Critères
- **Recherche par ID** : Recherche exacte par identifiant
- **Recherche par Nom** : Recherche partielle insensible à la casse
- **Recherche par Email** : Validation et recherche d'email
- **Recherche par Téléphone** : Recherche par numéro de téléphone
- **Recherche par Ville** : Filtrage par gouvernorat tunisien

### 📊 Statistiques et Rapports
- **Statistiques démographiques** : Répartition hommes/femmes
- **Statistiques géographiques** : Distribution par gouvernorat
- **Calcul de factures** : Système de facturation mensuelle avec TVA

### 🇹🇳 Localisation Tunisienne
- **24 Gouvernorats** : Couverture complète de la Tunisie
- **Noms authentiques** : Prénoms et noms tunisiens réalistes
- **Adresses réelles** : Rues célèbres de Tunisie
- **Domaines .tn** : Emails avec extensions tunisiennes

## 🏗️ Architecture Technique

```
PARKY/
├── src/
│   ├── citoyen.h          # Structures et déclarations
│   ├── citoyen.c          # Logique métier (CRUD, auth, stats)
│   ├── callbacks.h        # Déclarations d'événements GTK
│   ├── callbacks.c        # Gestion des événements utilisateur
│   ├── interface.c        # Interface GTK générée par Glade
│   ├── main.c             # Point d'entrée de l'application
│   ├── support.c/h        # Fonctions utilitaires GTK
│   └── citoyens.txt       # Base de données (24 citoyens)
├── interface.glade        # Définition de l'interface utilisateur
├── Makefile.am            # Configuration de compilation
├── configure.in           # Configuration autotools
├── autogen.sh            # Script de compilation automatique
└── README.md             # Documentation du projet
```

## 🚀 Installation et Compilation

### Prérequis
```bash
# Ubuntu/Debian
sudo apt-get install build-essential autotools-dev automake
sudo apt-get install libgtk2.0-dev glade-gnome-dev

# Red Hat/CentOS
sudo yum install gcc autotools-dev automake
sudo yum install gtk2-devel libglade2-devel
```

### Compilation
```bash
# Cloner le projet
git clone https://github.com/aminemanai2003/gestion_citoyens.git
cd gestion_citoyens

# Méthode 1 : Avec autogen.sh (recommandé)
./autogen.sh
make
sudo make install

# Méthode 2 : Compilation manuelle
./configure
make
sudo make install

# Méthode 3 : Exécution directe
make
cd src
./interface
```

## 💾 Base de Données

### Format des Données
```
ID NOM PRENOM EMAIL TELEPHONE DATE_NAISSANCE SEXE VILLE ADRESSE MOT_DE_PASSE_CHIFFRE
```

### Exemple d'Enregistrement
```
1 Ahmed Ben_Ali ahmed.benali@gmail.com 20123456 15/03/1985 Homme Tunis Avenue_Habib_Bourguiba_12 1234567890123
```

### Gouvernorats Représentés
- Tunis, Ariana, Ben Arous, Manouba
- Nabeul, Zaghouan, Bizerte, Béja
- Jendouba, Kef, Siliana, Sousse
- Monastir, Mahdia, Sfax, Kairouan
- Kasserine, Sidi Bouzid, Gafsa, Tozeur
- Kebili, Gabès, Médenine, Tataouine

## 🖥️ Interface Utilisateur

### Fenêtres Principales
1. **Fenêtre de Connexion**
   - Champs email et mot de passe
   - Système de captcha mathématique
   - Lien vers inscription

2. **Fenêtre d'Inscription**
   - Formulaire complet (nom, prénom, email, téléphone, etc.)
   - Validation en temps réel
   - Sélection de gouvernorat

3. **Tableau de Bord**
   - TreeView avec colonnes triables
   - Boutons CRUD (Ajouter, Modifier, Supprimer)
   - Zone de recherche multi-critères
   - Boutons de statistiques et calculs

4. **Dialogues Modaux**
   - Calcul de facture mensuelle
   - Affichage des statistiques système
   - Confirmation de suppression

## 🛠️ Technologies Utilisées

- **Langage** : C (Standard C99)
- **GUI Framework** : GTK+ 2.0
- **Interface Designer** : Glade-2
- **Build System** : GNU Autotools (autoconf, automake)
- **Compilation** : GCC avec pkg-config
- **Base de Données** : Fichier texte structuré

## 🔒 Sécurité

- **Chiffrement des mots de passe** : Algorithme de hachage djb2
- **Validation des données** : Vérification de format pour tous les champs
- **Protection contre les injections** : Utilisation de fonctions sécurisées
- **Système de captcha** : Protection contre les bots

## 📈 Fonctionnalités Avancées

### Calcul de Facture
```c
typedef struct {
    int id_citoyen;
    char mois[20];
    float montant_base;
    float tva;
    float montant_total;
    char date_generation[20];
} FactureMensuelle;
```

### Statistiques Système
```c
typedef struct {
    int total_citoyens;
    int total_hommes;
    int total_femmes;
    float pourcentage_hommes;
    float pourcentage_femmes;
    float revenus_mensuels_totaux;
} StatistiquesSysteme;
```

## 🤝 Contribution

1. Fork le projet
2. Créer une branche (`git checkout -b feature/nouvelle-fonctionnalite`)
3. Commit les changements (`git commit -am 'Ajout nouvelle fonctionnalité'`)
4. Push la branche (`git push origin feature/nouvelle-fonctionnalite`)
5. Créer une Pull Request

## 📝 License

Ce projet est sous licence GPL-3.0. Voir le fichier [LICENSE](LICENSE) pour plus de détails.

## 👨‍💻 Auteur

**Amine Manai** - [GitHub](https://github.com/aminemanai2003)

## 🌟 Remerciements

- GTK Development Team pour le framework GUI
- Glade Interface Designer pour l'outil de conception
- GNU Project pour les outils de développement
- Communauté open-source tunisienne

---

*Développé avec ❤️ en Tunisie 🇹🇳*