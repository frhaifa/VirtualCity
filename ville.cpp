#include "ville.h"
#include "maison.h"
#include "usine.h"
#include "parc.h"

#include <QtGlobal>   // qBound, qMin

// Consommation de chaque habitant, en plus de celle des bâtiments
static const double EAU_PAR_HABITANT = 0.3;           // m³ par cycle
static const double ELECTRICITE_PAR_HABITANT = 0.5;   // kWh par cycle
static const int IMPOT_PAR_HABITANT = 10;             // argent par cycle

Ville::Ville(const QString &nom, int budgetInitial)
    : m_nom(nom)
    , m_budget(budgetInitial)
    , m_population(0)
    , m_satisfaction(50.0)
    , m_dechets(0.0)
    , m_multiplicateurElectricite(1.0)
    , m_malusSatisfaction(0.0)
    , m_usinesEnMarche(true)
    , m_greveJardiniers(false)
{
}

Ville::~Ville()
{
    qDeleteAll(m_batiments);   // delete sur chaque Batiment* (destructeur virtuel)
    m_batiments.clear();
}

// ============================================================
//                     Gestion des bâtiments
// ============================================================

bool Ville::payer(int montant)
{
    if (montant > m_budget)
        return false;
    m_budget -= montant;
    return true;
}

Maison *Ville::construireMaison(const QString &nom)
{
    if (!payer(Maison::COUT))
        return nullptr;
    Maison *m = new Maison(nom);
    m_batiments.append(m);
    return m;
}

Usine *Ville::construireUsine(const QString &nom)
{
    if (!payer(Usine::COUT))
        return nullptr;
    Usine *u = new Usine(nom);
    u->setEnMarche(m_usinesEnMarche);   // si une tempête est en cours, elle démarre à l'arrêt
    m_batiments.append(u);
    return u;
}

Parc *Ville::construireParc(const QString &nom)
{
    if (!payer(Parc::COUT))
        return nullptr;
    Parc *p = new Parc(nom);
    p->setGreveJardiniers(m_greveJardiniers);
    m_batiments.append(p);
    return p;
}

bool Ville::supprimerBatiment(int id)
{
    for (int i = 0; i < m_batiments.size(); ++i) {
        if (m_batiments[i]->getId() == id) {
            Batiment *b = m_batiments.takeAt(i);   // retire de la liste
            m_budget += b->getCout() / 2;          // remboursement partiel
            delete b;
            ajusterPopulationACapacite();          // les habitants d'une maison détruite partent
            return true;
        }
    }
    return false;
}

bool Ville::ameliorerBatiment(int id)
{
    Batiment *b = trouverBatiment(id);
    if (!b || !payer(b->getCoutAmelioration()))
        return false;
    b->ameliorer();   // appel polymorphe : Maison::ameliorer, Usine::ameliorer...
    return true;
}

bool Ville::renommerBatiment(int id, const QString &nouveauNom)
{
    Batiment *b = trouverBatiment(id);
    if (!b || nouveauNom.trimmed().isEmpty())
        return false;
    b->setNom(nouveauNom.trimmed());
    return true;
}

Batiment *Ville::trouverBatiment(int id) const
{
    for (Batiment *b : m_batiments)
        if (b->getId() == id)
            return b;
    return nullptr;
}

Batiment *Ville::batimentEn(const QPoint &caseCarte) const
{
    for (Batiment *b : m_batiments)
        if (b->getPosition() == caseCarte)
            return b;
    return nullptr;
}

int Ville::compterBatiments(const QString &type) const
{
    int n = 0;
    for (const Batiment *b : m_batiments)
        if (b->getType() == type)
            ++n;
    return n;
}

// ============================================================
//                     Gestion des habitants
// ============================================================

int Ville::getCapaciteTotale() const
{
    int total = 0;
    for (const Batiment *b : m_batiments)
        total += b->getCapaciteHabitants();   // 0 pour les usines et les parcs
    return total;
}

int Ville::ajouterHabitants(int nombre)
{
    if (nombre <= 0)
        return 0;
    int placesLibres = getCapaciteTotale() - m_population;
    int ajoutes = qMin(nombre, placesLibres);
    m_population += ajoutes;
    return ajoutes;
}

int Ville::retirerHabitants(int nombre)
{
    if (nombre <= 0)
        return 0;
    int retires = qMin(nombre, m_population);
    m_population -= retires;
    return retires;
}

void Ville::ajusterPopulationACapacite()
{
    m_population = qMin(m_population, getCapaciteTotale());
}

// ============================================================
//                          Ressources
// ============================================================

double Ville::getProductionEau() const
{
    double total = 0;
    for (const Batiment *b : m_batiments)
        total += b->getProductionEau();
    return total;
}

double Ville::getProductionElectricite() const
{
    double total = 0;
    for (const Batiment *b : m_batiments)
        total += b->getProductionElectricite();
    return total;
}

double Ville::getConsommationEau() const
{
    double total = m_population * EAU_PAR_HABITANT;
    for (const Batiment *b : m_batiments)
        total += b->getConsommationEau();
    return total;
}

double Ville::getConsommationElectricite() const
{
    double total = m_population * ELECTRICITE_PAR_HABITANT;
    for (const Batiment *b : m_batiments)
        total += b->getConsommationElectricite();
    return total * m_multiplicateurElectricite;   // x1.5 pendant une panne de courant
}

double Ville::getPollution() const
{
    double total = 0;
    for (const Batiment *b : m_batiments)
        total += b->getPollution();   // positive pour les usines, négative pour les parcs
    return qMax(0.0, total);
}

double Ville::getBonusParcs() const
{
    double total = 0;
    for (const Batiment *b : m_batiments)
        total += b->getBonusSatisfaction();
    return total;
}

double Ville::calculerSatisfaction() const
{
    double s = 50.0;                    // satisfaction de base
    s += getBonusParcs();               // les parcs rendent heureux
    s -= getPollution() * 0.5;          // la pollution rend malheureux
    s -= m_dechets * 0.5;               // les déchets aussi
    if (getConsommationEau() > getProductionEau())
        s -= 20.0;                      // pénurie d'eau
    if (getConsommationElectricite() > getProductionElectricite())
        s -= 20.0;                      // pénurie d'électricité
    s -= m_malusSatisfaction;           // événements en cours
    return qBound(0.0, s, 100.0);
}

int Ville::getImpotsParCycle() const
{
    // Des habitants très mécontents paient moins bien leurs impôts
    double facteur = m_satisfaction < 30.0 ? 0.5 : 1.0;
    return static_cast<int>(m_population * IMPOT_PAR_HABITANT * facteur);
}

int Ville::getEntretienParCycle() const
{
    int total = 0;
    for (const Batiment *b : m_batiments)
        total += b->getCout() * b->getNiveau() / 50;   // 2 % du prix par niveau
    return total;
}

void Ville::finDeCycle()
{
    // 1. Budget
    m_budget += getImpotsParCycle() - getEntretienParCycle();

    // 2. Satisfaction
    m_satisfaction = calculerSatisfaction();

    // 3. Évolution naturelle de la population
    int placesLibres = getCapaciteTotale() - m_population;
    if (m_satisfaction >= 60.0 && placesLibres > 0) {
        ajouterHabitants(qMax(1, placesLibres / 5));        // des gens emménagent
    } else if (m_satisfaction < 30.0 && m_population > 0) {
        retirerHabitants(qMax(1, m_population / 10));       // des gens déménagent
    }
}

// ============================================================
//                    Effets des événements
// ============================================================

void Ville::setUsinesEnMarche(bool enMarche)
{
    m_usinesEnMarche = enMarche;
    for (Batiment *b : m_batiments)
        if (Usine *u = dynamic_cast<Usine *>(b))   // ce bâtiment est-il une usine ?
            u->setEnMarche(enMarche);
}

void Ville::setGreveJardiniers(bool greve)
{
    m_greveJardiniers = greve;
    for (Batiment *b : m_batiments)
        if (Parc *p = dynamic_cast<Parc *>(b))
            p->setGreveJardiniers(greve);
}

bool Ville::nettoyer()
{
    if (m_dechets <= 0.0 || !payer(COUT_NETTOYAGE))
        return false;
    m_dechets = 0.0;
    return true;
}
