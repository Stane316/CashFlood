// ----------------------------------------------------------------------------
// calendrier_thermique.h
// Rôle : calendrier dessiné, accessible au clavier, données fournies par le service.
// Module : S10 (N-3)   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
#ifndef CALENDRIER_THERMIQUE_H
#define CALENDRIER_THERMIQUE_H
#include <QColor>
#include <QMap>
#include <QWidget>
#include "core/modele/depense_jour.h"

class CalendrierThermique : public QWidget
{
    Q_OBJECT
public:
    explicit CalendrierThermique(QWidget *parent = nullptr);
    void definir_donnees(const QDate &reference, const QList<DepenseJour> &jours);
    QDate debut() const { return m_debut; }
    QDate fin() const { return m_fin; }
    QDate debut_visible() const;
    QDate fin_visible() const;
    int mois_visibles() const;
    void periode_precedente();
    void periode_suivante();
    QDate selection() const { return m_selection; }
    QRect rectangle_jour(const QDate &date) const;
    QString texte_jour(const QDate &date) const;
    QString synthese() const;
    int niveau_jour(const QDate &date) const;
    static QColor couleur_niveau(int niveau);
    QSize sizeHint() const override;
signals:
    void jour_choisi(const QDate &date);
    void periode_visible_modifiee();
protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool event(QEvent *event) override;
private:
    QDate date_en_position(const QPoint &point) const;
    QDate debut_grille() const;
    int largeur_case() const;
    void selectionner(const QDate &date);
    QDate m_debut, m_fin, m_selection;
    QDate m_jour_survole;
    int m_decalage_mois = 0;
    QMap<QDate, DepenseJour> m_jours;
    QMap<QDate, int> m_niveaux;
};
#endif // CALENDRIER_THERMIQUE_H
