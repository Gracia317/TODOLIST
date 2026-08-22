#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<time.h>
#include<gtk/gtk.h>

//Mini projet TO DO LIST en C
  
const char *CATEGORIES[]={"church","college","leisures","chores","others"};

typedef struct{
    char nom[30];
    char statut[10]=not; //done or not or delayed
    int priorite[20]; //soit 1 soit 2 soit 3 (urgent&important, important, urgent)
    char categorie[20]; //stocke la categorie choisie
    //structure des temps jj/mm/aa HH:MM
} tache;

static int nb_fenetres_ouvertes=0;

static void ferme_fenetre(GtkWidget *widget, gpointer data);
static void on_clic_categorie(GtkWidget *widget, gpointer data);
static void on_clic_prio(GtkWidget *widget, gpointer data);
static void ajouter(GtkWidget *widget, gpointer data); //retourne le nombre total de taches a faire
static void details(GtkWidget *widget, gpointer data); //une tache pointe vers un fichier texte qui contient les détails
//void lister(void); //avec l'heure et la date, les marques si une tache est accomplie ou non, avec la catégorie
//int supprimer(void);  //retourne le nombre total de taches a faire
//void modifier(void); //modifier une tache existante
//void cocher(void); //retourne le nombre total de taches restants

static void ferme_fenetre(GtkWidget *widget, gpointer data)
{
  nb_fenetres_ouvertes--;
  /* On ne quitte le programme que si c'etait la derniere fenetre */
  if (nb_fenetres_ouvertes == 0) {
  gtk_main_quit();
  }
}

static void on_clic_categorie(GtkWidget *widget, gpointer data)
{
  tache *td = (tache *)data;
  /* On récupère la donnée que l'on a attachée à CE bouton précis */
  const char *cat = (const char *)g_object_get_data(G_OBJECT(widget), "nom-categorie");

  td->categorie=cat;
}

static void on_clic_prio(GtkWidget *widget, gpointer data)
{
  tache *td = (tache *)data;
  /* On récupère la donnée que l'on a attachée à CE bouton précis */
  const char *pri = (const char *)g_object_get_data(G_OBJECT(widget), "nom-prio");

  td->priorite=pri;
}

static void ON_valider(GtkWidget *widget, gpointer data)
{
  tache *td= (tache *)data;
  const gchar *name=gtk_entry_get_text(GTK_ENTRY(widget));
  
  td->nom=name;
}

static void details(GtkWidget *widget, gpointer data); //une tache pointe vers un fichier texte qui contient les détails
{
  GtkWidget **td= (GtkWidget **)data;
  GtkWidget *fenetre_details, *boite_d;
  GtkWidget *label_details;
  
  fenetre_details=gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_set_title(GTK_WINDOW(fenetre_ajout), "Détails");
  gtk_window_set_default_size(GTK_WINDOW(fenetre_ajout), 500, 400);
  
  boite_d=gtk_box_new(GTK_ORIENTATION_VERTICAL, 20);
  gtk_container_set_border_width(GTK_CONTAINER(boite_d), 10);
  
  gtk_container_add(GTK_CONTAINER(fenetre_details), boite_d);
  
  char texte[500];
  
  snprintf(texte, sizeof(texte); "Nom: %s\nStatut: %s\n, Priorite: %s\n, Categorie: %s\n", td->nom, td->statut, td->priorite, td->categorie);
  label_details=gtk_label_new(texte);
  gtk_box_pack_start(GTK_BOX(boite_d), label_details), TRUE, TRUE, 0);
  
  nb_fenetres_ouvertes++;
  g_signal_connect(fenetre_details, "destroy", G_CALLBACK(ferme_fenetre), NULL);
  
  gtk_widget_shiw_all(fenetre_details);
}

static void ajouter(GtkWidget *widget, gpointer data)
{
  GtkWidget **td= (GtkWidget **)data;
  GtkWidget *fenetre_ajout, *boite_ajout, *champnom, *boitecategorie, *boitestatut, *boitepriorite;
  /*Bouton des categories*/
  GtkWidget *church, *studies, *chores, *leisures, *others;
  //Bouton prio
  GtkWidget *urgent, *important, *urgent_important;
  GtkWidget *boutonvalider;
  
  fenetre_ajout=gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_set_title(GTK_WINDOW(fenetre_ajout), "Ajouter une tache");
  gtk_window_set_default_size(GTK_WINDOW(fenetre_ajout), 500, 400);
  
  boite_ajout=gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
  gtk_container_set_border_width(GTK_CONTAINER(boite_ajout), 10);
  
  gtk_container_add(GTK_CONTAINER(fenetre_ajout), boite_ajout);
  
  champnom=gtk_entry_new();
  gtk_entry_set_placeholder_text(GTK_ENTRY(champnom), "Nom de la tache");
  gtk_box_pack_start(GTK_BOX(boite_ajout), champnom, FALSE, FALSE, 0);
  
  boitecategorie=gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
  gtk_container_set_border_width(GTK_CONTAINER(boitecategorie), 5);
  
  church=gtk_button_new_with_label("church");
  studies=gtk_button_new_with_label("studies");
  chores=gtk_button_new_with_label("chores");
  leisures=gtk_button_new_with_label("leisures");
  others=gtk_button_new_with_label("others");
  
  g_object_set_data(G_OBJECT(church), "nom-categorie", "church");
  g_object_set_data(G_OBJECT(studies), "nom-categorie", "studies");
  g_object_set_data(G_OBJECT(chores), "nom-categorie", "chores");
  g_object_set_data(G_OBJECT(leisures), "nom-categorie", "leisures");
  g_object_set_data(G_OBJECT(others), "nom-categorie", "others");
  
  g_signal_connect(church, "clicked", G_CALLBACK(on_clic_categorie), &td);
  g_signal_connect(studies, "clicked", G_CALLBACK(on_clic_categorie), &td);
  g_signal_connect(chores, "clicked", G_CALLBACK(on_clic_categorie), &td);
  g_signal_connect(leisures, "clicked", G_CALLBACK(on_clic_categorie), &td);
  g_signal_connect(others, "clicked", G_CALLBACK(on_clic_categorie), &td);
  
  gtk_box_pack_start(GTK_BOX(boitecategorie), church, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(boitecategorie), studies, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(boitecategorie), chores, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(boitecategorie), leisures, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(boitecategorie), others, FALSE, FALSE, 0);
  
  gtk_box_pack_start(GTK_BOX(boite_ajout), boitecategorie, FALSE, FALSE, 0);
  
  boitepriorite=gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
  gtk_container_set_border_width(GTK_CONTAINER(boitecategorie), 5);

  urgent=gtk_button_new_with_label("urgent");
  important=gtk_button_new_with_label("important");
  urgent_important=gtk_button_new_with_label("urgent&important");
  
  g_object_set_data(G_OBJECT(urgent), "nom-prio", "urgent");
  g_object_set_data(G_OBJECT(urgent), "important", "important");
  g_object_set_data(G_OBJECT(urgent_important), "nom-prio", "urgent&important");
  
  g_signal_connect(urgent, "clicked", G_CALLBACK(on_clic_prio), &td);
  g_signal_connect(important, "clicked", G_CALLBACK(on_clic_prio), &td);
  g_signal_connect(urgent_important, "clicked", G_CALLBACK(on_clic_prio), &td);
  
  gtk_box_pack_start(GTK_BOX(boitepriorite), urgent, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(boitepriorite), important, FALSE, FALSE, 0);
  gtk_box_pack_start(GTK_BOX(boitepriorite), urgent_important, FALSE, FALSE, 0);
  
  gtk_box_pack_start(GTK_BOX(boite_ajout), boitepriorite, FALSE, FALSE, 0);
  
  boutonvalider=gtk_button_new_with_label("Valider");
  gtk_box_pack_start(GTK_BOX(boite_ajout), boutonvalider,FALSE,FALSE, 0);
  
  g_signal_connect(boutonvalider, "clicked",G_CALLBACK(ON_valider), widgets);
  
  nb_fenetres_ouvertes++;
  g_signal_connect(fenetre_ajout , "destroy", G_CALLBACK(ferme_fenetre), NULL);
  
  gtk_widget_show_all(fenetre_ajout);
}
  

int main(int argc, char *argv[])
{
  GtkWidget *fenetre, *boite, *label_tache, *bt_ajouter;
  GtkWidget *boitetaches, *bt_details;
  
  tache td;
  
  gtk_init(&argc, &argv);
  
  fenetre=gtk_window_new(GTK_WINDOW_TOPLEVEL);
  
  gtk_window_set_title(GTK_WINDOW(fenetre), "To Do List   -   By Gracia");
  gtk_window_set_default_size(GTK_WINDOW(fenetre), 800, 500);
  g_signal_connect(fenetre, "destroy", G_CALLBACK(ferme_fenetre), NULL);
  
  boite=gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
  gtk_container_set_border_width(GTK_CONTAINER(boite), 20);
  gtk_container_add(GTK_CONTAINER(fenetre), boite);
   
  label_tache=gtk_label_new("====Vos taches====");
  gtk_box_pack_start(GTK_BOX(boite), label_tache, TRUE, TRUE, 0);
  
  boitetaches=gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);
  
  bt_details=gtk_button_new_with_label("Details");
  gtk_box_pack_start(GTK_BOX(boitetaches), bt_details, FALSE, FALSE, 0);
  g_signal_connect(bt_details, "clicked", G_CALLBACK(details), td);
  
  gtk_box_pack_start(GTK_CONTAINER(boite), boitetaches);
  
  bt_ajouter=gtk_button_new_with_label("Ajouter une tache");
  gtk_box_pack_start(GTK_BOX(boite), bt_ajouter, TRUE, TRUE, 0);
  g_signal_connect(bt_ajouter, "clicked", G_CALLBACK(ajouter), td);
  
  gtk_widget_show_all(fenetre);
  
  gtk_main();
  
  return 0;
}
