#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <gtk/gtk.h>

/* Mini projet TO DO LIST en C */

static const char *CATEGORIES[] = {"church", "studies", "chores", "leisures", "others"};
static const char *PRIORITES[]  = {"urgent", "important", "urgent&important"};

typedef struct {
    char nom[30];
    char statut[10];     /* "not", "done" ou "delayed" */
    char priorite[20];   /* "urgent", "important" ou "urgent&important" */
    char categorie[20];  /* une des CATEGORIES */
} tache;

/* Liste dynamique des taches  slayyyyyy*/
static tache *liste_taches = NULL;
static int nb_taches = 0;
static int capacite_taches = 0;

/* Compteur de fenetres ouvertes, pour savoir quand quitter gtk_main() */
static int nb_fenetres_ouvertes = 0;

/* Widget de la fenetre principale contenant la liste des taches, a rafraichir
   a chaque ajout/modification */
static GtkWidget *boitetaches = NULL;

static void ferme_fenetre(GtkWidget *widget, gpointer data);
static void on_clic_categorie(GtkWidget *widget, gpointer data);
static void on_clic_prio(GtkWidget *widget, gpointer data);
static void on_valider(GtkWidget *widget, gpointer data);
static void ajouter(GtkWidget *widget, gpointer data);
static void details(GtkWidget *widget, gpointer data);
static void rafraichir_liste(void);
static void ajouter_tache_liste(tache t);
static void on_marquer_fait(GtkWidget *widget, gpointer data);
static void on_marquer_delayed(GtkWidget *widget, gpointer data);

/* ---------- Gestion de la liste des taches ---------- */

static void ajouter_tache_liste(tache t)
{
    if (nb_taches == capacite_taches) {
        capacite_taches = (capacite_taches == 0) ? 8 : capacite_taches * 2;
        liste_taches = g_realloc(liste_taches, capacite_taches * sizeof(tache));
    }
    liste_taches[nb_taches] = t;
    nb_taches++;
}

/* Vide et reconstruit la liste affichee dans la fenetre principale */
static void rafraichir_liste(void)
{
    GList *enfants, *iter;

    if (boitetaches == NULL) {
        return;
    }

    /* On retire tous les widgets deja presents dans la boite */
    enfants = gtk_container_get_children(GTK_CONTAINER(boitetaches));
    for (iter = enfants; iter != NULL; iter = iter->next) {
        gtk_widget_destroy(GTK_WIDGET(iter->data));
    }
    g_list_free(enfants);

    for (int i = 0; i < nb_taches; i++) {
        GtkWidget *ligne, *label, *bt_details;
        char texte[80];

        ligne = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);

        snprintf(texte, sizeof(texte), "[%s] %s (%s)",
                 liste_taches[i].statut, liste_taches[i].nom, liste_taches[i].categorie);
        label = gtk_label_new(texte);
        gtk_box_pack_start(GTK_BOX(ligne), label, TRUE, TRUE, 0);

        bt_details = gtk_button_new_with_label("Details");
        /* On attache l'indice de la tache directement au bouton */
        g_signal_connect(bt_details, "clicked", G_CALLBACK(details), GINT_TO_POINTER(i));
        gtk_box_pack_start(GTK_BOX(ligne), bt_details, FALSE, FALSE, 0);

        gtk_box_pack_start(GTK_BOX(boitetaches), ligne, FALSE, FALSE, 0);
    }

    gtk_widget_show_all(boitetaches);
}

/* ---------- Callbacks generaux ---------- */

static void ferme_fenetre(GtkWidget *widget, gpointer data)
{
    (void)widget;
    (void)data;
    nb_fenetres_ouvertes--;
    /* On ne quitte le programme que si c'etait la derniere fenetre */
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
    GtkWidget *champnom = GTK_WIDGET(g_object_get_data(G_OBJECT(widget), "champnom"));
    const gchar *name = gtk_entry_get_text(GTK_ENTRY(champnom));

    if (name == NULL || strlen(name) == 0) {
        /* Pas de nom saisi : on ne valide pas la tache */
        return;
    }

    strncpy(td->nom, name, sizeof(td->nom) - 1);
    td->nom[sizeof(td->nom) - 1] = '\0';

    if (strlen(td->statut) == 0) {
        strcpy(td->statut, "not");
    }

    ajouter_tache_liste(*td);
    rafraichir_liste();

    g_free(td);

    /* On ferme la fenetre "Ajouter une tache" (son toplevel) */
    gtk_widget_destroy(gtk_widget_get_toplevel(widget));
}

static void ajouter(GtkWidget *widget, gpointer data)
{
    (void)widget;
    (void)data;

    GtkWidget *fenetre_ajout, *boite_ajout, *champnom, *boitecategorie, *boitepriorite;
    GtkWidget *boutonvalider, *label_prio, *label_cate;
    tache *nt;

    nt = g_malloc0(sizeof(tache));
    strcpy(nt->statut, "not");

    fenetre_ajout = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(fenetre_ajout), "Ajouter une tache");
    gtk_window_set_default_size(GTK_WINDOW(fenetre_ajout), 500, 250);

    boite_ajout = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(boite_ajout), 10);
    gtk_container_add(GTK_CONTAINER(fenetre_ajout), boite_ajout);

    champnom = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(champnom), "Nom de la tache");
    gtk_box_pack_start(GTK_BOX(boite_ajout), champnom, FALSE, FALSE, 0);
    
    label_cate=gtk_label_new("Categorie");
    gtk_box_pack_start(GTK_BOX(boite_ajout), label_cate, FALSE, FALSE, 0);

    /* Boutons de categorie */
    boitecategorie = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(boitecategorie), 5);

    for (guint i = 0; i < G_N_ELEMENTS(CATEGORIES); i++) {
        GtkWidget *bt = gtk_button_new_with_label(CATEGORIES[i]);
        /* CATEGORIES[i] pointe vers une chaine statique constante, donc pas
           besoin de la dupliquer pour g_object_set_data */
        g_object_set_data(G_OBJECT(bt), "nom-categorie", (gpointer)CATEGORIES[i]);
        g_signal_connect(bt, "clicked", G_CALLBACK(on_clic_categorie), nt);
        gtk_box_pack_start(GTK_BOX(boitecategorie), bt, TRUE, FALSE, 0);
    }
    gtk_box_pack_start(GTK_BOX(boite_ajout), boitecategorie, FALSE, FALSE, 0);
    
    label_prio=gtk_label_new("Priorite");
    gtk_box_pack_start(GTK_BOX(boite_ajout), label_prio, FALSE, FALSE, 0);

    /* Boutons de priorite */
    boitepriorite = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(boitepriorite), 5);

    for (guint i = 0; i < G_N_ELEMENTS(PRIORITES); i++) {
        GtkWidget *bt = gtk_button_new_with_label(PRIORITES[i]);
        g_object_set_data(G_OBJECT(bt), "nom-prio", (gpointer)PRIORITES[i]);
        g_signal_connect(bt, "clicked", G_CALLBACK(on_clic_prio), nt);
        gtk_box_pack_start(GTK_BOX(boitepriorite), bt, TRUE, FALSE, 0);
    }
    gtk_box_pack_start(GTK_BOX(boite_ajout), boitepriorite, FALSE, FALSE, 0);

    boutonvalider = gtk_button_new_with_label("Valider");
    g_object_set_data(G_OBJECT(boutonvalider), "champnom", champnom);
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
    gtk_widget_destroy(gtk_widget_get_toplevel(widget));
}

static void on_marquer_delayed(GtkWidget *widget, gpointer data)
{
    (void)data;
    int index = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(widget), "index"));
    strcpy(liste_taches[index].statut, "delayed");
    rafraichir_liste();
    gtk_widget_destroy(gtk_widget_get_toplevel(widget));
}

static void details(GtkWidget *widget, gpointer data)
{
    (void)widget;
    int index = GPOINTER_TO_INT(data);
    tache *td = &liste_taches[index];

    GtkWidget *fenetre_details, *boite_d, *label_details;
    GtkWidget *boite_boutons, *bt_fait, *bt_delayed;
    char texte[200];

    fenetre_details = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(fenetre_details), "Details");
    gtk_window_set_default_size(GTK_WINDOW(fenetre_details), 400, 250);

    boite_d = gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
    gtk_container_set_border_width(GTK_CONTAINER(boite_d), 10);
    gtk_container_add(GTK_CONTAINER(fenetre_details), boite_d);

    snprintf(texte, sizeof(texte), "Nom: %s\nStatut: %s\nPriorite: %s\nCategorie: %s",
             td->nom, td->statut, td->priorite, td->categorie);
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

    gtk_box_pack_start(GTK_BOX(boite_d), boite_boutons, FALSE, FALSE, 0);

    nb_fenetres_ouvertes++;
    g_signal_connect(fenetre_details, "destroy", G_CALLBACK(ferme_fenetre), NULL);

    gtk_widget_show_all(fenetre_details);
}

/* ---------- main ---------- */

int main(int argc, char *argv[])
{
    GtkWidget *fenetre, *boite, *label_tache, *bt_ajouter;
    GtkWidget *label_cate, *label_prio;

    gtk_init(&argc, &argv);

    fenetre = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(fenetre), "To Do List   -   By Gracia");
    gtk_window_set_default_size(GTK_WINDOW(fenetre), 800, 500);

    nb_fenetres_ouvertes++;
    g_signal_connect(fenetre, "destroy", G_CALLBACK(ferme_fenetre), NULL);

    boite = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_container_set_border_width(GTK_CONTAINER(boite), 20);
    gtk_container_add(GTK_CONTAINER(fenetre), boite);

    label_tache = gtk_label_new("==== Vos taches ====");
    gtk_box_pack_start(GTK_BOX(boite), label_tache, FALSE, FALSE, 0);
    
    boitetaches = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
    gtk_box_pack_start(GTK_BOX(boite), boitetaches, TRUE, TRUE, 0);

    bt_ajouter = gtk_button_new_with_label("Ajouter une tache");
    g_signal_connect(bt_ajouter, "clicked", G_CALLBACK(ajouter), NULL);
    gtk_box_pack_start(GTK_BOX(boite), bt_ajouter, FALSE, FALSE, 0);

    rafraichir_liste();

    gtk_widget_show_all(fenetre);

    gtk_main();

    g_free(liste_taches);

    return 0;
}
  
