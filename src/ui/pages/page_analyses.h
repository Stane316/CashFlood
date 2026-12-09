// ----------------------------------------------------------------------------
// page_analyses.h
// Rôle : onglet autonome S10, calendrier et jusqu'à trois analyses.
// Module : S10 (N-3, N-4)   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
#ifndef PAGE_ANALYSES_H
#define PAGE_ANALYSES_H
#include <QDate>
#include <QWidget>
class QLabel;
class CalendrierThermique;
class ServiceTransaction;
class ServiceCategorie;
class PageAnalyses : public QWidget
{
    Q_OBJECT
public:
    PageAnalyses(ServiceTransaction *transactions, ServiceCategorie *categories,
                 QWidget *parent = nullptr);
    void invalider();
    void rafraichir_si_necessaire();
signals:
    void jour_choisi(const QDate &date);
private:
    ServiceTransaction *m_transactions;
    ServiceCategorie *m_categories;
    CalendrierThermique *m_calendrier;
    QLabel *m_synthese;
    QLabel *m_explication;
    QLabel *m_complement;
    QLabel *m_cartes[3];
    bool m_invalide = true;
    QDate m_date_chargee;
};
#endif // PAGE_ANALYSES_H
