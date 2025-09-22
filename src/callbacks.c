#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <gtk/gtk.h>
#include <string.h>
#include <ctype.h>

#include "callbacks.h"
#include "interface.h"
#include "support.h"
#include "citoyen.h"

/* Fonction de compatibilité pour strcasestr */
char *strcasestr_compat(const char *haystack, const char *needle)
{
    char *h, *n, *h_temp, *n_temp;
    size_t hlen, nlen;
    
    if (!haystack || !needle) return NULL;
    if (*needle == '\0') return (char*)haystack;
    
    hlen = strlen(haystack);
    nlen = strlen(needle);
    
    if (nlen > hlen) return NULL;
    
    /* Convertir en minuscules pour la comparaison */
    for (h = (char*)haystack; h <= haystack + hlen - nlen; h++) {
        h_temp = h;
        n_temp = (char*)needle;
        
        while (*n_temp && tolower(*h_temp) == tolower(*n_temp)) {
            h_temp++;
            n_temp++;
        }
        
        if (*n_temp == '\0') {
            return h;
        }
    }
    
    return NULL;
}

#ifndef strcasestr
#define strcasestr strcasestr_compat
#endif

/* Variables globales pour les fenêtres */
extern GtkWidget *login;
extern GtkWidget *register_window;
extern GtkWidget *dashboard;
extern GtkWidget *dialog_calcul_facture;
extern GtkWidget *dialog_statistiques;

/* Variable pour stocker l'utilisateur connecté */
static Citoyen utilisateur_connecte;

/* Variables pour le captcha */
static int captcha_reponse = 0;
static int captcha_reponse_register = 0;

/* Modes pour la gestion des citoyens */
typedef enum {
    MODE_AJOUTER,
    MODE_MODIFIER
} ModeCitoyen;

/* Variables globales pour la fenêtre de gestion */
static GtkWidget *fenetre_gestion = NULL;
static ModeCitoyen mode_courant = MODE_AJOUTER;
static Citoyen citoyen_a_modifier;

/* Fonction pour connecter tous les signaux */
void connecter_signaux()
{
    GtkWidget *btn_login, *btn_register, *btn_register_submit, *btn_back_to_login;
    
    /* Récupérer les boutons de la fenêtre de login */
    btn_login = lookup_widget(login, "btn_login");
    btn_register = lookup_widget(login, "btn_register");
    
    /* Récupérer les boutons de la fenêtre d'inscription */
    btn_register_submit = lookup_widget(register_window, "btn_register_submit");
    btn_back_to_login = lookup_widget(register_window, "btn_back_to_login");
    
    /* Connecter les signaux - fenêtre de login */
    if (btn_login) {
        g_signal_connect(G_OBJECT(btn_login), "clicked", 
                         G_CALLBACK(on_btn_connexion_clicked), NULL);
    }
    
    if (btn_register) {
        g_signal_connect(G_OBJECT(btn_register), "clicked", 
                         G_CALLBACK(on_btn_inscription_clicked), NULL);
    }
    
    /* Connecter les signaux - fenêtre d'inscription */
    if (btn_register_submit) {
        g_signal_connect(G_OBJECT(btn_register_submit), "clicked", 
                         G_CALLBACK(on_btn_confirmer_register_clicked), NULL);
    }
    
    if (btn_back_to_login) {
        g_signal_connect(G_OBJECT(btn_back_to_login), "clicked", 
                         G_CALLBACK(on_btn_retour_register_clicked), NULL);
    }
    
    /* Connecter les signaux - dashboard */
    GtkWidget *btn_ajouter, *btn_modifier, *btn_supprimer;
    
    btn_ajouter = lookup_widget(dashboard, "btn_ajouter");
    btn_modifier = lookup_widget(dashboard, "btn_modifier");
    btn_supprimer = lookup_widget(dashboard, "btn_supprimer");
    
    if (btn_ajouter) {
        g_signal_connect(G_OBJECT(btn_ajouter), "clicked", 
                         G_CALLBACK(on_btn_ajouter_clicked), NULL);
    }
    
    if (btn_modifier) {
        g_signal_connect(G_OBJECT(btn_modifier), "clicked", 
                         G_CALLBACK(on_btn_modifier_clicked), NULL);
    }
    
    if (btn_supprimer) {
        g_signal_connect(G_OBJECT(btn_supprimer), "clicked", 
                         G_CALLBACK(on_btn_supprimer_clicked), NULL);
    }
    
    /* Connecter les nouveaux boutons */
    GtkWidget *btn_statistiques, *btn_calcul_facture;
    
    btn_statistiques = lookup_widget(dashboard, "btn_statistiques");
    btn_calcul_facture = lookup_widget(dashboard, "btn_calcul_facture");
    
    if (btn_statistiques) {
        g_signal_connect(G_OBJECT(btn_statistiques), "clicked", 
                         G_CALLBACK(on_btn_statistiques_clicked), NULL);
    }
    
    if (btn_calcul_facture) {
        g_signal_connect(G_OBJECT(btn_calcul_facture), "clicked", 
                         G_CALLBACK(on_btn_calcul_facture_clicked), NULL);
    }
    
    /* Connecter les signaux - menu dashboard */
    GtkWidget *menu_deconnexion, *menu_quitter;
    
    menu_deconnexion = lookup_widget(dashboard, "menu_deconnexion");
    menu_quitter = lookup_widget(dashboard, "menu_quitter");
    
    if (menu_deconnexion) {
        g_signal_connect(G_OBJECT(menu_deconnexion), "activate", 
                         G_CALLBACK(on_menu_deconnexion_activate), NULL);
    }
    
    if (menu_quitter) {
        g_signal_connect(G_OBJECT(menu_quitter), "activate", 
                         G_CALLBACK(on_menu_quitter_activate), NULL);
    }

    /* Initialiser les captchas */
    generer_nouveau_captcha_login();
    generer_nouveau_captcha_register();
}

/* Génère un nouveau captcha pour la page de login */
void generer_nouveau_captcha_login()
{
    GtkWidget *label_captcha;
    char question[100];
    
    /* Initialiser le générateur aléatoire */
    srand(time(NULL));
    
    label_captcha = lookup_widget(login, "label_captcha_login");
    if (label_captcha) {
        generer_captcha(question, &captcha_reponse);
        gtk_label_set_text(GTK_LABEL(label_captcha), question);
    }
}

/* Génère un nouveau captcha pour la page d'inscription */
void generer_nouveau_captcha_register()
{
    GtkWidget *label_captcha;
    char question[100];
    
    /* Initialiser le générateur aléatoire */
    srand(time(NULL) + 1);
    
    label_captcha = lookup_widget(register_window, "label_captcha_register");
    if (label_captcha) {
        generer_captcha(question, &captcha_reponse_register);
        gtk_label_set_text(GTK_LABEL(label_captcha), question);
    }
}

/* Fonction pour aller vers le dashboard */
gboolean aller_vers_dashboard(gpointer data)
{
    /* Cacher la fenêtre de login */
    gtk_widget_hide(login);
    
    /* Afficher le tableau de bord */
    gtk_widget_show(dashboard);
    
    /* Charger les données dans le dashboard */
    charger_donnees_dashboard();
    
    return FALSE; /* Arrêter le timeout */
}

/* Callback pour le bouton Se connecter */
void on_btn_connexion_clicked(GtkButton *button, gpointer user_data)
{
    GtkWidget *entry_login, *entry_password, *entry_captcha, *label_status, *label_captcha;
    const gchar *username, *password, *captcha_input;
    int captcha_value;
    
    /* Récupérer les widgets de saisie */
    entry_login = lookup_widget(login, "entry_email");
    entry_password = lookup_widget(login, "entry_password");
    entry_captcha = lookup_widget(login, "entry_captcha_login");
    label_status = lookup_widget(login, "label_status_login");
    label_captcha = lookup_widget(login, "label_captcha_login");
    
    /* Récupérer les valeurs saisies */
    username = gtk_entry_get_text(GTK_ENTRY(entry_login));
    password = gtk_entry_get_text(GTK_ENTRY(entry_password));
    captcha_input = gtk_entry_get_text(GTK_ENTRY(entry_captcha));
    
    /* Vérifier que tous les champs sont remplis */
    if (!username || strlen(username) == 0) {
        gtk_label_set_markup(GTK_LABEL(label_status), "<span foreground='red'>Veuillez saisir votre email</span>");
        return;
    }
    
    if (!password || strlen(password) == 0) {
        gtk_label_set_markup(GTK_LABEL(label_status), "<span foreground='red'>Veuillez saisir votre mot de passe</span>");
        return;
    }
    
    if (!captcha_input || strlen(captcha_input) == 0) {
        gtk_label_set_markup(GTK_LABEL(label_status), "<span foreground='red'>Veuillez résoudre le captcha</span>");
        return;
    }
    
    /* Vérifier le captcha */
    captcha_value = atoi(captcha_input);
    if (captcha_value != captcha_reponse) {
        gtk_label_set_markup(GTK_LABEL(label_status), "<span foreground='red'>Captcha incorrect</span>");
        gtk_entry_set_text(GTK_ENTRY(entry_captcha), "");
        /* Générer nouveau captcha */
        generer_nouveau_captcha_login();
        return;
    }
    
    /* Vérifier la connexion */
    if (authentifier_citoyen(username, password, &utilisateur_connecte)) {
        /* Connexion réussie */
        gtk_label_set_markup(GTK_LABEL(label_status), "<span foreground='green'>Connexion réussie !</span>");
        
        /* Attendre un peu puis masquer */
        g_timeout_add_seconds(1, (GSourceFunc)aller_vers_dashboard, NULL);
    } else {
        /* Connexion échouée */
        gtk_label_set_markup(GTK_LABEL(label_status), "<span foreground='red'>Email ou mot de passe incorrect</span>");
        
        /* Effacer les champs */
        gtk_entry_set_text(GTK_ENTRY(entry_password), "");
        gtk_entry_set_text(GTK_ENTRY(entry_captcha), "");
        
        /* Générer nouveau captcha */
        generer_nouveau_captcha_login();
    }
}

/* Callback pour le bouton S'inscrire */
void on_btn_inscription_clicked(GtkButton *button, gpointer user_data)
{
    /* Cacher la fenêtre de login */
    gtk_widget_hide(login);
    
    /* Afficher la fenêtre d'inscription */
    gtk_widget_show(register_window);
}

/* Callback pour le bouton Retour dans la fenêtre d'inscription */
void on_btn_retour_register_clicked(GtkButton *button, gpointer user_data)
{
    /* Cacher la fenêtre d'inscription */
    gtk_widget_hide(register_window);
    
    /* Afficher la fenêtre de login */
    gtk_widget_show(login);
}

/* Callback pour le bouton Confirmer dans la fenêtre d'inscription */
void on_btn_confirmer_register_clicked(GtkButton *button, gpointer user_data)
{
    GtkWidget *entry_nom, *entry_prenom, *entry_email, *entry_tel, *entry_password;
    GtkWidget *textview_adresse, *combo_ville, *calendar, *radio_homme;
    GtkWidget *entry_captcha;
    const gchar *nom, *prenom, *email, *telephone, *password, *ville;
    const gchar *reponse_captcha_str;
    gchar date_str[11];
    Citoyen nouveau_citoyen;
    guint year, month, day;
    int reponse_captcha;
    
    /* Récupérer tous les widgets */
    entry_nom = lookup_widget(register_window, "entry_nom");
    entry_prenom = lookup_widget(register_window, "entry_prenom");
    entry_email = lookup_widget(register_window, "entry_email_register");
    entry_tel = lookup_widget(register_window, "entry_telephone");
    entry_password = lookup_widget(register_window, "entry_password_register");
    textview_adresse = lookup_widget(register_window, "textview_adresse");
    combo_ville = lookup_widget(register_window, "combo_ville");
    calendar = lookup_widget(register_window, "calendar_naissance");
    radio_homme = lookup_widget(register_window, "radio_homme");
    entry_captcha = lookup_widget(register_window, "entry_captcha_register");
    
    /* Récupérer les valeurs */
    nom = entry_nom ? gtk_entry_get_text(GTK_ENTRY(entry_nom)) : "";
    prenom = entry_prenom ? gtk_entry_get_text(GTK_ENTRY(entry_prenom)) : "";
    email = entry_email ? gtk_entry_get_text(GTK_ENTRY(entry_email)) : "";
    telephone = entry_tel ? gtk_entry_get_text(GTK_ENTRY(entry_tel)) : "";
    password = entry_password ? gtk_entry_get_text(GTK_ENTRY(entry_password)) : "";
    ville = combo_ville ? gtk_combo_box_get_active_text(GTK_COMBO_BOX(combo_ville)) : "";
    reponse_captcha_str = entry_captcha ? gtk_entry_get_text(GTK_ENTRY(entry_captcha)) : "";
    
    /* Récupérer le widget de statut */
    GtkWidget *label_status = lookup_widget(register_window, "label_status_register");
    
    /* Valider les champs obligatoires */
    if (!nom || strlen(nom) == 0) {
        gtk_label_set_markup(GTK_LABEL(label_status), "<span foreground='red'>Veuillez saisir le nom</span>");
        return;
    }
    
    if (!prenom || strlen(prenom) == 0) {
        gtk_label_set_markup(GTK_LABEL(label_status), "<span foreground='red'>Veuillez saisir le prénom</span>");
        return;
    }
    
    if (!email || strlen(email) == 0) {
        gtk_label_set_markup(GTK_LABEL(label_status), "<span foreground='red'>Veuillez saisir l'email</span>");
        return;
    }
    
    if (!password || strlen(password) == 0) {
        gtk_label_set_markup(GTK_LABEL(label_status), "<span foreground='red'>Veuillez saisir le mot de passe</span>");
        return;
    }
    
    if (!reponse_captcha_str || strlen(reponse_captcha_str) == 0) {
        gtk_label_set_markup(GTK_LABEL(label_status), "<span foreground='red'>Veuillez résoudre le captcha</span>");
        return;
    }
    
    /* Vérifier le captcha */
    reponse_captcha = atoi(reponse_captcha_str);
    if (reponse_captcha != captcha_reponse_register) {
        gtk_label_set_markup(GTK_LABEL(label_status), "<span foreground='red'>Captcha incorrect</span>");
        gtk_entry_set_text(GTK_ENTRY(entry_captcha), "");
        generer_nouveau_captcha_register();
        return;
    }
    
    /* Récupérer la date du calendar */
    if (calendar) {
        gtk_calendar_get_date(GTK_CALENDAR(calendar), &year, &month, &day);
        g_snprintf(date_str, sizeof(date_str), "%02d/%02d/%04d", day, month + 1, year);
    } else {
        strcpy(date_str, "01/01/2000");
    }
    
    /* Récupérer l'adresse du textview */
    gchar *adresse = "";
    if (textview_adresse) {
        GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(textview_adresse));
        GtkTextIter start, end;
        gtk_text_buffer_get_bounds(buffer, &start, &end);
        adresse = gtk_text_buffer_get_text(buffer, &start, &end, FALSE);
    }
    
    /* Préparer les données du nouveau citoyen */
    nouveau_citoyen.id = 0; /* Sera généré automatiquement */
    
    /* Nettoyer et valider les données */
    strncpy(nouveau_citoyen.nom, nom, MAX_STRING - 1);
    nouveau_citoyen.nom[MAX_STRING - 1] = '\0';
    
    strncpy(nouveau_citoyen.prenom, prenom, MAX_STRING - 1);
    nouveau_citoyen.prenom[MAX_STRING - 1] = '\0';
    
    strncpy(nouveau_citoyen.email, email, MAX_STRING - 1);
    nouveau_citoyen.email[MAX_STRING - 1] = '\0';
    
    strncpy(nouveau_citoyen.telephone, telephone, 19);
    nouveau_citoyen.telephone[19] = '\0';
    
    strncpy(nouveau_citoyen.date_naissance, date_str, 10);
    nouveau_citoyen.date_naissance[10] = '\0';
    
    /* Assurer le sexe */
    if (radio_homme && gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(radio_homme))) {
        strcpy(nouveau_citoyen.sexe, "Homme");
    } else {
        strcpy(nouveau_citoyen.sexe, "Femme");
    }
    
    /* Nettoyer le nom de ville (remplacer espaces par underscores si nécessaire) */
    if (ville && strlen(ville) > 0) {
        strncpy(nouveau_citoyen.ville, ville, MAX_STRING - 1);
        nouveau_citoyen.ville[MAX_STRING - 1] = '\0';
    } else {
        strcpy(nouveau_citoyen.ville, "NonSpecifiee");
    }
    
    /* Nettoyer l'adresse et remplacer les espaces par des underscores */
    if (adresse && strlen(adresse) > 0) {
        strncpy(nouveau_citoyen.adresse, adresse, MAX_ADRESSE - 1);
        nouveau_citoyen.adresse[MAX_ADRESSE - 1] = '\0';
        /* Remplacer espaces par underscores */
        for (int i = 0; nouveau_citoyen.adresse[i] != '\0'; i++) {
            if (nouveau_citoyen.adresse[i] == ' ') {
                nouveau_citoyen.adresse[i] = '_';
            }
        }
    } else {
        strcpy(nouveau_citoyen.adresse, "Adresse_non_specifiee");
    }
    
    /* Copier le mot de passe (sera crypté par ajouter_citoyen) */
    strncpy(nouveau_citoyen.mot_de_passe, password, MAX_STRING - 1);
    nouveau_citoyen.mot_de_passe[MAX_STRING - 1] = '\0';
    
    /* Ajouter le citoyen */
    if (ajouter_citoyen(&nouveau_citoyen)) {
        gtk_label_set_markup(GTK_LABEL(label_status), "<span foreground='green'>Inscription réussie ! Redirection...</span>");
        
        /* Effacer le formulaire après un délai */
        g_timeout_add_seconds(2, (GSourceFunc)retour_vers_login, NULL);
    } else {
        gtk_label_set_markup(GTK_LABEL(label_status), "<span foreground='red'>Erreur: Email peut-être déjà utilisé</span>");
        generer_nouveau_captcha_register();
    }
    
    /* Libérer la mémoire de l'adresse */
    if (textview_adresse && adresse) {
        g_free(adresse);
    }
}



/* Fonction callback pour retourner vers la fenêtre de login */
gboolean retour_vers_login(gpointer data)
{
    /* Cacher la fenêtre d'inscription */
    gtk_widget_hide(register_window);
    
    /* Afficher la fenêtre de login */
    gtk_widget_show(login);
    
    return FALSE; /* Arrêter le timeout */
}

/* Fonction pour mettre à jour les informations utilisateur dans le dashboard */
void mettre_a_jour_info_utilisateur()
{
    GtkWidget *label_bienvenue, *label_id_citoyen;
    gchar *texte_bienvenue, *texte_id;
    
    /* Récupérer les widgets */
    label_bienvenue = lookup_widget(dashboard, "label_bienvenue");
    label_id_citoyen = lookup_widget(dashboard, "label_id_citoyen");
    
    if (label_bienvenue && utilisateur_connecte.nom[0] != '\0') {
        /* Créer le texte de bienvenue avec le nom et prénom */
        texte_bienvenue = g_strdup_printf("Bienvenue, %s %s", 
                                         utilisateur_connecte.prenom, 
                                         utilisateur_connecte.nom);
        gtk_label_set_text(GTK_LABEL(label_bienvenue), texte_bienvenue);
        g_free(texte_bienvenue);
    }
    
    if (label_id_citoyen && utilisateur_connecte.id > 0) {
        /* Créer le texte d'ID */
        texte_id = g_strdup_printf("ID Citoyen: #%05d", utilisateur_connecte.id);
        gtk_label_set_text(GTK_LABEL(label_id_citoyen), texte_id);
        g_free(texte_id);
    }
}

/* Fonction pour charger les données dans le dashboard */
void charger_donnees_dashboard()
{
    GtkWidget *treeview, *label_nb_citoyens;
    GtkListStore *store;
    GtkTreeIter iter;
    GtkTreeViewColumn *column;
    GtkCellRenderer *renderer;
    Citoyen citoyens[MAX_CITOYENS];
    int nb_citoyens, i;
    
    /* Récupérer le TreeView */
    treeview = lookup_widget(dashboard, "treeview_citoyens");
    if (!treeview) {
        g_print("TreeView non trouvé!\n");
        return;
    }
    
    /* Vérifier si les colonnes existent déjà */
    GList *columns = gtk_tree_view_get_columns(GTK_TREE_VIEW(treeview));
    if (g_list_length(columns) == 0) {
        /* Créer les colonnes du TreeView */
        
        /* Colonne ID */
        renderer = gtk_cell_renderer_text_new();
        column = gtk_tree_view_column_new_with_attributes("ID", renderer, "text", 0, NULL);
        gtk_tree_view_append_column(GTK_TREE_VIEW(treeview), column);
        
        /* Colonne Nom */
        renderer = gtk_cell_renderer_text_new();
        column = gtk_tree_view_column_new_with_attributes("Nom", renderer, "text", 1, NULL);
        gtk_tree_view_append_column(GTK_TREE_VIEW(treeview), column);
        
        /* Colonne Prénom */
        renderer = gtk_cell_renderer_text_new();
        column = gtk_tree_view_column_new_with_attributes("Prénom", renderer, "text", 2, NULL);
        gtk_tree_view_append_column(GTK_TREE_VIEW(treeview), column);
        
        /* Colonne Email */
        renderer = gtk_cell_renderer_text_new();
        column = gtk_tree_view_column_new_with_attributes("Email", renderer, "text", 3, NULL);
        gtk_tree_view_append_column(GTK_TREE_VIEW(treeview), column);
        
        /* Colonne Téléphone */
        renderer = gtk_cell_renderer_text_new();
        column = gtk_tree_view_column_new_with_attributes("Téléphone", renderer, "text", 4, NULL);
        gtk_tree_view_append_column(GTK_TREE_VIEW(treeview), column);
        
        /* Colonne Ville */
        renderer = gtk_cell_renderer_text_new();
        column = gtk_tree_view_column_new_with_attributes("Ville", renderer, "text", 5, NULL);
        gtk_tree_view_append_column(GTK_TREE_VIEW(treeview), column);
    }
    g_list_free(columns);
    
    /* Créer le modèle de données */
    store = gtk_list_store_new(6, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, 
                              G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    
    /* Charger tous les citoyens */
    nb_citoyens = lire_tous_citoyens(citoyens, MAX_CITOYENS);
    g_print("%d citoyens chargés depuis le fichier\n", nb_citoyens);
    
    if (nb_citoyens > 0) {
        for (i = 0; i < nb_citoyens; i++) {
            gchar *id_str = g_strdup_printf("%d", citoyens[i].id);
            gtk_list_store_append(store, &iter);
            gtk_list_store_set(store, &iter,
                              0, id_str,
                              1, citoyens[i].nom,
                              2, citoyens[i].prenom,
                              3, citoyens[i].email,
                              4, citoyens[i].telephone,
                              5, citoyens[i].ville,
                              -1);
            g_free(id_str);
        }
    }
    
    /* Appliquer le modèle au TreeView */
    gtk_tree_view_set_model(GTK_TREE_VIEW(treeview), GTK_TREE_MODEL(store));
    g_object_unref(store);
    
    /* Mettre à jour le compteur - ignorer si le widget n'existe pas */
    label_nb_citoyens = lookup_widget(dashboard, "label_nb_citoyens");
    if (label_nb_citoyens) {
        gchar *text = g_strdup_printf("Nombre de citoyens : %d", nb_citoyens);
        gtk_label_set_text(GTK_LABEL(label_nb_citoyens), text);
        g_free(text);
    }
    
    /* Mettre à jour les informations de l'utilisateur connecté */
    mettre_a_jour_info_utilisateur();
}

/* =====================================================================
 *                   GESTION FENÊTRE CITOYEN
 * ===================================================================== */

/* Fonction pour créer la fenêtre de gestion citoyen */
void creer_fenetre_gestion_citoyen(int mode, Citoyen *citoyen)
{
    GtkWidget *window;
    GtkWidget *vbox_main;
    GtkWidget *label_titre;
    GtkWidget *table_form;
    GtkWidget *hbox_buttons;
    
    /* Variables pour les champs */
    GtkWidget *label_id, *entry_id;
    GtkWidget *label_nom, *entry_nom;
    GtkWidget *label_prenom, *entry_prenom;
    GtkWidget *label_motdepasse, *entry_motdepasse;
    GtkWidget *label_email, *entry_email;
    GtkWidget *label_telephone, *entry_telephone;
    GtkWidget *label_genre, *hbox_genre, *radio_male, *radio_femelle;
    GtkWidget *label_date, *hbox_date;
    GtkWidget *spin_jour, *spin_mois, *spin_annee;
    GtkWidget *label_ville, *combo_ville;
    GtkWidget *btn_modifier, *btn_annuler, *btn_ajouter;
    
    mode_courant = (ModeCitoyen)mode;
    if (citoyen != NULL) {
        citoyen_a_modifier = *citoyen;
    }
    
    /* Créer la fenêtre */
    window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window), mode == MODE_AJOUTER ? "Ajouter Citoyen" : "Modifier Citoyen");
    gtk_window_set_default_size(GTK_WINDOW(window), 450, 600);
    gtk_window_set_position(GTK_WINDOW(window), GTK_WIN_POS_CENTER);
    gtk_window_set_modal(GTK_WINDOW(window), TRUE);
    gtk_window_set_transient_for(GTK_WINDOW(window), GTK_WINDOW(dashboard));
    
    fenetre_gestion = window;
    
    /* Container principal */
    vbox_main = gtk_vbox_new(FALSE, 10);
    gtk_container_add(GTK_CONTAINER(window), vbox_main);
    gtk_container_set_border_width(GTK_CONTAINER(vbox_main), 20);
    
    /* Titre */
    label_titre = gtk_label_new(mode == MODE_AJOUTER ? "<b>Ajouter un Nouveau Citoyen</b>" : "<b>Modifier les Informations du Citoyen</b>");
    gtk_label_set_use_markup(GTK_LABEL(label_titre), TRUE);
    gtk_box_pack_start(GTK_BOX(vbox_main), label_titre, FALSE, FALSE, 0);
    
    /* Table pour le formulaire */
    table_form = gtk_table_new(9, 2, FALSE);
    gtk_table_set_row_spacings(GTK_TABLE(table_form), 10);
    gtk_table_set_col_spacings(GTK_TABLE(table_form), 10);
    gtk_box_pack_start(GTK_BOX(vbox_main), table_form, TRUE, TRUE, 0);
    
    int row = 0;
    
    /* ID Field */
    label_id = gtk_label_new("Saisir votre Identifiant:");
    gtk_misc_set_alignment(GTK_MISC(label_id), 0, 0.5);
    gtk_table_attach(GTK_TABLE(table_form), label_id, 0, 1, row, row+1, GTK_FILL, GTK_FILL, 0, 0);
    entry_id = gtk_entry_new();
    gtk_table_attach(GTK_TABLE(table_form), entry_id, 1, 2, row, row+1, GTK_EXPAND | GTK_FILL, GTK_FILL, 0, 0);
    g_object_set_data(G_OBJECT(window), "entry_id", entry_id);
    row++;
    
    /* Nom */
    label_nom = gtk_label_new("Nom:");
    gtk_misc_set_alignment(GTK_MISC(label_nom), 0, 0.5);
    gtk_table_attach(GTK_TABLE(table_form), label_nom, 0, 1, row, row+1, GTK_FILL, GTK_FILL, 0, 0);
    entry_nom = gtk_entry_new();
    gtk_table_attach(GTK_TABLE(table_form), entry_nom, 1, 2, row, row+1, GTK_EXPAND | GTK_FILL, GTK_FILL, 0, 0);
    g_object_set_data(G_OBJECT(window), "entry_nom", entry_nom);
    row++;
    
    /* Prénom */
    label_prenom = gtk_label_new("Prénom:");
    gtk_misc_set_alignment(GTK_MISC(label_prenom), 0, 0.5);
    gtk_table_attach(GTK_TABLE(table_form), label_prenom, 0, 1, row, row+1, GTK_FILL, GTK_FILL, 0, 0);
    entry_prenom = gtk_entry_new();
    gtk_table_attach(GTK_TABLE(table_form), entry_prenom, 1, 2, row, row+1, GTK_EXPAND | GTK_FILL, GTK_FILL, 0, 0);
    g_object_set_data(G_OBJECT(window), "entry_prenom", entry_prenom);
    row++;
    
    /* Mot de passe */
    label_motdepasse = gtk_label_new("Mot de Passe:");
    gtk_misc_set_alignment(GTK_MISC(label_motdepasse), 0, 0.5);
    gtk_table_attach(GTK_TABLE(table_form), label_motdepasse, 0, 1, row, row+1, GTK_FILL, GTK_FILL, 0, 0);
    entry_motdepasse = gtk_entry_new();
    gtk_entry_set_visibility(GTK_ENTRY(entry_motdepasse), FALSE);
    gtk_table_attach(GTK_TABLE(table_form), entry_motdepasse, 1, 2, row, row+1, GTK_EXPAND | GTK_FILL, GTK_FILL, 0, 0);
    g_object_set_data(G_OBJECT(window), "entry_motdepasse", entry_motdepasse);
    row++;
    
    /* Email */
    label_email = gtk_label_new("Email:");
    gtk_misc_set_alignment(GTK_MISC(label_email), 0, 0.5);
    gtk_table_attach(GTK_TABLE(table_form), label_email, 0, 1, row, row+1, GTK_FILL, GTK_FILL, 0, 0);
    entry_email = gtk_entry_new();
    gtk_table_attach(GTK_TABLE(table_form), entry_email, 1, 2, row, row+1, GTK_EXPAND | GTK_FILL, GTK_FILL, 0, 0);
    g_object_set_data(G_OBJECT(window), "entry_email", entry_email);
    row++;
    
    /* Téléphone */
    label_telephone = gtk_label_new("Téléphone:");
    gtk_misc_set_alignment(GTK_MISC(label_telephone), 0, 0.5);
    gtk_table_attach(GTK_TABLE(table_form), label_telephone, 0, 1, row, row+1, GTK_FILL, GTK_FILL, 0, 0);
    entry_telephone = gtk_entry_new();
    gtk_table_attach(GTK_TABLE(table_form), entry_telephone, 1, 2, row, row+1, GTK_EXPAND | GTK_FILL, GTK_FILL, 0, 0);
    g_object_set_data(G_OBJECT(window), "entry_telephone", entry_telephone);
    row++;
    
    /* Genre */
    label_genre = gtk_label_new("Genre:");
    gtk_misc_set_alignment(GTK_MISC(label_genre), 0, 0.5);
    gtk_table_attach(GTK_TABLE(table_form), label_genre, 0, 1, row, row+1, GTK_FILL, GTK_FILL, 0, 0);
    hbox_genre = gtk_hbox_new(FALSE, 10);
    radio_male = gtk_radio_button_new_with_label(NULL, "Male");
    radio_femelle = gtk_radio_button_new_with_label_from_widget(GTK_RADIO_BUTTON(radio_male), "Femelle");
    gtk_box_pack_start(GTK_BOX(hbox_genre), radio_male, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_genre), radio_femelle, FALSE, FALSE, 0);
    gtk_table_attach(GTK_TABLE(table_form), hbox_genre, 1, 2, row, row+1, GTK_EXPAND | GTK_FILL, GTK_FILL, 0, 0);
    g_object_set_data(G_OBJECT(window), "radio_male", radio_male);
    g_object_set_data(G_OBJECT(window), "radio_femelle", radio_femelle);
    row++;
    
    /* Date de naissance */
    label_date = gtk_label_new("Date de naissance:");
    gtk_misc_set_alignment(GTK_MISC(label_date), 0, 0.5);
    gtk_table_attach(GTK_TABLE(table_form), label_date, 0, 1, row, row+1, GTK_FILL, GTK_FILL, 0, 0);
    hbox_date = gtk_hbox_new(FALSE, 5);
    
    /* Jour */
    GtkWidget *label_jour = gtk_label_new("Jour");
    spin_jour = gtk_spin_button_new_with_range(1, 31, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_jour), 1);
    
    /* Mois */
    GtkWidget *label_mois = gtk_label_new("Mois");
    spin_mois = gtk_spin_button_new_with_range(1, 12, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_mois), 1);
    
    /* Année */
    GtkWidget *label_annee = gtk_label_new("Année");
    spin_annee = gtk_spin_button_new_with_range(1900, 2025, 1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_annee), 1990);
    
    gtk_box_pack_start(GTK_BOX(hbox_date), label_jour, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_date), spin_jour, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_date), label_mois, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_date), spin_mois, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_date), label_annee, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(hbox_date), spin_annee, FALSE, FALSE, 0);
    
    gtk_table_attach(GTK_TABLE(table_form), hbox_date, 1, 2, row, row+1, GTK_EXPAND | GTK_FILL, GTK_FILL, 0, 0);
    g_object_set_data(G_OBJECT(window), "spin_jour", spin_jour);
    g_object_set_data(G_OBJECT(window), "spin_mois", spin_mois);
    g_object_set_data(G_OBJECT(window), "spin_annee", spin_annee);
    row++;
    
    /* Ville */
    label_ville = gtk_label_new("Ville:");
    gtk_misc_set_alignment(GTK_MISC(label_ville), 0, 0.5);
    gtk_table_attach(GTK_TABLE(table_form), label_ville, 0, 1, row, row+1, GTK_FILL, GTK_FILL, 0, 0);
    combo_ville = gtk_combo_box_entry_new_text();
    /* Ajouter quelques villes */
    gtk_combo_box_append_text(GTK_COMBO_BOX(combo_ville), "Paris");
    gtk_combo_box_append_text(GTK_COMBO_BOX(combo_ville), "Lyon");
    gtk_combo_box_append_text(GTK_COMBO_BOX(combo_ville), "Marseille");
    gtk_combo_box_append_text(GTK_COMBO_BOX(combo_ville), "Toulouse");
    gtk_combo_box_append_text(GTK_COMBO_BOX(combo_ville), "Nice");
    gtk_combo_box_append_text(GTK_COMBO_BOX(combo_ville), "Nantes");
    gtk_table_attach(GTK_TABLE(table_form), combo_ville, 1, 2, row, row+1, GTK_EXPAND | GTK_FILL, GTK_FILL, 0, 0);
    g_object_set_data(G_OBJECT(window), "combo_ville", combo_ville);
    
    /* Boutons */
    hbox_buttons = gtk_hbox_new(FALSE, 10);
    gtk_box_pack_start(GTK_BOX(vbox_main), hbox_buttons, FALSE, FALSE, 10);
    
    if (mode == MODE_MODIFIER) {
        btn_modifier = gtk_button_new_with_label("Modifier");
        gtk_box_pack_start(GTK_BOX(hbox_buttons), btn_modifier, TRUE, TRUE, 0);
        g_signal_connect(G_OBJECT(btn_modifier), "clicked", G_CALLBACK(on_btn_sauvegarder_citoyen_clicked), window);
    } else {
        btn_ajouter = gtk_button_new_with_label("Ajouter");
        gtk_box_pack_start(GTK_BOX(hbox_buttons), btn_ajouter, TRUE, TRUE, 0);
        g_signal_connect(G_OBJECT(btn_ajouter), "clicked", G_CALLBACK(on_btn_sauvegarder_citoyen_clicked), window);
    }
    
    btn_annuler = gtk_button_new_with_label("Annuler");
    gtk_box_pack_start(GTK_BOX(hbox_buttons), btn_annuler, TRUE, TRUE, 0);
    g_signal_connect(G_OBJECT(btn_annuler), "clicked", G_CALLBACK(on_btn_annuler_gestion_clicked), window);
    
    /* Préremplir les champs si on est en mode modification */
    if (mode == MODE_MODIFIER && citoyen != NULL) {
        preremplir_formulaire_citoyen(window, citoyen);
    }
    
    /* Afficher la fenêtre */
    gtk_widget_show_all(window);
    
    /* Connecter le signal de fermeture */
    g_signal_connect(G_OBJECT(window), "delete-event", G_CALLBACK(gtk_widget_destroy), NULL);
}

/* =====================================================================
 *                     CALLBACKS DASHBOARD BUTTONS
 * ===================================================================== */

/* Callback pour le bouton Ajouter Information */
void on_btn_ajouter_clicked(GtkButton *button, gpointer user_data)
{
    /* Créer la fenêtre de gestion citoyen pour ajout */
    creer_fenetre_gestion_citoyen(MODE_AJOUTER, NULL);
}

/* Callback pour le bouton Modifier */
void on_btn_modifier_clicked(GtkButton *button, gpointer user_data)
{
    GtkWidget *treeview;
    GtkTreeSelection *selection;
    GtkTreeModel *model;
    GtkTreeIter iter;
    GtkWidget *dialog;
    GtkWidget *parent_window;
    gint id_citoyen;
    Citoyen citoyen_a_modifier;
    
    /* Récupérer la fenêtre parent */
    parent_window = gtk_widget_get_toplevel(GTK_WIDGET(button));
    
    /* Récupérer le TreeView */
    treeview = lookup_widget(dashboard, "treeview_citoyens");
    if (!treeview) {
        dialog = gtk_message_dialog_new(GTK_WINDOW(parent_window),
                                       GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                       GTK_MESSAGE_ERROR,
                                       GTK_BUTTONS_OK,
                                       "Erreur: Impossible de trouver la liste des citoyens.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }
    
    /* Obtenir la sélection */
    selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(treeview));
    if (!gtk_tree_selection_get_selected(selection, &model, &iter)) {
        dialog = gtk_message_dialog_new(GTK_WINDOW(parent_window),
                                       GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                       GTK_MESSAGE_WARNING,
                                       GTK_BUTTONS_OK,
                                       "Veuillez sélectionner un citoyen à modifier.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }
    
    /* Récupérer l'ID du citoyen sélectionné */
    gchar *id_str;
    gtk_tree_model_get(model, &iter, 0, &id_str, -1);
    id_citoyen = atoi(id_str);
    g_free(id_str);
    
    /* Charger les données du citoyen */
    if (!trouver_citoyen_par_id(id_citoyen, &citoyen_a_modifier)) {
        dialog = gtk_message_dialog_new(GTK_WINDOW(parent_window),
                                       GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                       GTK_MESSAGE_ERROR,
                                       GTK_BUTTONS_OK,
                                       "Erreur: Impossible de charger les données du citoyen.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }
    
    /* Créer la fenêtre de modification avec les données pré-remplies */
    creer_fenetre_gestion_citoyen(MODE_MODIFIER, &citoyen_a_modifier);
}

/* Callback pour le bouton Supprimer */
void on_btn_supprimer_clicked(GtkButton *button, gpointer user_data)
{
    GtkWidget *treeview;
    GtkTreeSelection *selection;
    GtkTreeModel *model;
    GtkTreeIter iter;
    GtkWidget *dialog;
    GtkWidget *parent_window;
    gint id_citoyen;
    gchar *nom_citoyen, *prenom_citoyen;
    int response;
    
    /* Récupérer la fenêtre parent */
    parent_window = gtk_widget_get_toplevel(GTK_WIDGET(button));
    
    /* Récupérer le TreeView */
    treeview = lookup_widget(dashboard, "treeview_citoyens");
    if (!treeview) {
        dialog = gtk_message_dialog_new(GTK_WINDOW(parent_window),
                                       GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                       GTK_MESSAGE_ERROR,
                                       GTK_BUTTONS_OK,
                                       "Erreur: Impossible de trouver la liste des citoyens.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }
    
    /* Obtenir la sélection */
    selection = gtk_tree_view_get_selection(GTK_TREE_VIEW(treeview));
    if (!gtk_tree_selection_get_selected(selection, &model, &iter)) {
        dialog = gtk_message_dialog_new(GTK_WINDOW(parent_window),
                                       GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                       GTK_MESSAGE_WARNING,
                                       GTK_BUTTONS_OK,
                                       "Veuillez sélectionner un citoyen à supprimer.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }
    
    /* Récupérer les informations du citoyen sélectionné */
    gchar *id_str;
    gtk_tree_model_get(model, &iter, 
                       0, &id_str,
                       1, &nom_citoyen,
                       2, &prenom_citoyen,
                       -1);
    
    id_citoyen = atoi(id_str);
    g_free(id_str);
    
    /* Créer un dialogue de confirmation */
    gchar *message = g_strdup_printf("Êtes-vous sûr de vouloir supprimer le citoyen :\n\n"
                                    "%s %s (ID: %d)\n\n"
                                    "Cette action est irréversible !",
                                    prenom_citoyen, nom_citoyen, id_citoyen);
    
    dialog = gtk_message_dialog_new(GTK_WINDOW(parent_window),
                                   GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                   GTK_MESSAGE_WARNING,
                                   GTK_BUTTONS_YES_NO,
                                   "%s", message);
    
    response = gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
    g_free(message);
    g_free(nom_citoyen);
    g_free(prenom_citoyen);
    
    if (response == GTK_RESPONSE_YES) {
        /* Supprimer le citoyen */
        if (supprimer_citoyen(id_citoyen)) {
            dialog = gtk_message_dialog_new(GTK_WINDOW(parent_window),
                                           GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                           GTK_MESSAGE_INFO,
                                           GTK_BUTTONS_OK,
                                           "Citoyen supprimé avec succès!");
            gtk_dialog_run(GTK_DIALOG(dialog));
            gtk_widget_destroy(dialog);
            
            /* Recharger le dashboard */
            charger_donnees_dashboard();
        } else {
            dialog = gtk_message_dialog_new(GTK_WINDOW(parent_window),
                                           GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                           GTK_MESSAGE_ERROR,
                                           GTK_BUTTONS_OK,
                                           "Erreur lors de la suppression du citoyen.");
            gtk_dialog_run(GTK_DIALOG(dialog));
            gtk_widget_destroy(dialog);
        }
    }
}

/* Fonction pour préremplir le formulaire en mode modification */
void preremplir_formulaire_citoyen(GtkWidget *window, Citoyen *citoyen)
{
    GtkWidget *entry_id = g_object_get_data(G_OBJECT(window), "entry_id");
    GtkWidget *entry_nom = g_object_get_data(G_OBJECT(window), "entry_nom");
    GtkWidget *entry_prenom = g_object_get_data(G_OBJECT(window), "entry_prenom");
    GtkWidget *entry_email = g_object_get_data(G_OBJECT(window), "entry_email");
    GtkWidget *entry_telephone = g_object_get_data(G_OBJECT(window), "entry_telephone");
    GtkWidget *radio_male = g_object_get_data(G_OBJECT(window), "radio_male");
    GtkWidget *radio_femelle = g_object_get_data(G_OBJECT(window), "radio_femelle");
    GtkWidget *spin_jour = g_object_get_data(G_OBJECT(window), "spin_jour");
    GtkWidget *spin_mois = g_object_get_data(G_OBJECT(window), "spin_mois");
    GtkWidget *spin_annee = g_object_get_data(G_OBJECT(window), "spin_annee");
    GtkWidget *combo_ville = g_object_get_data(G_OBJECT(window), "combo_ville");
    
    if (citoyen == NULL) return;
    
    /* Remplir les champs */
    gchar *id_str = g_strdup_printf("%d", citoyen->id);
    gtk_entry_set_text(GTK_ENTRY(entry_id), id_str);
    g_free(id_str);
    
    gtk_entry_set_text(GTK_ENTRY(entry_nom), citoyen->nom);
    gtk_entry_set_text(GTK_ENTRY(entry_prenom), citoyen->prenom);
    gtk_entry_set_text(GTK_ENTRY(entry_email), citoyen->email);
    gtk_entry_set_text(GTK_ENTRY(entry_telephone), citoyen->telephone);
    
    /* Genre */
    if (strcmp(citoyen->sexe, "Homme") == 0) {
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(radio_male), TRUE);
    } else {
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(radio_femelle), TRUE);
    }
    
    /* Date */
    int jour, mois, annee;
    if (sscanf(citoyen->date_naissance, "%d/%d/%d", &jour, &mois, &annee) == 3) {
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_jour), jour);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_mois), mois);
        gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_annee), annee);
    }
    
    /* Ville */
    gtk_combo_box_append_text(GTK_COMBO_BOX(combo_ville), citoyen->ville);
    /* Sélectionner la ville actuelle - utilisation d'un index simple */
    int ville_count = gtk_tree_model_iter_n_children(gtk_combo_box_get_model(GTK_COMBO_BOX(combo_ville)), NULL);
    if (ville_count > 0) {
        gtk_combo_box_set_active(GTK_COMBO_BOX(combo_ville), ville_count - 1);
    }
}

/* Callback pour sauvegarder citoyen (ajouter ou modifier) */
void on_btn_sauvegarder_citoyen_clicked(GtkButton *button, gpointer user_data)
{
    GtkWidget *window = GTK_WIDGET(user_data);
    GtkWidget *dialog;
    
    /* Récupérer tous les champs */
    GtkWidget *entry_id = g_object_get_data(G_OBJECT(window), "entry_id");
    GtkWidget *entry_nom = g_object_get_data(G_OBJECT(window), "entry_nom");
    GtkWidget *entry_prenom = g_object_get_data(G_OBJECT(window), "entry_prenom");
    GtkWidget *entry_motdepasse = g_object_get_data(G_OBJECT(window), "entry_motdepasse");
    GtkWidget *entry_email = g_object_get_data(G_OBJECT(window), "entry_email");
    GtkWidget *entry_telephone = g_object_get_data(G_OBJECT(window), "entry_telephone");
    GtkWidget *radio_male = g_object_get_data(G_OBJECT(window), "radio_male");
    GtkWidget *spin_jour = g_object_get_data(G_OBJECT(window), "spin_jour");
    GtkWidget *spin_mois = g_object_get_data(G_OBJECT(window), "spin_mois");
    GtkWidget *spin_annee = g_object_get_data(G_OBJECT(window), "spin_annee");
    GtkWidget *combo_ville = g_object_get_data(G_OBJECT(window), "combo_ville");
    
    /* Créer un nouveau citoyen avec les données */
    Citoyen nouveau_citoyen = {0};
    
    const gchar *text_id = gtk_entry_get_text(GTK_ENTRY(entry_id));
    if (strlen(text_id) > 0) {
        nouveau_citoyen.id = atoi(text_id);
    } else {
        nouveau_citoyen.id = 0; /* Sera auto-généré */
    }
    
    strncpy(nouveau_citoyen.nom, gtk_entry_get_text(GTK_ENTRY(entry_nom)), MAX_STRING-1);
    strncpy(nouveau_citoyen.prenom, gtk_entry_get_text(GTK_ENTRY(entry_prenom)), MAX_STRING-1);
    strncpy(nouveau_citoyen.email, gtk_entry_get_text(GTK_ENTRY(entry_email)), MAX_STRING-1);
    strncpy(nouveau_citoyen.telephone, gtk_entry_get_text(GTK_ENTRY(entry_telephone)), 19);
    
    /* Mot de passe */
    const gchar *motdepasse = gtk_entry_get_text(GTK_ENTRY(entry_motdepasse));
    if (strlen(motdepasse) > 0) {
        crypter_mot_de_passe(motdepasse, nouveau_citoyen.mot_de_passe);
    }
    
    /* Genre */
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(radio_male))) {
        strcpy(nouveau_citoyen.sexe, "Homme");
    } else {
        strcpy(nouveau_citoyen.sexe, "Femme");
    }
    
    /* Date */
    int jour = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(spin_jour));
    int mois = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(spin_mois));
    int annee = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(spin_annee));
    sprintf(nouveau_citoyen.date_naissance, "%02d/%02d/%d", jour, mois, annee);
    
    /* Ville */
    gchar *ville_text = gtk_combo_box_get_active_text(GTK_COMBO_BOX(combo_ville));
    if (ville_text) {
        strncpy(nouveau_citoyen.ville, ville_text, MAX_STRING-1);
        g_free(ville_text);
    }
    
    /* Adresse par défaut */
    strcpy(nouveau_citoyen.adresse, "Adresse_non_specifiee");
    
    /* Validation basique */
    if (strlen(nouveau_citoyen.nom) == 0 || strlen(nouveau_citoyen.prenom) == 0 || 
        strlen(nouveau_citoyen.email) == 0) {
        dialog = gtk_message_dialog_new(GTK_WINDOW(window),
                                       GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                       GTK_MESSAGE_WARNING,
                                       GTK_BUTTONS_OK,
                                       "Veuillez remplir tous les champs obligatoires (Nom, Prénom, Email).");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }
    
    /* Sauvegarder selon le mode */
    gboolean succes = FALSE;
    if (mode_courant == MODE_AJOUTER) {
        succes = ajouter_citoyen(&nouveau_citoyen);
    } else {
        /* Pour la modification, copier l'ID original */
        nouveau_citoyen.id = citoyen_a_modifier.id;
        succes = modifier_citoyen(&nouveau_citoyen);
    }
    
    if (succes) {
        dialog = gtk_message_dialog_new(GTK_WINDOW(window),
                                       GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                       GTK_MESSAGE_INFO,
                                       GTK_BUTTONS_OK,
                                       mode_courant == MODE_AJOUTER ? 
                                       "Citoyen ajouté avec succès!" : "Citoyen modifié avec succès!");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        
        /* Recharger le dashboard */
        charger_donnees_dashboard();
        
        /* Fermer la fenêtre */
        gtk_widget_destroy(window);
    } else {
        dialog = gtk_message_dialog_new(GTK_WINDOW(window),
                                       GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                       GTK_MESSAGE_ERROR,
                                       GTK_BUTTONS_OK,
                                       "Erreur lors de la sauvegarde. Vérifiez que l'email n'existe pas déjà.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
    }
}

/* Callback pour annuler */
void on_btn_annuler_gestion_clicked(GtkButton *button, gpointer user_data)
{
    GtkWidget *window = GTK_WIDGET(user_data);
    gtk_widget_destroy(window);
}

/* =====================================================================
 *                     CALLBACKS MENU DASHBOARD
 * ===================================================================== */

/* Callback pour le menu Déconnexion */
void on_menu_deconnexion_activate(GtkMenuItem *menuitem, gpointer user_data)
{
    GtkWidget *dialog;
    GtkWidget *parent_window;
    int response;
    
    /* Récupérer la fenêtre parent */
    parent_window = gtk_widget_get_toplevel(GTK_WIDGET(menuitem));
    
    /* Créer un dialogue de confirmation */
    dialog = gtk_message_dialog_new(GTK_WINDOW(parent_window),
                                   GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                   GTK_MESSAGE_QUESTION,
                                   GTK_BUTTONS_YES_NO,
                                   "Voulez-vous vraiment vous déconnecter ?");
    
    response = gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
    
    if (response == GTK_RESPONSE_YES) {
        /* Cacher le dashboard */
        gtk_widget_hide(dashboard);
        
        /* Réinitialiser les champs de login */
        GtkWidget *entry_login = lookup_widget(login, "entry_login");
        GtkWidget *entry_password = lookup_widget(login, "entry_password");
        GtkWidget *entry_captcha = lookup_widget(login, "entry_captcha_login");
        GtkWidget *label_status = lookup_widget(login, "label_status_login");
        
        if (entry_login) gtk_entry_set_text(GTK_ENTRY(entry_login), "");
        if (entry_password) gtk_entry_set_text(GTK_ENTRY(entry_password), "");
        if (entry_captcha) gtk_entry_set_text(GTK_ENTRY(entry_captcha), "");
        if (label_status) gtk_label_set_text(GTK_LABEL(label_status), "");
        
        /* Générer nouveau captcha */
        generer_nouveau_captcha_login();
        
        /* Afficher la fenêtre de login */
        gtk_widget_show(login);
    }
}

/* Callback pour le menu Quitter */
void on_menu_quitter_activate(GtkMenuItem *menuitem, gpointer user_data)
{
    GtkWidget *dialog;
    GtkWidget *parent_window;
    int response;
    
    /* Récupérer la fenêtre parent */
    parent_window = gtk_widget_get_toplevel(GTK_WIDGET(menuitem));
    
    /* Créer un dialogue de confirmation */
    dialog = gtk_message_dialog_new(GTK_WINDOW(parent_window),
                                   GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                   GTK_MESSAGE_QUESTION,
                                   GTK_BUTTONS_YES_NO,
                                   "Voulez-vous vraiment quitter l'application ?");
    
    response = gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
    
    if (response == GTK_RESPONSE_YES) {
        /* Quitter l'application */
        gtk_main_quit();
    }
}

/* =====================================================================
 *                    CALLBACKS STATISTIQUES ET FACTURES
 * ===================================================================== */

/* Callback pour le bouton Statistiques */
void on_btn_statistiques_clicked(GtkButton *button, gpointer user_data)
{
    GtkWidget *dialog;
    GtkWidget *parent_window;
    GtkWidget *vbox, *label_titre, *textview, *scrolled;
    GtkTextBuffer *buffer;
    StatistiquesSysteme stats;
    gchar *texte_stats;
    
    /* Récupérer la fenêtre parent */
    parent_window = gtk_widget_get_toplevel(GTK_WIDGET(button));
    
    /* Générer les statistiques */
    if (!generer_statistiques(&stats)) {
        dialog = gtk_message_dialog_new(GTK_WINDOW(parent_window),
                                       GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                       GTK_MESSAGE_ERROR,
                                       GTK_BUTTONS_OK,
                                       "Erreur lors de la génération des statistiques.");
        gtk_dialog_run(GTK_DIALOG(dialog));
        gtk_widget_destroy(dialog);
        return;
    }
    
    /* Créer le dialogue de statistiques */
    dialog = gtk_dialog_new_with_buttons("Statistiques du Système",
                                        GTK_WINDOW(parent_window),
                                        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                        GTK_STOCK_CLOSE, GTK_RESPONSE_CLOSE,
                                        NULL);
    
    gtk_window_set_default_size(GTK_WINDOW(dialog), 600, 400);
    
    /* Container principal */
    vbox = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 10);
    
    /* Titre */
    label_titre = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(label_titre), "<b><big>Statistiques du Système de Gestion des Citoyens</big></b>");
    gtk_box_pack_start(GTK_BOX(vbox), label_titre, FALSE, FALSE, 10);
    
    /* Zone de texte avec scrolling */
    scrolled = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled),
                                  GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
    gtk_box_pack_start(GTK_BOX(vbox), scrolled, TRUE, TRUE, 0);
    
    textview = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(textview), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(textview), GTK_WRAP_WORD);
    gtk_container_add(GTK_CONTAINER(scrolled), textview);
    
    buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(textview));
    
    /* Formater le texte des statistiques */
    texte_stats = g_strdup_printf(
        "═══════════════════════════════════════════════════════════\n"
        "                    STATISTIQUES DÉMOGRAPHIQUES\n"
        "═══════════════════════════════════════════════════════════\n\n"
        "📊 Total Citoyens: %d\n\n"
        "👥 Répartition par Sexe:\n"
        "   • Hommes: %d (%.1f%%)\n"
        "   • Femmes: %d (%.1f%%)\n\n"
        "🏙️  Ville la plus populaire: %s\n\n"
        "═══════════════════════════════════════════════════════════\n"
        "                    STATISTIQUES FINANCIÈRES\n"
        "═══════════════════════════════════════════════════════════\n\n"
        "💰 Facture Totale: %.2f €\n"
        "📈 Facture Moyenne: %.2f €\n"
        "📊 Facture Maximum: %.2f €\n"
        "� Facture Minimum: %.2f €\n\n"
        "═══════════════════════════════════════════════════════════\n"
        "                    INFORMATIONS SUPPLÉMENTAIRES\n"
        "═══════════════════════════════════════════════════════════\n\n"
        "📅 Dernière mise à jour: %s\n"
        "🔄 Données synchronisées avec la base\n",
        stats.nb_total_citoyens,
        stats.nb_hommes, stats.nb_total_citoyens > 0 ? (stats.nb_hommes * 100.0 / stats.nb_total_citoyens) : 0.0,
        stats.nb_femmes, stats.nb_total_citoyens > 0 ? (stats.nb_femmes * 100.0 / stats.nb_total_citoyens) : 0.0,
        stats.ville_populaire,
        stats.facture_totale, stats.facture_moyenne, stats.facture_max, stats.facture_min,
        "Aujourd'hui"
    );
    
    gtk_text_buffer_set_text(buffer, texte_stats, -1);
    g_free(texte_stats);
    
    gtk_widget_show_all(dialog);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

/* Callback pour le bouton Calcul Facture */
void on_btn_calcul_facture_clicked(GtkButton *button, gpointer user_data)
{
    GtkWidget *dialog;
    GtkWidget *parent_window;
    GtkWidget *vbox, *table, *hbox_buttons;
    GtkWidget *label_titre, *label_id, *label_montant, *label_tva, *label_reduction;
    GtkWidget *entry_id, *spin_montant, *spin_tva, *spin_reduction;
    GtkWidget *btn_calculer, *btn_fermer;
    GtkWidget *textview_resultat;
    GtkTextBuffer *buffer;
    int response;
    
    /* Récupérer la fenêtre parent */
    parent_window = gtk_widget_get_toplevel(GTK_WIDGET(button));
    
    /* Créer le dialogue de calcul de facture */
    dialog = gtk_dialog_new_with_buttons("Calcul de Facture Mensuelle",
                                        GTK_WINDOW(parent_window),
                                        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                        NULL);
    
    gtk_window_set_default_size(GTK_WINDOW(dialog), 500, 400);
    
    /* Container principal */
    vbox = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 15);
    
    /* Titre */
    label_titre = gtk_label_new(NULL);
    gtk_label_set_markup(GTK_LABEL(label_titre), "<b><big>Calculateur de Facture Mensuelle</big></b>");
    gtk_box_pack_start(GTK_BOX(vbox), label_titre, FALSE, FALSE, 10);
    
    /* Table pour les champs de saisie */
    table = gtk_table_new(4, 2, FALSE);
    gtk_table_set_row_spacings(GTK_TABLE(table), 8);
    gtk_table_set_col_spacings(GTK_TABLE(table), 10);
    gtk_box_pack_start(GTK_BOX(vbox), table, FALSE, FALSE, 10);
    
    /* ID Citoyen */
    label_id = gtk_label_new("ID Citoyen:");
    gtk_misc_set_alignment(GTK_MISC(label_id), 0, 0.5);
    gtk_table_attach(GTK_TABLE(table), label_id, 0, 1, 0, 1, GTK_FILL, GTK_FILL, 0, 0);
    entry_id = gtk_entry_new();
    gtk_entry_set_text(GTK_ENTRY(entry_id), "1");
    gtk_table_attach(GTK_TABLE(table), entry_id, 1, 2, 0, 1, GTK_EXPAND | GTK_FILL, GTK_FILL, 0, 0);
    
    /* Montant de base */
    label_montant = gtk_label_new("Montant de Base (€):");
    gtk_misc_set_alignment(GTK_MISC(label_montant), 0, 0.5);
    gtk_table_attach(GTK_TABLE(table), label_montant, 0, 1, 1, 2, GTK_FILL, GTK_FILL, 0, 0);
    spin_montant = gtk_spin_button_new_with_range(0.0, 10000.0, 0.01);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_montant), 100.0);
    gtk_table_attach(GTK_TABLE(table), spin_montant, 1, 2, 1, 2, GTK_EXPAND | GTK_FILL, GTK_FILL, 0, 0);
    
    /* TVA */
    label_tva = gtk_label_new("TVA (%):");
    gtk_misc_set_alignment(GTK_MISC(label_tva), 0, 0.5);
    gtk_table_attach(GTK_TABLE(table), label_tva, 0, 1, 2, 3, GTK_FILL, GTK_FILL, 0, 0);
    spin_tva = gtk_spin_button_new_with_range(0.0, 100.0, 0.1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_tva), 20.0);
    gtk_table_attach(GTK_TABLE(table), spin_tva, 1, 2, 2, 3, GTK_EXPAND | GTK_FILL, GTK_FILL, 0, 0);
    
    /* Réduction */
    label_reduction = gtk_label_new("Réduction (%):");
    gtk_misc_set_alignment(GTK_MISC(label_reduction), 0, 0.5);
    gtk_table_attach(GTK_TABLE(table), label_reduction, 0, 1, 3, 4, GTK_FILL, GTK_FILL, 0, 0);
    spin_reduction = gtk_spin_button_new_with_range(0.0, 100.0, 0.1);
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(spin_reduction), 0.0);
    gtk_table_attach(GTK_TABLE(table), spin_reduction, 1, 2, 3, 4, GTK_EXPAND | GTK_FILL, GTK_FILL, 0, 0);
    
    /* Zone de texte pour le résultat */
    textview_resultat = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(textview_resultat), FALSE);
    gtk_text_view_set_wrap_mode(GTK_TEXT_VIEW(textview_resultat), GTK_WRAP_WORD);
    gtk_widget_set_size_request(textview_resultat, -1, 150);
    gtk_box_pack_start(GTK_BOX(vbox), textview_resultat, TRUE, TRUE, 10);
    
    buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(textview_resultat));
    gtk_text_buffer_set_text(buffer, "Cliquez sur 'Calculer' pour générer la facture.", -1);
    
    /* Boutons */
    hbox_buttons = gtk_hbox_new(FALSE, 10);
    gtk_box_pack_start(GTK_BOX(vbox), hbox_buttons, FALSE, FALSE, 0);
    
    btn_calculer = gtk_button_new_with_label("Calculer");
    gtk_box_pack_start(GTK_BOX(hbox_buttons), btn_calculer, TRUE, TRUE, 0);
    
    btn_fermer = gtk_button_new_with_label("Fermer");
    gtk_box_pack_start(GTK_BOX(hbox_buttons), btn_fermer, TRUE, TRUE, 0);
    
    /* Signal pour le bouton calculer */
    g_object_set_data(G_OBJECT(btn_calculer), "entry_id", entry_id);
    g_object_set_data(G_OBJECT(btn_calculer), "spin_montant", spin_montant);
    g_object_set_data(G_OBJECT(btn_calculer), "spin_tva", spin_tva);
    g_object_set_data(G_OBJECT(btn_calculer), "spin_reduction", spin_reduction);
    g_object_set_data(G_OBJECT(btn_calculer), "textview_resultat", textview_resultat);
    g_object_set_data(G_OBJECT(btn_calculer), "dialog", dialog);
    
    g_signal_connect(G_OBJECT(btn_calculer), "clicked", G_CALLBACK(on_btn_calculer_facture_clicked), NULL);
    g_signal_connect(G_OBJECT(btn_fermer), "clicked", G_CALLBACK(gtk_widget_destroy), dialog);
    
    gtk_widget_show_all(dialog);
    gtk_dialog_run(GTK_DIALOG(dialog));
    gtk_widget_destroy(dialog);
}

/* Callback pour effectuer le calcul de facture */
void on_btn_calculer_facture_clicked(GtkButton *button, gpointer user_data)
{
    GtkWidget *entry_id = g_object_get_data(G_OBJECT(button), "entry_id");
    GtkWidget *spin_montant = g_object_get_data(G_OBJECT(button), "spin_montant");
    GtkWidget *spin_tva = g_object_get_data(G_OBJECT(button), "spin_tva");
    GtkWidget *spin_reduction = g_object_get_data(G_OBJECT(button), "spin_reduction");
    GtkWidget *textview_resultat = g_object_get_data(G_OBJECT(button), "textview_resultat");
    GtkWidget *dialog = g_object_get_data(G_OBJECT(button), "dialog");
    GtkTextBuffer *buffer;
    
    const gchar *id_text = gtk_entry_get_text(GTK_ENTRY(entry_id));
    int id_citoyen = atoi(id_text);
    double montant_base = gtk_spin_button_get_value(GTK_SPIN_BUTTON(spin_montant));
    double taux_tva = gtk_spin_button_get_value(GTK_SPIN_BUTTON(spin_tva));
    double taux_reduction = gtk_spin_button_get_value(GTK_SPIN_BUTTON(spin_reduction));
    
    ParametresFacture parametres = {0};
    parametres.montant_base = montant_base;
    parametres.taux_base = taux_tva; // Using taux_base for TVA rate
    // Note: taux_reduction not available in struct, using discount calculation manually
    
    /* Calculer la facture */
    if (calculer_facture_citoyen(id_citoyen, &parametres)) {
        Citoyen citoyen;
        gchar *texte_facture;
        double montant_reduction = montant_base * (taux_reduction / 100.0);
        double sous_total = montant_base - montant_reduction;
        double montant_tva = sous_total * (taux_tva / 100.0);
        double total_final = sous_total + montant_tva;
        
        if (trouver_citoyen_par_id(id_citoyen, &citoyen)) {
            texte_facture = g_strdup_printf(
                "═══════════════════════════════════════════════════════════\n"
                "                        FACTURE MENSUELLE PARKING\n"
                "═══════════════════════════════════════════════════════════\n\n"
                "🏢 Système de Gestion PARKY\n"
                "📅 Date: %s\n\n"
                "👤 Client:\n"
                "   • Nom: %s %s\n"
                "   • ID: %d\n"
                "   • Email: %s\n"
                "   • Téléphone: %s\n"
                "   • Ville: %s\n\n"
                "🅿️ Détail de la Facture Parking:\n"
                "   • Montant de Base: %.2f €\n"
                "   • Réduction (%.1f%%): -%.2f €\n"
                "   • Sous-total: %.2f €\n"
                "   • TVA (%.1f%%): +%.2f €\n\n"
                "💳 TOTAL À PAYER: %.2f €\n\n"
                "═══════════════════════════════════════════════════════════\n"
                "Merci d'utiliser nos services de parking!\n"
                "═══════════════════════════════════════════════════════════",
                "Aujourd'hui",
                citoyen.prenom, citoyen.nom,
                citoyen.id, citoyen.email, citoyen.telephone, citoyen.ville,
                parametres.montant_base,
                taux_reduction, montant_reduction,
                sous_total,
                taux_tva, montant_tva,
                total_final
            );
        } else {
            texte_facture = g_strdup_printf(
                "═══════════════════════════════════════════════════════════\n"
                "                        FACTURE MENSUELLE PARKING\n"
                "═══════════════════════════════════════════════════════════\n\n"
                "⚠️  Citoyen ID %d non trouvé\n\n"
                "🅿️ Calcul effectué avec:\n"
                "   • Montant de Base: %.2f €\n"
                "   • Réduction (%.1f%%): -%.2f €\n"
                "   • Sous-total: %.2f €\n"
                "   • TVA (%.1f%%): +%.2f €\n\n"
                "💳 TOTAL: %.2f €\n",
                id_citoyen,
                parametres.montant_base,
                taux_reduction, montant_reduction,
                sous_total,
                taux_tva, montant_tva,
                total_final
            );
        }
        
        buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(textview_resultat));
        gtk_text_buffer_set_text(buffer, texte_facture, -1);
        g_free(texte_facture);
        
    } else {
        GtkWidget *error_dialog = gtk_message_dialog_new(GTK_WINDOW(dialog),
                                                        GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
                                                        GTK_MESSAGE_ERROR,
                                                        GTK_BUTTONS_OK,
                                                        "Erreur lors du calcul de la facture.");
        gtk_dialog_run(GTK_DIALOG(error_dialog));
        gtk_widget_destroy(error_dialog);
    }
}

/* Fonction pour filtrer les données du TreeView selon les critères de recherche */
void filtrer_treeview_citoyens(GtkWidget *widget)
{
    GtkWidget *dashboard;
    GtkWidget *treeview;
    GtkListStore *store;
    GtkTreeIter iter;
    Citoyen citoyens[MAX_CITOYENS];
    int nb_citoyens, i;
    char id_str[20];
    
    /* Récupérer les critères de recherche */
    GtkWidget *entry_id = lookup_widget(widget, "entry_search_id");
    GtkWidget *entry_nom = lookup_widget(widget, "entry_search_nom");
    GtkWidget *entry_prenom = lookup_widget(widget, "entry_search_prenom");
    GtkWidget *entry_email = lookup_widget(widget, "entry_search_email");
    GtkWidget *entry_telephone = lookup_widget(widget, "entry_search_telephone");
    GtkWidget *entry_ville = lookup_widget(widget, "entry_search_ville");
    
    const char *search_id = gtk_entry_get_text(GTK_ENTRY(entry_id));
    const char *search_nom = gtk_entry_get_text(GTK_ENTRY(entry_nom));
    const char *search_prenom = gtk_entry_get_text(GTK_ENTRY(entry_prenom));
    const char *search_email = gtk_entry_get_text(GTK_ENTRY(entry_email));
    const char *search_telephone = gtk_entry_get_text(GTK_ENTRY(entry_telephone));
    const char *search_ville = gtk_entry_get_text(GTK_ENTRY(entry_ville));
    
    /* Récupérer le dashboard et le TreeView */
    dashboard = lookup_widget(widget, "dashboard");
    if (!dashboard) {
        g_print("Dashboard non trouvé!\n");
        return;
    }
    
    treeview = lookup_widget(dashboard, "treeview_citoyens");
    if (!treeview) {
        g_print("TreeView non trouvé!\n");
        return;
    }
    
    /* Créer un nouveau modèle de données filtré */
    store = gtk_list_store_new(6, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, 
                              G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    
    /* Charger tous les citoyens */
    nb_citoyens = lire_tous_citoyens(citoyens, MAX_CITOYENS);
    
    /* Filtrer et ajouter seulement les citoyens qui correspondent aux critères */
    for (i = 0; i < nb_citoyens; i++) {
        gboolean match = TRUE;
        
        /* Convertir l'ID en string pour la comparaison */
        sprintf(id_str, "%d", citoyens[i].id);
        
        /* Vérifier chaque critère de recherche (case-insensitive) */
        if (strlen(search_id) > 0 && !strstr(id_str, search_id)) {
            match = FALSE;
        }
        if (strlen(search_nom) > 0 && !strcasestr(citoyens[i].nom, search_nom)) {
            match = FALSE;
        }
        if (strlen(search_prenom) > 0 && !strcasestr(citoyens[i].prenom, search_prenom)) {
            match = FALSE;
        }
        if (strlen(search_email) > 0 && !strcasestr(citoyens[i].email, search_email)) {
            match = FALSE;
        }
        if (strlen(search_telephone) > 0 && !strstr(citoyens[i].telephone, search_telephone)) {
            match = FALSE;
        }
        if (strlen(search_ville) > 0 && !strcasestr(citoyens[i].ville, search_ville)) {
            match = FALSE;
        }
        
        /* Si le citoyen correspond aux critères, l'ajouter au TreeView */
        if (match) {
            gtk_list_store_append(store, &iter);
            gtk_list_store_set(store, &iter,
                              0, id_str,
                              1, citoyens[i].nom,
                              2, citoyens[i].prenom,
                              3, citoyens[i].email,
                              4, citoyens[i].telephone,
                              5, citoyens[i].ville,
                              -1);
        }
    }
    
    /* Appliquer le nouveau modèle au TreeView */
    gtk_tree_view_set_model(GTK_TREE_VIEW(treeview), GTK_TREE_MODEL(store));
    g_object_unref(store);
    
    g_print("Recherche effectuée avec les critères spécifiés\n");
}

/* Callback pour le bouton "Rechercher" */
void on_btn_rechercher_clicked(GtkButton *button, gpointer user_data)
{
    filtrer_treeview_citoyens(GTK_WIDGET(button));
}

/* Callback pour le bouton "Effacer" */
void on_btn_effacer_recherche_clicked(GtkButton *button, gpointer user_data)
{
    /* Récupérer les champs de recherche et les vider */
    GtkWidget *entry_id = lookup_widget(GTK_WIDGET(button), "entry_search_id");
    GtkWidget *entry_nom = lookup_widget(GTK_WIDGET(button), "entry_search_nom");
    GtkWidget *entry_prenom = lookup_widget(GTK_WIDGET(button), "entry_search_prenom");
    GtkWidget *entry_email = lookup_widget(GTK_WIDGET(button), "entry_search_email");
    GtkWidget *entry_telephone = lookup_widget(GTK_WIDGET(button), "entry_search_telephone");
    GtkWidget *entry_ville = lookup_widget(GTK_WIDGET(button), "entry_search_ville");
    
    gtk_entry_set_text(GTK_ENTRY(entry_id), "");
    gtk_entry_set_text(GTK_ENTRY(entry_nom), "");
    gtk_entry_set_text(GTK_ENTRY(entry_prenom), "");
    gtk_entry_set_text(GTK_ENTRY(entry_email), "");
    gtk_entry_set_text(GTK_ENTRY(entry_telephone), "");
    gtk_entry_set_text(GTK_ENTRY(entry_ville), "");
    
    g_print("Champs de recherche vidés\n");
}

/* Callback pour le bouton "Afficher Tous" */
void on_btn_afficher_tous_clicked(GtkButton *button, gpointer user_data)
{
    /* Recharger toutes les données */
    charger_donnees_dashboard();
    g_print("Affichage de tous les citoyens\n");
}