#include <gtk/gtk.h>
#include "citoyen.h"

/* Callbacks pour la fenêtre de login */
void on_btn_connexion_clicked(GtkButton *button, gpointer user_data);
void on_btn_inscription_clicked(GtkButton *button, gpointer user_data);

/* Callbacks pour la fenêtre d'inscription */
void on_btn_retour_register_clicked(GtkButton *button, gpointer user_data);
void on_btn_confirmer_register_clicked(GtkButton *button, gpointer user_data);
gboolean retour_vers_login(gpointer data);

/* Callbacks pour le dashboard */
void on_btn_ajouter_clicked(GtkButton *button, gpointer user_data);
void on_btn_modifier_clicked(GtkButton *button, gpointer user_data);
void on_btn_supprimer_clicked(GtkButton *button, gpointer user_data);

/* Callbacks pour les menus dashboard */
void on_menu_deconnexion_activate(GtkMenuItem *menuitem, gpointer user_data);
void on_menu_quitter_activate(GtkMenuItem *menuitem, gpointer user_data);

/* Fonctions pour gestion des citoyens */
void creer_fenetre_gestion_citoyen(int mode, Citoyen *citoyen);
void on_btn_sauvegarder_citoyen_clicked(GtkButton *button, gpointer user_data);
void on_btn_annuler_gestion_clicked(GtkButton *button, gpointer user_data);
void preremplir_formulaire_citoyen(GtkWidget *window, Citoyen *citoyen);

/* Fonctions utilitaires */
void connecter_signaux(void);
void charger_donnees_dashboard(void);
void mettre_a_jour_info_utilisateur(void);
void generer_nouveau_captcha_login(void);
void generer_nouveau_captcha_register(void);
gboolean aller_vers_dashboard(gpointer data);
void initialiser_captcha_inscription(void);

/* Callbacks pour les statistiques et factures */
void on_btn_statistiques_clicked(GtkButton *button, gpointer user_data);
void on_btn_calcul_facture_clicked(GtkButton *button, gpointer user_data);
void on_btn_calculer_facture_clicked(GtkButton *button, gpointer user_data);

/* Callbacks pour la recherche multi-critères */
void on_btn_rechercher_clicked(GtkButton *button, gpointer user_data);
void on_btn_effacer_recherche_clicked(GtkButton *button, gpointer user_data);
void on_btn_afficher_tous_clicked(GtkButton *button, gpointer user_data);
