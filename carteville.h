#ifndef CARTEVILLE_H
#define CARTEVILLE_H

#include <QColor>
#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QPointF>
#include <QTimer>
#include <QWidget>

class Simulation;
class Ville;
class Batiment;
class QPainter;

// Affichage de la ville en vue isométrique (fausse 3D), entièrement dessinée avec QPainter.
// La carte est une grille TAILLE x TAILLE : certaines lignes et colonnes sont des routes,
// les autres cases peuvent recevoir un bâtiment.
// Elle est animée en continu : voitures, fumée des usines, neige, pigeons...
class CarteVille : public QWidget
{
    Q_OBJECT

public:
    // L'ordre correspond aux identifiants des boutons de la barre d'outils
    enum class Outil { Selection, Maison, Usine, Parc, Demolir };

    static const int TAILLE = 15;

    explicit CarteVille(QWidget *parent = nullptr);

    void setSimulation(Simulation *simulation) { m_simulation = simulation; }
    void setFiche(QWidget *fiche) { m_fiche = fiche; }   // panneau qui suit le bâtiment sélectionné

    void setOutil(Outil outil);
    Outil getOutil() const { return m_outil; }

    void selectionner(int idBatiment);   // -1 pour désélectionner
    int getIdSelectionne() const { return m_idSelectionne; }

    static bool estRoute(const QPoint &c);
    static bool estDansLaCarte(const QPoint &c);

    // Petits effets visuels déclenchés par la fenêtre principale
    void animerApparition(int idBatiment);    // le bâtiment "pousse" du sol
    void poussiere(const QPoint &c);          // nuage de poussière (construction, démolition)
    void texteFlottant(const QPoint &c, const QString &texte, const QColor &couleur);
    void annoncer(const QString &texte);      // grand bandeau au centre de l'écran

signals:
    // Clic gauche sur une case. idBatiment = bâtiment cliqué, ou -1.
    void caseCliquee(const QPoint &c, int idBatiment);
    void annulationOutil();   // clic droit

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    struct Particule {   // fumée, poussière, flocon
        QPointF pos;
        QPointF vitesse;
        double age;
        double vie;
        double taille;
        QColor couleur;
    };
    struct Voiture {
        bool axeX;      // roule le long de l'axe x (sinon y)
        int route;      // numéro de la ligne ou colonne de route
        double t;       // position le long de la route (en cases)
        double sens;    // +1 ou -1
        double vitesse; // cases par seconde
        QColor couleur;
    };
    struct Pigeon {
        QPointF pos;
        double vitesse;
        double phase;
    };
    struct Texte {
        QPointF pos;
        QString texte;
        QColor couleur;
        double age;
    };
    struct Ambiance {   // résumé de l'état de la ville utile au dessin
        bool neige = false;
        bool panneCourant = false;
        bool transportsBloques = false;
        bool fenetresEteintes = false;
        double pollution = 0.0;
    };
    struct Coins {      // les 4 coins de la base d'une boîte isométrique
        QPointF haut, droite, bas, gauche;
    };

    void animer();

    // --- Conversions grille <-> écran ---
    static QPointF versMonde(double gx, double gy);
    QTransform transformation() const;
    QPoint caseSous(const QPointF &posEcran) const;
    Batiment *batimentSous(const QPointF &posEcran) const;
    Ambiance ambiance() const;

    // --- Hauteurs (servent au dessin et au clic) ---
    static double hauteurMaison(int niveau) { return 16.0 + 12.0 * (niveau - 1); }
    static double hauteurUsine(int niveau) { return 20.0 + 6.0 * (niveau - 1); }
    static double hauteurCheminee(int niveau) { return 46.0 + 8.0 * (niveau - 1); }
    double hauteurTotale(const Batiment *b) const;
    double facteurApparition(int id) const;
    QPointF sommetCheminee(const Batiment *usine) const;

    // --- Dessin ---
    void dessinerSocle(QPainter &p, const Ambiance &a);
    void dessinerSol(QPainter &p, const Ville &v, const Ambiance &a);
    void dessinerObjets(QPainter &p, const Ville &v, const Ambiance &a);
    void dessinerEffetsMonde(QPainter &p);
    void dessinerEffetsEcran(QPainter &p, const Ambiance &a);

    void dessinerBatiment(QPainter &p, const Batiment *b, const Ambiance &a);
    void dessinerMaison(QPainter &p, const QPoint &c, int niveau, int variante, double f, bool eteint);
    void dessinerUsine(QPainter &p, const QPoint &c, int niveau, bool enMarche, double f, bool eteint, bool neige);
    void dessinerParc(QPainter &p, const QPoint &c, int niveau, bool greve, double f, bool neige);
    void dessinerArbre(QPainter &p, double gx, double gy, double echelle, const QColor &couleur);
    void dessinerVoiture(QPainter &p, const Voiture &v, bool bloquee);

    Coins coins(double gx, double gy, double hx, double hy, double elevation = 0.0) const;
    Coins dessinerBoite(QPainter &p, double gx, double gy, double hx, double hy, double h,
                        const QColor &couleur, double elevation = 0.0);
    void dessinerOmbre(QPainter &p, double gx, double gy, double hx, double hy, double h);
    void dessinerSurFace(QPainter &p, const QPointF &a, const QPointF &b,
                         double u0, double u1, double bas, double haut, const QColor &couleur);
    QPolygonF losangeCase(const QPoint &c, double marge = 0.0) const;

    Simulation *m_simulation = nullptr;
    QWidget *m_fiche = nullptr;
    Outil m_outil = Outil::Selection;
    int m_idSelectionne = -1;
    QPoint m_survol{-1, -1};

    // Vue : zoom et déplacement
    double m_zoom = 1.0;
    QPointF m_decalage;
    bool m_vueManuelle = false;   // l'utilisateur a zoomé ou déplacé la carte
    bool m_glisse = false;
    QPoint m_posAppui;
    QPointF m_decalageAppui;

    // Animation
    QTimer m_minuteur;
    QElapsedTimer m_horloge;
    qint64 m_dernierTic = 0;
    double m_temps = 0.0;
    QHash<int, double> m_apparitions;   // id -> instant de construction
    QHash<int, double> m_emission;      // id usine -> fumée en attente
    QList<Particule> m_particules;      // en coordonnées "monde"
    QList<Particule> m_flocons;         // en coordonnées écran
    QList<Voiture> m_voitures;
    QList<Pigeon> m_pigeons;
    QList<Texte> m_textes;
    QString m_annonce;
    double m_ageAnnonce = 99.0;
};

#endif // CARTEVILLE_H
