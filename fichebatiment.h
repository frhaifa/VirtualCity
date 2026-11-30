#ifndef FICHEBATIMENT_H
#define FICHEBATIMENT_H

#include <QFrame>

class QLabel;
class QProgressBar;
class QPushButton;
class Batiment;
class Ville;

// Petite carte d'information qui s'ouvre sur la carte quand on clique sur un bâtiment.
class FicheBatiment : public QFrame
{
    Q_OBJECT

public:
    explicit FicheBatiment(QWidget *parent = nullptr);

    void afficher(const Batiment *b, const Ville &ville);
    int getId() const { return m_id; }

signals:
    void ameliorer(int id);
    void renommer(int id);
    void demolir(int id);
    void fermer();

private:
    static const int NB_LIGNES = 4;

    // qualite : 0 = mauvais (rouge) ... 1 = très bien (vert)
    void ligne(int i, const QString &nom, double qualite, const QString &valeur);
    void masquerLigne(int i);

    int m_id = -1;
    QLabel *m_titre;
    QLabel *m_sousTitre;
    QLabel *m_info;
    QLabel *m_noms[NB_LIGNES];
    QLabel *m_valeurs[NB_LIGNES];
    QProgressBar *m_barres[NB_LIGNES];
    QPushButton *m_btnAmeliorer;
    QPushButton *m_btnRenommer;
    QPushButton *m_btnDemolir;
};

#endif // FICHEBATIMENT_H
