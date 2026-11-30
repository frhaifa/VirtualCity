#include "simulation.h"

#include <QRandomGenerator>

Simulation::Simulation(QObject *parent)
    : QObject(parent)
    , m_cycle(0)
    , m_evenement(Evenement::Aucun)
    , m_cyclesRestants(0)
    , m_probabiliteEvenement(20)
    , m_terminee(false)
{
    // À chaque "tic" du timer, on avance d'un cycle
    connect(&m_timer, &QTimer::timeout, this, &Simulation::cycleSuivant);
}

// ============================================================
//                    Textes des événements
// ============================================================

QString Simulation::nomEvenement(Evenement e)
{
    switch (e) {
    case Evenement::InvasionPigeons: return "Invasion de pigeons géants";
    case Evenement::PanneCourant:    return "Panne de courant";
    case Evenement::GreveJardiniers: return "Grève des jardiniers";
    case Evenement::PanneTransports: return "Panne des transports publics";
    case Evenement::TempeteNeige:    return "Tempête de neige";
    case Evenement::Aucun:           break;
    }
    return "Aucun";
}

QString Simulation::descriptionEvenement(Evenement e)
{
    switch (e) {
    case Evenement::InvasionPigeons:
        return "Satisfaction -15 %, les déchets s'accumulent. Appelez le service de nettoyage !";
    case Evenement::PanneCourant:
        return "Consommation d'électricité +50 %.";
    case Evenement::GreveJardiniers:
        return "Satisfaction -20 %, l'effet des parcs est divisé par deux.";
    case Evenement::PanneTransports:
        return "Déplacements perturbés : forte baisse de la satisfaction (-25 %).";
    case Evenement::TempeteNeige:
        return "Routes bloquées : les usines sont à l'arrêt, satisfaction -10 %.";
    case Evenement::Aucun:
        break;
    }
    return "Tout va bien en ville.";
}

// ============================================================
//                    Déroulement d'un cycle
// ============================================================

void Simulation::cycleSuivant()
{
    if (m_terminee)
        return;

    m_cycle++;

    // 1. Un événement en cours se poursuit ou se termine ; sinon un nouveau peut survenir
    if (m_evenement != Evenement::Aucun) {
        m_cyclesRestants--;
        if (m_cyclesRestants <= 0)
            terminerEvenement();
    } else {
        tirerEvenementAleatoire();
    }

    // Les pigeons salissent la ville à chaque cycle tant qu'ils sont là
    if (m_evenement == Evenement::InvasionPigeons)
        m_ville.ajouterDechets(10.0);

    // 2. La ville calcule son budget, sa satisfaction et sa population
    m_ville.finDeCycle();

    emit message(QString("Cycle %1 : budget %2, population %3, satisfaction %4 %")
                     .arg(m_cycle)
                     .arg(m_ville.getBudget())
                     .arg(m_ville.getPopulation())
                     .arg(m_ville.getSatisfaction(), 0, 'f', 0));

    // 3. Fin de partie ?
    if (m_ville.getBudget() < 0) {
        m_terminee = true;
        arreter();
        emit partieTerminee("La ville est en faillite : le budget est négatif !");
    }

    emit cycleTermine(m_cycle);
}

void Simulation::demarrer(int intervalleMs)
{
    if (!m_terminee)
        m_timer.start(intervalleMs);
}

void Simulation::arreter()
{
    m_timer.stop();
}

// ============================================================
//                         Événements
// ============================================================

void Simulation::tirerEvenementAleatoire()
{
    // bounded(100) donne un nombre entre 0 et 99
    if (QRandomGenerator::global()->bounded(100) >= m_probabiliteEvenement)
        return;

    // On choisit un des 5 événements (les valeurs 1 à 5 de l'enum)
    int choix = QRandomGenerator::global()->bounded(1, 6);
    declencherEvenement(static_cast<Evenement>(choix));
}

void Simulation::declencherEvenement(Evenement e)
{
    if (e == Evenement::Aucun)
        return;
    if (m_evenement != Evenement::Aucun)
        terminerEvenement();   // un seul événement à la fois

    m_evenement = e;
    m_cyclesRestants = QRandomGenerator::global()->bounded(2, 5);   // dure 2 à 4 cycles
    appliquerEffets(e, true);

    QString texte = QString("⚠ %1 ! %2 (durée : %3 cycles)")
                        .arg(nomEvenement(e), descriptionEvenement(e))
                        .arg(m_cyclesRestants);
    emit evenementDebute(texte);
    emit message(texte);
}

void Simulation::terminerEvenement()
{
    if (m_evenement == Evenement::Aucun)
        return;

    appliquerEffets(m_evenement, false);
    QString texte = QString("✔ Fin de l'événement : %1.").arg(nomEvenement(m_evenement));
    m_evenement = Evenement::Aucun;
    m_cyclesRestants = 0;

    emit evenementTermine(texte);
    emit message(texte);
}

void Simulation::appliquerEffets(Evenement e, bool actif)
{
    switch (e) {
    case Evenement::InvasionPigeons:
        m_ville.setMalusSatisfaction(actif ? 15.0 : 0.0);
        if (actif)
            m_ville.ajouterDechets(20.0);   // les déchets restent tant qu'on ne nettoie pas
        break;
    case Evenement::PanneCourant:
        m_ville.setMultiplicateurElectricite(actif ? 1.5 : 1.0);
        break;
    case Evenement::GreveJardiniers:
        m_ville.setMalusSatisfaction(actif ? 20.0 : 0.0);
        m_ville.setGreveJardiniers(actif);
        break;
    case Evenement::PanneTransports:
        m_ville.setMalusSatisfaction(actif ? 25.0 : 0.0);
        break;
    case Evenement::TempeteNeige:
        m_ville.setUsinesEnMarche(!actif);
        m_ville.setMalusSatisfaction(actif ? 10.0 : 0.0);
        break;
    case Evenement::Aucun:
        break;
    }
}
