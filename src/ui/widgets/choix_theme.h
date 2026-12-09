// ----------------------------------------------------------------------------
// choix_theme.h
// Rôle    : la carte de choix d'apparence (Système / Clair / Sombre) et son aperçu peint.
// Module  : UI / widgets (sprint 05, réglages)   Auteur : Stane   Date : 10/12/2026
//
// POURQUOI DEUX CLASSES ICI
//   - ApercuApparence : une vignette de 96 x 56 qui MONTRE l'apparence, dessinée au
//     QPainter avec les couleurs réelles de `Palette` (jamais une image : une capture
//     vieillirait au premier changement de teinte, et le produit en a déjà changé deux fois).
//   - ChoixTheme : la carte cliquable elle-même. C'est un QAbstractButton : elle est donc
//     cochable, elle répond à la barre d'espace, elle reçoit le focus clavier et elle est
//     annoncée par les lecteurs d'écran — quatre choses qu'un QFrame cliquable n'aurait pas
//     sans les réécrire.
//
// CE QUE CE FICHIER NE FAIT PAS
//   Il n'applique aucun thème et n'écrit rien en base : il émet `choisi(apparence)` et se
//   contente de refléter l'état qu'on lui donne (`set_actif`). Un seul chemin décide, c'est
//   FenetrePrincipale (même règle que l'interrupteur de l'en-tête, correctif 11).
// ----------------------------------------------------------------------------
#ifndef CHOIX_THEME_H
#define CHOIX_THEME_H

#include <QAbstractButton>

class QLabel;

// Les trois apparences proposées. Volontairement distinct de
// ServiceParametres::PreferenceTheme : un widget ne connaît pas la couche métier (RT-13),
// et c'est l'appelant qui traduit l'un en l'autre.
enum class Apparence
{
    Systeme,
    Clair,
    Sombre
};

// La vignette. Peinte, pas capturée : elle suit donc toujours la palette du produit.
class ApercuApparence : public QWidget
{
    Q_OBJECT

public:
    explicit ApercuApparence(Apparence apparence, QWidget *parent = nullptr);
    void set_apparence(Apparence apparence);

protected:
    void paintEvent(QPaintEvent *evenement) override;

private:
    void peindre_vignette(QPainter *pinceau, const QRect &zone, bool sombre) const;

    Apparence m_apparence;
};

// La carte cliquable : vignette, titre, explication courte.
class ChoixTheme : public QAbstractButton
{
    Q_OBJECT

public:
    ChoixTheme(Apparence apparence, const QString &titre, const QString &explication,
               QWidget *parent = nullptr);

    Apparence apparence() const { return m_apparence; }

    // L'état actif est une PROPRIÉTÉ (lue par la feuille de style du produit), doublée de
    // l'état « coché » de QAbstractButton. Les deux disent la même chose : le premier pour
    // le dessin, le second pour l'accessibilité et la navigation au clavier.
    void set_actif(bool actif);
    bool est_actif() const { return m_actif; }

    // Un texte que seule la carte peut dire : la ligne d'état du mode système (« le système
    // demande actuellement le sombre, sur cette machine »). Vide = pas de ligne.
    void set_note(const QString &note);

    // Raccourci de fenêtre : la vignette et la note quand la détection système est
    // impossible sur cette machine (voir DetecteurThemeSysteme). On préfère l'écrire que de
    // laisser croire que le mode automatique fonctionne.
    void set_indisponible(bool indisponible);

    // Réduit la carte à ce qui porte l'information (titre, sélection, note) quand la
    // colonne est étroite : la vignette n'étant visible que si l'aperçu est affiché.
    void definir_compact(bool compact);

protected:
    // QAbstractButton::paintEvent est abstrait : la carte peint son FOND par la feuille de
    // style du produit (PE_Widget), et laisse ses enfants (vignette, textes) se peindre
    // eux-memes. Rien n'est dessine ici a la main, donc rien ne peut diverger du theme.
    void paintEvent(QPaintEvent *evenement) override;

private:
    Apparence m_apparence;
    ApercuApparence *m_apercu = nullptr;
    QLabel *m_note = nullptr;
    QLabel *m_explication = nullptr;
    bool m_compact = false;
    bool m_actif = false;
};

#endif // CHOIX_THEME_H
