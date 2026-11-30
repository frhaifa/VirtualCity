#ifndef MAISON_H
#define MAISON_H

#include "batiment.h"

// Une maison accueille des habitants.
class Maison : public Batiment
{
public:
    explicit Maison(const QString &nom = "Maison", int capacite = 10);

    QString getType() const override { return "Maison"; }
    QString getDescription() const override;

    int getCapaciteHabitants() const override { return m_capacite; }

    void ameliorer() override;   // + 5 places par niveau

    static const int COUT = 1000;  // prix de construction

private:
    int m_capacite;
};

#endif // MAISON_H
