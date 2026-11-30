#ifndef SIMULATION_H
#define SIMULATION_H

#include <QObject>
#include <QTimer>
#include <QString>
#include "ville.h"

// La simulation fait avancer la ville cycle par cycle et déclenche des événements aléatoires.
// Elle hérite de QObject pour pouvoir utiliser un QTimer et émettre des signaux vers l'interface.
class Simulation : public QObject
{
    Q_OBJECT

public:
    enum class Evenement {
        Aucun,
        InvasionPigeons,
        PanneCourant,
        GreveJardiniers,
        PanneTransports,
        TempeteNeige
    };

    explicit Simulation(QObject *parent = nullptr);

    Ville &getVille() { return m_ville; }
    const Ville &getVille() const { return m_ville; }

    int getCycle() const { return m_cycle; }
    Evenement getEvenementEnCours() const { return m_evenement; }
    int getCyclesRestants() const { return m_cyclesRestants; }
    bool estEnCours() const { return m_timer.isActive(); }
    bool estTerminee() const { return m_terminee; }

    // Probabilité (0 à 100) qu'un événement survienne à chaque cycle s'il n'y en a pas déjà un.
    void setProbabiliteEvenement(int pourcentage) { m_probabiliteEvenement = pourcentage; }

    static QString nomEvenement(Evenement e);
    static QString descriptionEvenement(Evenement e);

public slots:
    void cycleSuivant();                   // avance d'un cycle (bouton "Tour suivant" ou timer)
    void demarrer(int intervalleMs = 2000); // simulation automatique
    void arreter();
    void declencherEvenement(Evenement e); // utile pour tester un événement précis

signals:
    void cycleTermine(int numeroCycle);            // l'interface doit se rafraîchir
    void evenementDebute(const QString &message);
    void evenementTermine(const QString &message);
    void message(const QString &texte);            // ligne à ajouter au journal
    void partieTerminee(const QString &raison);

private:
    void tirerEvenementAleatoire();
    void appliquerEffets(Evenement e, bool actif);  // actif = true au début, false à la fin
    void terminerEvenement();

    Ville m_ville;
    QTimer m_timer;
    int m_cycle;
    Evenement m_evenement;
    int m_cyclesRestants;
    int m_probabiliteEvenement;
    bool m_terminee;
};

#endif // SIMULATION_H
