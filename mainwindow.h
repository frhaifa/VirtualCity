#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include "simulation.h"

class QButtonGroup;
class QLabel;
class FicheBatiment;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    // Clics sur la carte
    void caseCliquee(const QPoint &c, int idBatiment);
    void annulerOutil();

    // Actions sur un bâtiment (depuis la fiche)
    void ameliorer(int id);
    void renommer(int id);
    void demolirAvecConfirmation(int id);

    // Barre du bas
    void ajouterHabitants();
    void retirerHabitants();
    void changerVitesse(int vitesse);   // 0 = pause, 1, 2, 3 = de plus en plus vite
    void nettoyer();

    // Simulation -> interface
    void ajouterAuJournal(const QString &texte);
    void evenementDebute();
    void finDePartie(const QString &raison);
    void rafraichir();

private:
    void construireSur(const QPoint &c);
    void demolir(int id);
    void selectionner(int id);
    void installerStyle();
    static void styliserPastille(QLabel *label, const QString &texte, bool alerte);

    Ui::MainWindow *ui;
    Simulation m_simulation;
    FicheBatiment *m_fiche;
    QButtonGroup *m_outils;
    QButtonGroup *m_vitesses;
};
#endif // MAINWINDOW_H
