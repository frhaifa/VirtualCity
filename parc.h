#ifndef PARC_H
#define PARC_H

#include "batiment.h"

// Un parc améliore la satisfaction des habitants et réduit un peu la pollution.
class Parc : public Batiment
{
public:
    explicit Parc(const QString &nom = "Parc", double bonusSatisfaction = 5.0);

    QString getType() const override { return "Parc"; }
    QString getDescription() const override;

    // Pendant une grève des jardiniers, l'effet du parc est divisé par deux.
    double getBonusSatisfaction() const override
    {
        return m_greveJardiniers ? m_bonusSatisfaction / 2.0 : m_bonusSatisfaction;
    }

    // Pollution négative = le parc absorbe de la pollution.
    double getPollution() const override { return -2.0 * m_niveau; }

    void setGreveJardiniers(bool greve) { m_greveJardiniers = greve; }
    bool estEnGreve() const { return m_greveJardiniers; }

    void ameliorer() override;   // + 3 points de satisfaction par niveau

    static const int COUT = 1500;

private:
    double m_bonusSatisfaction;   // points de satisfaction
    bool m_greveJardiniers;
};

#endif // PARC_H
