#include "parc.h"

Parc::Parc(const QString &nom, double bonusSatisfaction)
    : Batiment(nom, COUT, 8.0, 2.0)   // l'arrosage consomme de l'eau
    , m_bonusSatisfaction(bonusSatisfaction)
    , m_greveJardiniers(false)
{
}

QString Parc::getDescription() const
{
    return QString("%1 (niv. %2) - Satisfaction +%3%4")
        .arg(m_nom)
        .arg(m_niveau)
        .arg(getBonusSatisfaction(), 0, 'f', 1)
        .arg(m_greveJardiniers ? " [GRÈVE]" : "");
}

void Parc::ameliorer()
{
    Batiment::ameliorer();
    m_bonusSatisfaction += 3.0;
}
