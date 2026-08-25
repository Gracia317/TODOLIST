#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <gtk/gtk.h>

/* Mini projet TO DO LIST + CALENDRIER en C */

static const char *CATEGORIES[] = {"church", "studies", "chores", "leisures", "others"};
static const char *PRIORITES[]  = {"urgent", "important", "urgent&important"};
static const char *JOURS[]      = {"Lun", "Mar", "Mer", "Jeu", "Ven", "Sam", "Dim"};

#define NB_JOURS  7
#define NB_HEURES 24

typedef struct {
    char nom[30];
    char statut[10];     
    char priorite[20];   
    char categorie[20];  
    int  a_horaire;      
    int  jour;          
    int  mois;  //1 a 12
    int  annee;          
    int  heure_debut;  //0 a 23    
    int  heure_fin;  //0 a 23 >= heure_debut
} tache;

/* Liste dynamique des taches */
static tache *liste_taches = NULL;
static int nb_taches = 0;
static int capacite_taches = 0;

static int nb_fenetres_ouvertes = 0;

static GtkWidget *boitetaches = NULL;
static GtkWidget *champ_recherche = NULL;

static GtkWidget *grille_calendrier = NULL;
static GtkWidget *cellules_calendrier[NB_JOURS][NB_HEURES];
static GtkWidget *labels_entetes_jours[NB_JOURS];
static GtkWidget *label_semaine = NULL;

/* Lundi (minuit) de la semaine actuellement affichee sur le calendrier */
static time_t lundi_semaine_affichee;

static void ferme_fenetre(GtkWidget *widget, gpointer data);
static void on_clic_categorie(GtkWidget *widget, gpointer data);
static void on_clic_prio(GtkWidget *widget, gpointer data);
static void on_valider(GtkWidget *widget, gpointer data);
static void ajouter(GtkWidget *widget, gpointer data);
static void details(GtkWidget *widget, gpointer data);
static void rafraichir_liste(void); //tsy antsoina ao amin'ny GCALLBACK
static void ajouter_tache_liste(tache t); //tsy antsoina ao amin'ny GCALLBACK
static void supprimer_tache_liste(int index); //tsy antsoina ao amin'ny GCALLBACK
static void on_marquer_fait(GtkWidget *widget, gpointer data);
static void on_marquer_delayed(GtkWidget *widget, gpointer data);
static void on_supprimer_tache(GtkWidget *widget, gpointer data);
static void construire_calendrier(GtkWidget *parent);
static void rafraichir_calendrier(void); //tsy antsoina ao amin'ny GCALLBACK
static void maj_entetes_semaine(void); //tsy antsoina ao amin'ny GCALLBACK
static void categorie_vers_couleur(const char *cat, GdkRGBA *rgba); //tsy antsoina ao amin'ny GCALLBACK
static void on_semaine_precedente(GtkWidget *widget, gpointer data);
static void on_semaine_suivante(GtkWidget *widget, gpointer data);
static void on_recherche_changee(GtkWidget *widget, gpointer data);
static int tache_correspond_recherche(const tache *t, const char *filtre); //tsy antsoina ao amin'ny GCALLBACK
static int priorite_rang(const char *p); //antsoina ao am fonction comparer_taches_qsort et donne une valeur de retour permettant de connaitre la prio
static int comparer_taches_qsort(const void *a, const void *b); //tsy antsoina ao amin'ny GCALLBACK
static time_t date_vers_minuit(int j, int m, int a); //tsy antsoina ao amin'ny GCALLBACK jour mois annee
static time_t obtenir_lundi_de(time_t t); //tsy antsoina ao amin'ny GCALLBACK

///Gestion de la liste des taches

static void ajouter_tache_liste(tache t)
{
    if (nb_taches == capacite_taches) {
        capacite_taches = (capacite_taches == 0) ? 8 : capacite_taches * 2;
        liste_taches = g_realloc(liste_taches, capacite_taches * sizeof(tache));
    }
    liste_taches[nb_taches] = t;
    nb_taches++;
}

static void supprimer_tache_liste(int index)
{
    if (index < 0 || index >= nb_taches) {
        return;
    }
    for (int i = index; i < nb_taches - 1; i++) {
        liste_taches[i] = liste_taches[i + 1];
    }
    nb_taches--;
}

//Priorite et recherche

static int priorite_rang(const char *p)
{
    if (strcmp(p, "urgent&important") == 0) return 0;
    if (strcmp(p, "urgent") == 0)            return 1;
    if (strcmp(p, "important") == 0)         return 2;
    return 3; //pas de priorite choisie
}

static int comparer_taches_qsort(const void *a, const void *b)
{
    int ia = *(const int *)a; //cast
    int ib = *(const int *)b;
    int ra = priorite_rang(liste_taches[ia].priorite);
    int rb = priorite_rang(liste_taches[ib].priorite);
    return ra - rb;
}

static int tache_correspond_recherche(const tache *t, const char *filtre)
{
    char nom_bas[30], cat_bas[20], prio_bas[20], f_bas[100];

    if (filtre == NULL || strlen(filtre) == 0) {
        return 1;
    }

    strncpy(nom_bas, t->nom, sizeof(nom_bas) - 1); nom_bas[sizeof(nom_bas) - 1] = '\0';
    strncpy(cat_bas, t->categorie, sizeof(cat_bas) - 1); cat_bas[sizeof(cat_bas) - 1] = '\0';
    strncpy(prio_bas, t->priorite, sizeof(prio_bas) - 1); prio_bas[sizeof(prio_bas) - 1] = '\0';
    strncpy(f_bas, filtre, sizeof(f_bas) - 1); f_bas[sizeof(f_bas) - 1] = '\0';
    
    //minusculiser
    for (char *p = nom_bas; *p; p++)  *p = (char)tolower((unsigned char)*p);
    for (char *p = cat_bas; *p; p++)  *p = (char)tolower((unsigned char)*p);
    for (char *p = prio_bas; *p; p++) *p = (char)tolower((unsigned char)*p);
    for (char *p = f_bas; *p; p++)    *p = (char)tolower((unsigned char)*p);

    return (strstr(nom_bas, f_bas) != NULL) ||
           (strstr(cat_bas, f_bas) != NULL) ||
           (strstr(prio_bas, f_bas) != NULL);
}

//Vide et reconstruit la liste, filtree par la recherche et triee par priorite
static void rafraichir_liste(void)
{
    GList *enfants, *iter; //liste (tableau) de gwidgets
    const gchar *filtre;
    int *indices;
    int n = 0;

    if (boitetaches == NULL) {
        return;
    }

    enfants = gtk_container_get_children(GTK_CONTAINER(boitetaches));
    for (iter = enfants; iter != NULL; iter = iter->next) {
        gtk_widget_destroy(GTK_WIDGET(iter->data));
    }
    g_list_free(enfants); //free l'allocation dynamique comme dans malloc

    filtre = (champ_recherche != NULL) ? gtk_entry_get_text(GTK_ENTRY(champ_recherche)) : "";

    indices = g_malloc(sizeof(int) * (size_t)(nb_taches > 0 ? nb_taches : 1)); //allocation de nb max de taches
    for (int i = 0; i < nb_taches; i++) {
        if (tache_correspond_recherche(&liste_taches[i], filtre)) {
            indices[n++] = i;
        }
    }
    qsort(indices, (size_t)n, sizeof(int), comparer_taches_qsort); //qsort

    for (int k = 0; k < n; k++) {
        int i = indices[k];
        GtkWidget *ligne, *label, *bt_details;
        char texte[160];
        char horaire[32] = "";

        ligne = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);

        if (liste_taches[i].a_horaire) {
            snprintf(horaire, sizeof(horaire), " - %02d/%02d/%04d %02dh-%02dh",
                      liste_taches[i].jour, liste_taches[i].mois, liste_taches[i].annee,
                      liste_taches[i].heure_debut, liste_taches[i].heure_fin);
        }

        snprintf(texte, sizeof(texte), "[%s] (%s) %s (%s)%s",
                 liste_taches[i].priorite[0] ? liste_taches[i].priorite : "-",
                 liste_taches[i].statut, liste_taches[i].nom,
                 liste_taches[i].categorie, horaire);
        label = gtk_label_new(texte);
        gtk_box_pack_start(GTK_BOX(ligne), label, TRUE, TRUE, 0);

        bt_details = gtk_button_new_with_label("Details");
        g_signal_connect(bt_details, "clicked", G_CALLBACK(details), GINT_TO_POINTER(i));
        gtk_box_pack_start(GTK_BOX(ligne), bt_details, FALSE, FALSE, 0);

        gtk_box_pack_start(GTK_BOX(boitetaches), ligne, FALSE, FALSE, 0);
    }

    g_free(indices);
    gtk_widget_show_all(boitetaches);
}

/* ---------- Dates et semaines ---------- */

static time_t date_vers_minuit(int j, int m, int a)
{
    struct tm tmv;
    memset(&tmv, 0, sizeof(tmv)); //enlever les vide
    tmv.tm_year = a - 1900;
    tmv.tm_mon  = m - 1; //mois de 0 a 11 donc si l'utilisateur entre m=12 alors on soustrait de 1
    tmv.tm_mday = j;
    tmv.tm_hour = 0;
    tmv.tm_min  = 0;
    tmv.tm_sec  = 0;
    tmv.tm_isdst = -1;
    return mktime(&tmv);
}

/* Renvoie minuit du lundi de la semaine contenant t */
static time_t obtenir_lundi_de(time_t t)
{
    struct tm tmv = *localtime(&t);
    int decalage = (tmv.tm_wday == 0) ? 6 : (tmv.tm_wday - 1); /* jours depuis lundi */
    tmv.tm_hour = 0;
    tmv.tm_min  = 0;
    tmv.tm_sec  = 0;
    tmv.tm_isdst = -1;
    time_t minuit = mktime(&tmv);
    return minuit - (time_t)decalage * 86400;
}

/* ---------- Gestion du calendrier ---------- */

static void categorie_vers_couleur(const char *cat, GdkRGBA *rgba)
{
    if (strcmp(cat, "church") == 0)          gdk_rgba_parse(rgba, "#9b59b6");
    else if (strcmp(cat, "studies") == 0)    gdk_rgba_parse(rgba, "#3498db");
    else if (strcmp(cat, "chores") == 0)     gdk_rgba_parse(rgba, "#e67e22");
    else if (strcmp(cat, "leisures") == 0)   gdk_rgba_parse(rgba, "#2ecc71");
    else                                     gdk_rgba_parse(rgba, "#95a5a6");
}

static void on_semaine_precedente(GtkWidget *widget, gpointer data)
{
    (void)widget; (void)data;
    lundi_semaine_affichee -= 7 * 86400;
    rafraichir_calendrier();
}

static void on_semaine_suivante(GtkWidget *widget, gpointer data)
{
    (void)widget; (void)data;
    lundi_semaine_affichee += 7 * 86400;
    rafraichir_calendrier();
}

static void on_recherche_changee(GtkWidget *widget, gpointer data)
{
    (void)widget; (void)data;
    rafraichir_liste();
    rafraichir_calendrier();
}

static void construire_calendrier(GtkWidget *parent)
{
    GtkWidget *scroll, *label, *boite_nav, *bt_prec, *bt_suiv;
    char buf[8];

    /* barre de navigation entre semaines */
    boite_nav = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);

    bt_prec = gtk_button_new_with_label("<");
    g_signal_connect(bt_prec, "clicked", G_CALLBACK(on_semaine_precedente), NULL);
    gtk_box_pack_start(GTK_BOX(boite_nav), bt_prec, FALSE, FALSE, 0);

    label_semaine = gtk_label_new("");
    gtk_widget_set_hexpand(label_semaine, TRUE);
    gtk_box_pack_start(GTK_BOX(boite_nav), label_semaine, TRUE, TRUE, 0);

    bt_suiv = gtk_button_new_with_label(">");
    g_signal_connect(bt_suiv, "clicked", G_CALLBACK(on_semaine_suivante), NULL);
    gtk_box_pack_start(GTK_BOX(boite_nav), bt_suiv, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(parent), boite_nav, FALSE, FALSE, 0);

    /* grille du calendrier */
    grille_calendrier = gtk_grid_new();
    gtk_grid_set_row_homogeneous(GTK_GRID(grille_calendrier), TRUE);
    gtk_grid_set_column_homogeneous(GTK_GRID(grille_calendrier), TRUE);
    gtk_grid_set_row_spacing(GTK_GRID(grille_calendrier), 1);
    gtk_grid_set_column_spacing(GTK_GRID(grille_calendrier), 1);

    gtk_grid_attach(GTK_GRID(grille_calendrier), gtk_label_new(""), 0, 0, 1, 1);

    for (int j = 0; j < NB_JOURS; j++) {
        label = gtk_label_new(JOURS[j]);
        gtk_widget_set_hexpand(label, TRUE);
        labels_entetes_jours[j] = label;
        gtk_grid_attach(GTK_GRID(grille_calendrier), label, j + 1, 0, 1, 1);
    }

    for (int h = 0; h < NB_HEURES; h++) {
        snprintf(buf, sizeof(buf), "%02dh", h);
        label = gtk_label_new(buf);
        gtk_grid_attach(GTK_GRID(grille_calendrier), label, 0, h + 1, 1, 1);

        for (int j = 0; j < NB_JOURS; j++) {
            GtkWidget *cellule = gtk_event_box_new();
            gtk_widget_set_size_request(cellule, 55, 18);
            cellules_calendrier[j][h] = cellule;
            gtk_grid_attach(GTK_GRID(grille_calendrier), cellule, j + 1, h + 1, 1, 1);
        }
    }

    scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll),
                                    GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_container_add(GTK_CONTAINER(scroll), grille_calendrier);
    gtk_widget_set_size_request(scroll, 470, 460);

    gtk_box_pack_start(GTK_BOX(parent), scroll, TRUE, TRUE, 0);
}

//Met a jour le libelle de semaine et les dates en en-tete de colonnes
static void maj_entetes_semaine(void)
{
    char buf_debut[16], buf_fin[16], texte[64], buf_jour[16];
    time_t t;
    struct tm tmv;

    if (label_semaine == NULL) {
        return;
    }

    t = lundi_semaine_affichee;
    tmv = *localtime(&t);
    strftime(buf_debut, sizeof(buf_debut), "%d/%m/%Y", &tmv);

    t = lundi_semaine_affichee + 6 * 86400;
    tmv = *localtime(&t);
    strftime(buf_fin, sizeof(buf_fin), "%d/%m/%Y", &tmv);

    snprintf(texte, sizeof(texte), "Semaine du %s au %s", buf_debut, buf_fin);
    gtk_label_set_text(GTK_LABEL(label_semaine), texte);

    for (int j = 0; j < NB_JOURS; j++) {
        t = lundi_semaine_affichee + (time_t)j * 86400;
        tmv = *localtime(&t);
        snprintf(buf_jour, sizeof(buf_jour), "%s %02d/%02d", JOURS[j], tmv.tm_mday, tmv.tm_mon + 1);
        gtk_label_set_text(GTK_LABEL(labels_entetes_jours[j]), buf_jour);
    }
}

/* Reinitialise puis recolore les cellules de la semaine affichee, filtrees par la recherche */
static void rafraichir_calendrier(void)
{
    GdkRGBA blanc;
    const gchar *filtre;

    gdk_rgba_parse(&blanc, "#ffffff");

    if (grille_calendrier == NULL) {
        return;
    }

    maj_entetes_semaine();

    for (int j = 0; j < NB_JOURS; j++) {
        for (int h = 0; h < NB_HEURES; h++) {
            gtk_widget_override_background_color(cellules_calendrier[j][h],
                                                  GTK_STATE_FLAG_NORMAL, &blanc);
        }
    }

    filtre = (champ_recherche != NULL) ? gtk_entry_get_text(GTK_ENTRY(champ_recherche)) : "";

    for (int i = 0; i < nb_taches; i++) {
        tache *t = &liste_taches[i];
        GdkRGBA couleur;
        time_t minuit_tache;
        int colonne;

        if (!t->a_horaire) {
            continue; /* tache non planifiee, n'apparait pas sur le calendrier */
        }
        if (!tache_correspond_recherche(t, filtre)) {
            continue; /* ne correspond pas a la recherche en cours */
        }

        minuit_tache = date_vers_minuit(t->jour, t->mois, t->annee);
        if (minuit_tache < lundi_semaine_affichee ||
            minuit_tache >= lundi_semaine_affichee + 7 * 86400) {
            continue; /* pas dans la semaine actuellement affichee */
        }

        colonne = (int)((minuit_tache - lundi_semaine_affichee) / 86400);
        if (colonne < 0 || colonne >= NB_JOURS) {
            continue;
        }

        int hf = (t->heure_fin >= t->heure_debut) ? t->heure_fin : t->heure_debut;
        categorie_vers_couleur(t->categorie, &couleur);

        if (strcmp(t->statut, "done") == 0) {
            couleur.red   = (couleur.red   + 1.0) / 2.0;
            couleur.green = (couleur.green + 1.0) / 2.0;
            couleur.blue  = (couleur.blue  + 1.0) / 2.0;
        } else if (strcmp(t->statut, "delayed") == 0) {
            couleur.red   *= 0.65;
            couleur.green *= 0.65;
            couleur.blue  *= 0.65;
        }

        for (int h = t->heure_debut; h <= hf && h < NB_HEURES; h++) {
            gtk_widget_override_background_color(cellules_calendrier[colonne][h],
                                                  GTK_STATE_FLAG_NORMAL, &couleur);
        }
    }
}

/* ---------- Callbacks generaux ---------- */

static void ferme_fenetre(GtkWidget *widget, gpointer data)
{
    (void)widget;
    (void)data;
    nb_fenetres_ouvertes--;
    if (nb_fenetres_ouvertes == 0) {
        gtk_main_quit();
    }
}

/* ---------- Fenetre "Ajouter une tache" ---------- */

static void on_clic_categorie(GtkWidget *widget, gpointer data)
{
    tache *td = (tache *)data;
    const char *cat = (const char *)g_object_get_data(G_OBJECT(widget), "nom-categorie");
    if (cat != NULL) {
        strncpy(td->categorie, cat, sizeof(td->categorie) - 1);
        td->categorie[sizeof(td->categorie) - 1] = '\0';
    }
}

static void on_clic_prio(GtkWidget *widget, gpointer data)
{
    tache *td = (tache *)data;
    const char *pri = (const char *)g_object_get_data(G_OBJECT(widget), "nom-prio");
    if (pri != NULL) {
        strncpy(td->priorite, pri, sizeof(td->priorite) - 1);
        td->priorite[sizeof(td->priorite) - 1] = '\0';
    }
}

static void on_valider(GtkWidget *widget, gpointer data)
{
    tache *td = (tache *)data;
    GtkWidget *champnom       = GTK_WIDGET(g_object_get_data(G_OBJECT(widget), "champnom"));
    GtkWidget *case_planifier = GTK_WIDGET(g_object_get_data(G_OBJECT(widget), "case_planifier"));
    GtkWidget *calendrier     = GTK_WIDGET(g_object_get_data(G_OBJECT(widget), "calendrier_choix"));
    GtkWidget *spin_deb       = GTK_WIDGET(g_object_get_data(G_OBJECT(widget), "spin_debut"));
    GtkWidget *spin_fin       = GTK_WIDGET(g_object_get_data(G_OBJECT(widget), "spin_fin"));
    const gchar *name = gtk_entry_get_text(GTK_ENTRY(champnom));

    if (name == NULL || strlen(name) == 0) {
        return;
    }

    strncpy(td->nom, name, sizeof(td->nom) - 1);
    td->nom[sizeof(td->nom) - 1] = '\0';

    if (strlen(td->statut) == 0) {
        strcpy(td->statut, "not");
    }

    td->a_horaire = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(case_planifier)) ? 1 : 0;
    if (td->a_horaire) {
        guint annee_c, mois_c, jour_c;
        gtk_calendar_get_date(GTK_CALENDAR(calendrier), &annee_c, &mois_c, &jour_c);
        td->annee = (int)annee_c;
        td->mois  = (int)mois_c + 1; /* GtkCalendar renvoie un mois 0-11 */
        td->jour  = (int)jour_c;

        int hd = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(spin_deb));
        int hf = gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(spin_fin));
        td->heure_debut = hd;
        td->heure_fin = (hf >= hd) ? hf : hd;
    }

    ajouter_tache_liste(*td);
    rafraichir_liste();
    rafraichir_calendrier();

    g_free(td);

    gtk_widget_destroy(gtk_widget_get_toplevel(widget));
}

static void ajouter(GtkWidget *widget, gpointer data)
{
    (void)widget;
    (void)data;

    GtkWidget *fenetre_ajout, *boite_ajout, *champnom;
    GtkWidget *boitecategorie, *boitepriorite;
    GtkWidget *boutonvalider, *label_prio, *label_cate;
    GtkWidget *case_planifier, *calendrier_choix, *boite_horaire;
    GtkWidget *label_deb, *label_fin, *spin_debut, *spin_fin;
    tache *nt;

    nt = g_malloc0(sizeof(tache));
    strcpy(nt->statut, "not");
    nt->a_horaire = 0;

    fenetre_ajout = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(fenetre_ajout), "Ajouter une tache");
    gtk_window_set_default_size(GTK_WINDOW(fenetre_ajout), 520, 520);

    boite_ajout = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(boite_ajout), 10);
    gtk_container_add(GTK_CONTAINER(fenetre_ajout), boite_ajout);

    champnom = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(champnom), "Nom de la tache");
    gtk_box_pack_start(GTK_BOX(boite_ajout), champnom, FALSE, FALSE, 0);

    label_cate = gtk_label_new("Categorie");
    gtk_box_pack_start(GTK_BOX(boite_ajout), label_cate, FALSE, FALSE, 0);

    boitecategorie = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(boitecategorie), 5);
    for (guint i = 0; i < G_N_ELEMENTS(CATEGORIES); i++) {
        GtkWidget *bt = gtk_button_new_with_label(CATEGORIES[i]);
        g_object_set_data(G_OBJECT(bt), "nom-categorie", (gpointer)CATEGORIES[i]);
        g_signal_connect(bt, "clicked", G_CALLBACK(on_clic_categorie), nt);
        gtk_box_pack_start(GTK_BOX(boitecategorie), bt, TRUE, FALSE, 0);
    }
    gtk_box_pack_start(GTK_BOX(boite_ajout), boitecategorie, FALSE, FALSE, 0);

    label_prio = gtk_label_new("Priorite");
    gtk_box_pack_start(GTK_BOX(boite_ajout), label_prio, FALSE, FALSE, 0);

    boitepriorite = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(boitepriorite), 5);
    for (guint i = 0; i < G_N_ELEMENTS(PRIORITES); i++) {
        GtkWidget *bt = gtk_button_new_with_label(PRIORITES[i]);
        g_object_set_data(G_OBJECT(bt), "nom-prio", (gpointer)PRIORITES[i]);
        g_signal_connect(bt, "clicked", G_CALLBACK(on_clic_prio), nt);
        gtk_box_pack_start(GTK_BOX(boitepriorite), bt, TRUE, FALSE, 0);
    }
    gtk_box_pack_start(GTK_BOX(boite_ajout), boitepriorite, FALSE, FALSE, 0);

    case_planifier = gtk_check_button_new_with_label("Planifier sur le calendrier");
    gtk_box_pack_start(GTK_BOX(boite_ajout), case_planifier, FALSE, FALSE, 0);

    calendrier_choix = gtk_calendar_new();
    gtk_box_pack_start(GTK_BOX(boite_ajout), calendrier_choix, FALSE, FALSE, 0);

    boite_horaire = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    label_deb = gtk_label_new("Heure debut:");
    spin_debut = gtk_spin_button_new_with_range(0, 23, 1);
    label_fin = gtk_label_new("Heure fin:");
    spin_fin = gtk_spin_button_new_with_range(0, 23, 1);
    gtk_box_pack_start(GTK_BOX(boite_horaire), label_deb, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(boite_horaire), spin_debut, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(boite_horaire), label_fin, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(boite_horaire), spin_fin, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(boite_ajout), boite_horaire, FALSE, FALSE, 0);

    boutonvalider = gtk_button_new_with_label("Valider");
    g_object_set_data(G_OBJECT(boutonvalider), "champnom", champnom);
    g_object_set_data(G_OBJECT(boutonvalider), "case_planifier", case_planifier);
    g_object_set_data(G_OBJECT(boutonvalider), "calendrier_choix", calendrier_choix);
    g_object_set_data(G_OBJECT(boutonvalider), "spin_debut", spin_debut);
    g_object_set_data(G_OBJECT(boutonvalider), "spin_fin", spin_fin);
    g_signal_connect(boutonvalider, "clicked", G_CALLBACK(on_valider), nt);
    gtk_box_pack_start(GTK_BOX(boite_ajout), boutonvalider, FALSE, FALSE, 0);

    nb_fenetres_ouvertes++;
    g_signal_connect(fenetre_ajout, "destroy", G_CALLBACK(ferme_fenetre), NULL);

    gtk_widget_show_all(fenetre_ajout);
}

/* ---------- Fenetre "Details" ---------- */

static void on_marquer_fait(GtkWidget *widget, gpointer data)
{
    (void)data;
    int index = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(widget), "index"));
    strcpy(liste_taches[index].statut, "done");
    rafraichir_liste();
    rafraichir_calendrier();
    gtk_widget_destroy(gtk_widget_get_toplevel(widget));
}

static void on_marquer_delayed(GtkWidget *widget, gpointer data)
{
    (void)data;
    int index = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(widget), "index"));
    strcpy(liste_taches[index].statut, "delayed");
    rafraichir_liste();
    rafraichir_calendrier();
    gtk_widget_destroy(gtk_widget_get_toplevel(widget));
}

static void on_supprimer_tache(GtkWidget *widget, gpointer data)
{
    (void)data;
    int index = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(widget), "index"));
    supprimer_tache_liste(index);
    rafraichir_liste();
    rafraichir_calendrier();
    gtk_widget_destroy(gtk_widget_get_toplevel(widget));
}

static void details(GtkWidget *widget, gpointer data)
{
    (void)widget;
    int index = GPOINTER_TO_INT(data);
    tache *td = &liste_taches[index];

    GtkWidget *fenetre_details, *boite_d, *label_details;
    GtkWidget *boite_boutons, *bt_fait, *bt_delayed, *bt_supprimer;
    char texte[220];
    char horaire[48] = "Non planifiee";

    if (td->a_horaire) {
        snprintf(horaire, sizeof(horaire), "%02d/%02d/%04d %02dh-%02dh",
                 td->jour, td->mois, td->annee, td->heure_debut, td->heure_fin);
    }

    fenetre_details = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(fenetre_details), "Details");
    gtk_window_set_default_size(GTK_WINDOW(fenetre_details), 400, 260);

    boite_d = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_container_set_border_width(GTK_CONTAINER(boite_d), 10);
    gtk_container_add(GTK_CONTAINER(fenetre_details), boite_d);

    snprintf(texte, sizeof(texte),
             "Nom: %s\nStatut: %s\nPriorite: %s\nCategorie: %s\nCreneau: %s",
             td->nom, td->statut, td->priorite, td->categorie, horaire);
    label_details = gtk_label_new(texte);
    gtk_box_pack_start(GTK_BOX(boite_d), label_details, TRUE, TRUE, 0);

    boite_boutons = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);

    bt_fait = gtk_button_new_with_label("Marquer comme faite");
    g_object_set_data(G_OBJECT(bt_fait), "index", GINT_TO_POINTER(index));
    g_signal_connect(bt_fait, "clicked", G_CALLBACK(on_marquer_fait), NULL);
    gtk_box_pack_start(GTK_BOX(boite_boutons), bt_fait, FALSE, FALSE, 0);

    bt_delayed = gtk_button_new_with_label("Marquer comme reportee");
    g_object_set_data(G_OBJECT(bt_delayed), "index", GINT_TO_POINTER(index));
    g_signal_connect(bt_delayed, "clicked", G_CALLBACK(on_marquer_delayed), NULL);
    gtk_box_pack_start(GTK_BOX(boite_boutons), bt_delayed, FALSE, FALSE, 0);

    bt_supprimer = gtk_button_new_with_label("Supprimer");
    g_object_set_data(G_OBJECT(bt_supprimer), "index", GINT_TO_POINTER(index));
    g_signal_connect(bt_supprimer, "clicked", G_CALLBACK(on_supprimer_tache), NULL);
    gtk_box_pack_start(GTK_BOX(boite_boutons), bt_supprimer, FALSE, FALSE, 0);

    gtk_box_pack_start(GTK_BOX(boite_d), boite_boutons, FALSE, FALSE, 0);

    nb_fenetres_ouvertes++;
    g_signal_connect(fenetre_details, "destroy", G_CALLBACK(ferme_fenetre), NULL);

    gtk_widget_show_all(fenetre_details);
}

/*======================main=========================== */

int main(int argc, char *argv[])
{
    GtkWidget *fenetre, *boite_principale, *boite_gauche, *boite_droite;
    GtkWidget *label_tache, *bt_ajouter, *label_calendrier, *scroll_liste;

    gtk_init(&argc, &argv);

    lundi_semaine_affichee = obtenir_lundi_de(time(NULL));

    fenetre = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(fenetre), "Agenda To Do List  -   By Gracia");
    gtk_window_set_default_size(GTK_WINDOW(fenetre), 1150, 580);

    nb_fenetres_ouvertes++;
    g_signal_connect(fenetre, "destroy", G_CALLBACK(ferme_fenetre), NULL);

    /* GtkPaned : separateur que l'utilisateur peut glisser a la souris pour redimensionner la to do list par rapport au calendrier */
    boite_principale = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_container_set_border_width(GTK_CONTAINER(boite_principale), 20);
    gtk_container_add(GTK_CONTAINER(fenetre), boite_principale);

    /* ---- colonne gauche : to do list ---- */
    boite_gauche = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    /* largeur minimale, mais l'utilisateur peut l'agrandir ou la reduire */
    gtk_widget_set_size_request(boite_gauche, 200, -1);
    gtk_paned_pack1(GTK_PANED(boite_principale), boite_gauche, FALSE, TRUE);

    label_tache = gtk_label_new("==== Vos taches (triees par priorite) ====");
    gtk_box_pack_start(GTK_BOX(boite_gauche), label_tache, FALSE, FALSE, 0);

    champ_recherche = gtk_search_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(champ_recherche), "Rechercher une tache...");
    g_signal_connect(champ_recherche, "search-changed", G_CALLBACK(on_recherche_changee), NULL);
    gtk_box_pack_start(GTK_BOX(boite_gauche), champ_recherche, FALSE, FALSE, 0);

    scroll_liste = gtk_scrolled_window_new(NULL, NULL);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll_liste),
                                    GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    boitetaches = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_add(GTK_CONTAINER(scroll_liste), boitetaches);
    gtk_box_pack_start(GTK_BOX(boite_gauche), scroll_liste, TRUE, TRUE, 0);

    bt_ajouter = gtk_button_new_with_label("Ajouter une tache");
    g_signal_connect(bt_ajouter, "clicked", G_CALLBACK(ajouter), NULL);
    gtk_box_pack_start(GTK_BOX(boite_gauche), bt_ajouter, FALSE, FALSE, 0);

    /* ---- colonne droite : calendrier hebdomadaire ---- */
    boite_droite = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_widget_set_size_request(boite_droite, 300, -1);
    gtk_paned_pack2(GTK_PANED(boite_principale), boite_droite, TRUE, TRUE);

    label_calendrier = gtk_label_new("==== Calendrier ====");
    gtk_box_pack_start(GTK_BOX(boite_droite), label_calendrier, FALSE, FALSE, 0);

    construire_calendrier(boite_droite);

    rafraichir_liste();
    rafraichir_calendrier();

    gtk_widget_show_all(fenetre);

    /* position initiale du separateur (en pixels depuis la gauche) */
    gtk_paned_set_position(GTK_PANED(boite_principale), 400);

    gtk_main();

    g_free(liste_taches);

    return 0;
}
