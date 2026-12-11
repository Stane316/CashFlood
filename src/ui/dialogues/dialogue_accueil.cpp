// S20 : adaptation native de l'interaction AnimatedList, sans dependance React.
#include "dialogue_accueil.h"
#include "ui_dialogue_accueil.h"
#include <QBoxLayout>
#include <QCheckBox>
#include <QGraphicsOpacityEffect>
#include <QLabel>
#include <QFrame>
#include <QPixmap>
#include <QPainter>
#include <QPainterPath>
#include <QKeyEvent>
#include <QVariantAnimation>
#include <QEasingCurve>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QComboBox>
#include <QSpinBox>
#include <QShowEvent>
#include <QTimer>
#include <QSignalBlocker>
#include <QStackedWidget>
#include "ui/theme.h"

namespace {
// Motifs statiques et sobres inspirés des flux du logo, dessinés sous les enfants.
class FondAccueil : public QFrame {
public: explicit FondAccueil(QWidget *parent) : QFrame(parent) {}
protected:
    void paintEvent(QPaintEvent *event) override {
        QFrame::paintEvent(event);
        QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        p.setClipRect(rect().adjusted(2,2,-2,-2));
        for (int i=0;i<3;++i) {
            QPainterPath chemin; const qreal y=height()*(0.72+i*0.045);
            chemin.moveTo(width()*0.42,y);
            chemin.cubicTo(width()*0.61,y-height()*0.20,width()*0.83,y+height()*0.16,width()*1.08,y-height()*0.12);
            p.setPen(QPen(QColor(150,224,255,20),4+i*2)); p.drawPath(chemin);
        }
    }
};
}

ListeProfilsAnimee::ListeProfilsAnimee(QWidget *parent) : QScrollArea(parent)
{
    setObjectName(QStringLiteral("listeChoixAccueil"));
    setAccessibleName(tr("Choisissez un parcours de démarrage"));
    setFocusPolicy(Qt::StrongFocus); setFrameShape(QFrame::NoFrame);
    setWidgetResizable(true); setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setMinimumHeight(190);
    m_contenu = new QWidget(this); m_contenu->setObjectName(QStringLiteral("contenuCartesProfils"));
    auto *layout = new QVBoxLayout(m_contenu); layout->setContentsMargins(6,6,6,6); layout->setSpacing(7);
    m_indicateur = new QFrame(m_contenu); m_indicateur->setObjectName(QStringLiteral("indicateurProfil"));
    m_indicateur->hide(); m_indicateur->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_glissement = new QPropertyAnimation(m_indicateur,"geometry",this);
    m_glissement->setDuration(220); m_glissement->setEasingCurve(QEasingCurve::OutCubic);
    const QStringList titres = QStringList() << tr("Gestion équilibrée") << tr("Dépenses élevées")
        << tr("Épargne régulière") << tr("Épargne intensive") << tr("Créer mon propre profil");
    const QStringList sousTitres = QStringList() << tr("Un budget proche de l'équilibre")
        << tr("Des dépenses supérieures aux revenus") << tr("Mettre de côté chaque mois")
        << tr("Privilégier fortement l'épargne") << tr("Démarrer avec mes propres données");
    for (int i=0; i<titres.size(); ++i) {
        auto *carte = new QPushButton(m_contenu);
        carte->setObjectName(QStringLiteral("carteProfil%1").arg(i));
        carte->setAccessibleName(titres[i]); carte->setAccessibleDescription(sousTitres[i]);
        carte->setFocusPolicy(Qt::StrongFocus); carte->setMinimumHeight(62);
        auto *ligne = new QHBoxLayout(carte); ligne->setContentsMargins(14,7,14,7); ligne->setSpacing(12);
        auto *numero = new QLabel(QStringLiteral("%1").arg(i+1,2,10,QLatin1Char('0')),carte);
        numero->setObjectName(QStringLiteral("numeroProfil")); numero->setAttribute(Qt::WA_TransparentForMouseEvents);
        auto *textes = new QVBoxLayout; textes->setSpacing(3);
        auto *titre = new QLabel(titres[i],carte); titre->setObjectName(QStringLiteral("titreProfil"));
        QFont gras=titre->font(); gras.setBold(true); titre->setFont(gras);
        auto *description = new QLabel(sousTitres[i],carte); description->setObjectName(QStringLiteral("descriptionProfil")); description->setWordWrap(true);
        titre->setAttribute(Qt::WA_TransparentForMouseEvents); description->setAttribute(Qt::WA_TransparentForMouseEvents);
        textes->addWidget(titre); textes->addWidget(description);
        auto *fleche = new QLabel(QStringLiteral("›"),carte); fleche->setObjectName(QStringLiteral("flecheProfil")); fleche->setAttribute(Qt::WA_TransparentForMouseEvents);
        ligne->addWidget(numero); ligne->addLayout(textes,1); ligne->addWidget(fleche);
        carte->installEventFilter(this); layout->addWidget(carte); m_cartes.append(carte);
        connect(carte,&QPushButton::clicked,this,[this,i]() { setCurrentRow(i); });
    }
    layout->addStretch(1); setWidget(m_contenu); appliquer_theme();
}
QPushButton *ListeProfilsAnimee::carte(int index) const { return index>=0 && index<count() ? m_cartes[index] : nullptr; }
void ListeProfilsAnimee::setCurrentRow(int index)
{
    if (index < 0 || index >= count() || index == m_courant) return;
    m_courant=index; ensureWidgetVisible(m_cartes[index],0,10); deplacer_selection(true); emit currentRowChanged(index);
}
void ListeProfilsAnimee::deplacer_selection(bool animer)
{
    if (m_courant<0 || m_courant>=count()) return;
    const QRect cible=m_cartes[m_courant]->geometry();
    m_glissement->stop();
    if (!m_indicateur->isVisible() || !animer || m_reduire) { m_indicateur->setGeometry(cible); m_indicateur->show(); }
    else { m_glissement->setStartValue(m_indicateur->geometry()); m_glissement->setEndValue(cible); m_glissement->start(); }
    m_indicateur->lower();
}
void ListeProfilsAnimee::definir_reduction(bool reduire)
{
    m_reduire=reduire;
    if (reduire) { m_glissement->stop(); for (QPushButton *carte : m_cartes) { for (QPropertyAnimation *a: carte->findChildren<QPropertyAnimation *>()) a->stop(); carte->setMinimumHeight(62); carte->setMaximumHeight(QWIDGETSIZE_MAX); } deplacer_selection(false); }
}
void ListeProfilsAnimee::demarrer_apparition()
{
    if (m_reduire) return;
    for (int i=0;i<count();++i) {
        QPushButton *carte=m_cartes[i]; carte->setMinimumHeight(0); carte->setMaximumHeight(0);
        QTimer::singleShot(i*55,carte,[this,carte]() {
            if (m_reduire) { carte->setMinimumHeight(62); carte->setMaximumHeight(QWIDGETSIZE_MAX); return; }
            auto *a=new QPropertyAnimation(carte,"maximumHeight",carte);
            a->setDuration(280); a->setStartValue(0); a->setEndValue(70); a->setEasingCurve(QEasingCurve::OutBack);
            connect(a,&QPropertyAnimation::finished,carte,[this,carte]() { carte->setMinimumHeight(62); carte->setMaximumHeight(QWIDGETSIZE_MAX); deplacer_selection(false); });
            a->start(QAbstractAnimation::DeleteWhenStopped);
        });
    }
}
bool ListeProfilsAnimee::eventFilter(QObject *obj,QEvent *event)
{
    if (event->type()==QEvent::KeyPress) {
        auto *key=static_cast<QKeyEvent *>(event);
        if (key->key()==Qt::Key_Up || key->key()==Qt::Key_Down || key->key()==Qt::Key_Home || key->key()==Qt::Key_End || key->key()==Qt::Key_Return || key->key()==Qt::Key_Enter) { keyPressEvent(key); return key->isAccepted(); }
    }
    return QScrollArea::eventFilter(obj,event);
}
void ListeProfilsAnimee::keyPressEvent(QKeyEvent *event)
{
    int index=m_courant;
    switch(event->key()) {
    case Qt::Key_Home: index=0; break; case Qt::Key_End: index=count()-1; break;
    case Qt::Key_Up: index=qMax(0,m_courant-1); break; case Qt::Key_Down: index=qMin(count()-1,m_courant+1); break;
    case Qt::Key_Enter: case Qt::Key_Return: if(m_courant>=0) emit activated(); event->accept(); return;
    default: QScrollArea::keyPressEvent(event); return;
    }
    setCurrentRow(index); if (carte(index)) carte(index)->setFocus(Qt::OtherFocusReason); event->accept();
}
void ListeProfilsAnimee::resizeEvent(QResizeEvent *event) { QScrollArea::resizeEvent(event); QTimer::singleShot(0,this,[this](){ deplacer_selection(false); }); }
void ListeProfilsAnimee::appliquer_theme()
{
    setStyleSheet(QStringLiteral("QScrollArea { background: transparent; border: 0; } QWidget#contenuCartesProfils { background: transparent; } QPushButton { text-align:left; background:%1; border:1px solid %2; border-radius:14px; } QPushButton:hover { border:2px solid %3; } QPushButton:focus { border:2px solid %3; } QLabel { background:transparent; color:%4; border:0; } QLabel#numeroProfil, QLabel#flecheProfil { color:%3; font-weight:bold; font-size:18px; } QLabel#descriptionProfil { color:%5; } QFrame#indicateurProfil { background:%6; border:2px solid %3; border-radius:14px; }")
        .arg(Theme::fondSurface(),Theme::bordureInteraction(),Theme::accent(),Theme::textePrincipal(),Theme::texteSecondaire(),Theme::selection()));
    // Les cartes transparentes laissent voir le repère animé sous la sélection.
    for (QPushButton *carte : m_cartes) carte->setStyleSheet(QStringLiteral("QPushButton { background: transparent; }"));
}

DialogueAccueil::DialogueAccueil(ServiceParametres *parametres, QWidget *parent)
    : QDialog(parent), m_ui(new Ui::DialogueAccueil)
{
    m_ui->setupUi(this);
    if (parametres) {
        m_ui->compteur_jour->setValue(parametres->jour_debut_mois());
        const auto preference = parametres->preference_theme();
        m_ui->liste_deroulante_theme->setCurrentIndex(preference == ServiceParametres::PreferenceTheme::Sombre ? 1 :
                                    preference == ServiceParametres::PreferenceTheme::Systeme ? 2 : 0);
    }
    m_ui->liste_deroulante_profil->addItem(tr("Épargne intensive"));
    construire_parcours();
    connect(m_ui->bouton_creer, &QPushButton::clicked, this, [this]() { done(Creer); });
    connect(m_ui->bouton_exemple, &QPushButton::clicked, this, [this]() { done(Exemple); });
    connect(m_ui->bouton_passer, &QPushButton::clicked, this, &QDialog::reject);
    // Le combo historique reste synchronise pour les appelants et tests S09 existants.
    connect(m_ui->liste_deroulante_profil, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this](int i) { if (i >= 0) m_choix->setCurrentRow(i); });
    connect(Theme::notificateur(), &NotificateurTheme::theme_change, this, &DialogueAccueil::appliquer_theme);
    appliquer_theme();
}
DialogueAccueil::~DialogueAccueil() { delete m_ui; }

void DialogueAccueil::construire_parcours()
{
    setObjectName(QStringLiteral("dialogueAccueilS20"));
    resize(820, 510);
    m_ui->etiquette_titre->hide();
    m_ui->etiquette_introduction->hide();
    m_ui->verticalLayout->removeItem(m_ui->formLayout);
    m_ui->etiquette_profil->hide(); m_ui->liste_deroulante_profil->hide();
    // Ces boutons et objets S09 restent disponibles ; la nouvelle interface les commande.
    m_ui->bouton_creer->hide(); m_ui->bouton_exemple->hide();

    m_etapes = new QStackedWidget(this); m_etapes->setObjectName(QStringLiteral("etapesAccueil"));
    QWidget *choix = new QWidget(m_etapes);
    m_liste_et_detail = new QBoxLayout(QBoxLayout::LeftToRight, choix);
    m_liste_et_detail->setContentsMargins(0,0,0,0);
    m_choix = new ListeProfilsAnimee(choix);
    // Présentation du produit et liste de profils : pas de panneau de description redondant.
    auto *presentation = new FondAccueil(choix);
    presentation->setObjectName(QStringLiteral("presentationCashFlood"));
    presentation->setStyleSheet(QStringLiteral("QFrame#presentationCashFlood { background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #0b3273,stop:0.58 #104b99,stop:1 #1476a5); border-radius:20px; } QLabel { color:#f1fbff; background:transparent; }"));
    auto *contenu_presentation = new QVBoxLayout(presentation);
    contenu_presentation->setContentsMargins(30, 28, 30, 28); contenu_presentation->setSpacing(14);
    auto *logo = new QLabel(presentation); logo->setObjectName(QStringLiteral("logoPresentationAccueil"));
    const QPixmap image(QStringLiteral(":/identite/cashflood.png"));
    if (!image.isNull()) logo->setPixmap(image.scaled(84,84,Qt::KeepAspectRatio,Qt::SmoothTransformation));
    logo->setAccessibleName(tr("Logo Cash Flood"));
    auto *marque = new QLabel(tr("CASH FLOOD"), presentation);
    QFont police_marque=marque->font(); police_marque.setBold(true); police_marque.setPointSize(16); marque->setFont(police_marque);
    auto *accroche = new QLabel(tr("Reprenez le contrôle\nde votre argent."), presentation);
    QFont police_accroche=accroche->font(); police_accroche.setBold(true); police_accroche.setPointSize(22); accroche->setFont(police_accroche); accroche->setWordWrap(true);
    auto *promesse = new QLabel(tr("Vos revenus, vos dépenses, vos budgets et votre épargne réunis dans un espace pensé pour mieux comprendre et gérer vos finances."), presentation); promesse->setWordWrap(true);
    auto *pont = new QLabel(tr("Une meilleure vision de vos finances commence ici. Choisissez votre point de départ. →"), presentation); pont->setWordWrap(true);
    contenu_presentation->addWidget(logo); contenu_presentation->addWidget(marque); contenu_presentation->addStretch(1);
    contenu_presentation->addWidget(accroche); contenu_presentation->addWidget(promesse); contenu_presentation->addSpacing(12); contenu_presentation->addWidget(pont); contenu_presentation->addStretch(1);
    auto *colonne_profils=new QWidget(choix); auto *contenu_profils=new QVBoxLayout(colonne_profils);
    contenu_profils->setContentsMargins(12,12,12,12); contenu_profils->setSpacing(8);
    auto *titre_profils=new QLabel(tr("Choisissez votre point de départ"),colonne_profils);
    QFont police_titre=titre_profils->font(); police_titre.setBold(true); police_titre.setPointSize(16); titre_profils->setFont(police_titre); titre_profils->setWordWrap(true);
    auto *explication=new QLabel(tr("Sélectionnez un profil. Aucun exemple n'est ajouté sans votre confirmation."),colonne_profils); explication->setWordWrap(true);
    contenu_profils->addWidget(titre_profils); contenu_profils->addWidget(explication); contenu_profils->addSpacing(8); contenu_profils->addWidget(m_choix, 1);
    m_liste_et_detail->addWidget(presentation, 11); m_liste_et_detail->addWidget(colonne_profils, 9);
    m_detail = new QLabel(choix); m_detail->hide(); // compatibilité objet, pas de panneau latéral
    QWidget *reglages = new QWidget(m_etapes); auto *contenu = new QVBoxLayout(reglages);
    contenu->setContentsMargins(0,0,0,0);
    m_resume = new QLabel(reglages); m_resume->setWordWrap(true); m_resume->setObjectName(QStringLiteral("resumeAccueil"));
    // L'effet de transition ne doit pas englober les effets des tuiles Qt : Qt 5.12
    // ne supporte pas de façon fiable les effets graphiques imbriqués sur le même painter.
    m_opacite = new QGraphicsOpacityEffect(m_resume); m_opacite->setOpacity(1.0); m_resume->setGraphicsEffect(m_opacite);
    m_animation = new QPropertyAnimation(m_opacite, "opacity", this); m_animation->setDuration(160);
    // Zone défilante pour garder les commandes accessibles même en petite fenêtre.
    auto *defilement = new QScrollArea(reglages);
    defilement->setObjectName(QStringLiteral("defilementReglagesAccueil"));
    defilement->setFrameShape(QFrame::NoFrame); defilement->setWidgetResizable(true);
    defilement->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *page = new QWidget(defilement); auto *pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(32, 28, 32, 28); pageLayout->setSpacing(24);
    auto *entete = new QLabel(tr("Personnalisez votre expérience"), page);
    QFont policeEntete=entete->font(); policeEntete.setBold(true); policeEntete.setPointSize(22); entete->setFont(policeEntete); entete->setWordWrap(true);
    auto *description = new QLabel(tr("Définissez le début de votre mois budgétaire et choisissez votre apparence. Vous pourrez les modifier plus tard."), page);
    description->setWordWrap(true);
    auto *jour = new QComboBox(page); jour->setObjectName(QStringLiteral("choixJourBudgetAccueil"));
    jour->setMinimumHeight(50); m_ui->liste_deroulante_theme->setMinimumHeight(50);
    jour->setAccessibleName(tr("Premier jour du mois budgétaire"));
    for (int i=1; i<=28; ++i) jour->addItem(tr("Jour %1").arg(i),i);
    jour->setCurrentIndex(m_ui->compteur_jour->value()-1);
    connect(jour, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this,jour](int index) {
        if (index>=0) m_ui->compteur_jour->setValue(jour->itemData(index).toInt());
    });
    connect(m_ui->compteur_jour, QOverload<int>::of(&QSpinBox::valueChanged), this, [jour](int valeur) { jour->setCurrentIndex(valeur-1); });
    m_ui->compteur_jour->hide();
    // Réutiliser les objets du formulaire initial pour conserver les interfaces existantes.
    m_ui->formLayout->removeWidget(m_ui->etiquette_jour);
    m_ui->formLayout->removeWidget(m_ui->etiquette_theme);
    m_ui->formLayout->removeWidget(m_ui->liste_deroulante_theme);
    auto *form = new QFormLayout; form->setVerticalSpacing(28); form->setHorizontalSpacing(24);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form->addRow(m_ui->etiquette_jour, jour);
    form->addRow(m_ui->etiquette_theme, m_ui->liste_deroulante_theme);
    pageLayout->addStretch(1); pageLayout->addWidget(entete); pageLayout->addWidget(description);
    pageLayout->addWidget(m_resume); pageLayout->addLayout(form); pageLayout->addStretch(1);
    defilement->setWidget(page); contenu->addWidget(defilement,1);
    m_etapes->addWidget(choix); m_etapes->addWidget(reglages);
    m_ui->verticalLayout->insertWidget(2, m_etapes, 1);
    m_animation_active = new QCheckBox(tr("Réduire les mouvements"), this);
    m_animation_active->setObjectName(QStringLiteral("animationAccueil"));
    m_animation_active->setToolTip(tr("Désactive les apparitions et transitions animées."));
    m_ui->verticalLayout->insertWidget(3, m_animation_active);
    auto *navigation = new QHBoxLayout;
    m_retour = new QPushButton(tr("Retour"), this); m_retour->setObjectName(QStringLiteral("retourAccueil"));
    m_suivant = new QPushButton(tr("Continuer"), this); m_suivant->setObjectName(QStringLiteral("continuerAccueil"));
    m_retour->hide(); m_suivant->setEnabled(false);
    navigation->addWidget(m_retour); navigation->addStretch(1); navigation->addWidget(m_suivant);
    m_ui->verticalLayout->insertLayout(4, navigation);
    connect(m_choix, &ListeProfilsAnimee::currentRowChanged, this, &DialogueAccueil::choisir);
    // Le survol ne change jamais le choix : clic ou clavier seulement.
    connect(m_choix, &ListeProfilsAnimee::activated, this, [this]() {
        if (m_etapes->currentIndex() == 0) aller_reglages();
    });
    connect(m_suivant, &QPushButton::clicked, this, [this]() {
        if (m_etapes->currentIndex() == 0) { aller_reglages(); return; }
        if (m_choix->currentRow() == 4) done(Creer);
        else if (m_choix->currentRow() >= 0) done(Exemple);
    });
    connect(m_retour, &QPushButton::clicked, this, &DialogueAccueil::revenir_choix);
    connect(m_animation_active, &QCheckBox::toggled, this, [this](bool reduire) {
        if (reduire) { m_animation->stop(); m_opacite->setOpacity(1.0); }
        m_choix->definir_reduction(reduire);
    });
}

void DialogueAccueil::choisir(int index)
{
    if (index < 0 || index > 4) { m_suivant->setEnabled(false); return; }
    const QStringList details = QStringList()
        << tr("Gestion équilibrée\n\nRevenus : 250 000 FCFA/période. Dépenses : 235 000 FCFA/période. "
              "Trois périodes pour découvrir l'application. Le jeu inclut aussi un objectif d'épargne et des échéances futures.")
        << tr("Dépenses élevées\n\nRevenus : 180 000 FCFA/période. Dépenses : 265 000 FCFA/période. "
              "Identifiez un budget sous pression. Le jeu inclut aussi un objectif peu alimenté et des échéances futures.")
        << tr("Épargne régulière\n\nRevenus : 400 000 FCFA/période. Dépenses : 210 000 FCFA/période. "
              "Découvrez une marge positive et un objectif à progression régulière, avec des échéances futures.")
        << tr("Épargne intensive\n\nRevenus : 400 000 FCFA/période. Dépenses : 80 000 FCFA/période. "
              "Découvrez une marge très élevée et un objectif prioritaire, avec des échéances futures.")
        << tr("Créer mon propre profil\n\nCréez votre premier compte. Aucun jeu d'exemple ne sera ajouté.");
    if (index < 4) { QSignalBlocker bloque(m_ui->liste_deroulante_profil); m_ui->liste_deroulante_profil->setCurrentIndex(index); }
    m_resume->setText(details[index]);
    m_suivant->setEnabled(true);
}
void DialogueAccueil::aller_reglages()
{
    if (m_choix->currentRow() < 0) return;
    m_etapes->setCurrentIndex(1); m_retour->show(); m_suivant->setText(tr("Confirmer"));
    if (!m_animation_active->isChecked()) { m_animation->stop(); m_animation->setStartValue(0.72); m_animation->setEndValue(1.0); m_animation->start(); }
    if (auto *jour=findChild<QComboBox *>(QStringLiteral("choixJourBudgetAccueil"))) jour->setFocus();
}
void DialogueAccueil::revenir_choix()
{
    m_etapes->setCurrentIndex(0); m_retour->hide(); m_suivant->setText(tr("Continuer")); m_choix->setFocus();
}
void DialogueAccueil::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    if (!m_premiere_apparition || m_animation_active->isChecked()) return;
    m_premiere_apparition=false;
    m_choix->demarrer_apparition();
}

void DialogueAccueil::resizeEvent(QResizeEvent *event)
{
    QDialog::resizeEvent(event);
    if (m_liste_et_detail) m_liste_et_detail->setDirection(event->size().width() < 500 ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
}
void DialogueAccueil::appliquer_theme()
{
    m_choix->appliquer_theme();
    m_detail->setStyleSheet(QStringLiteral("background:%1; color:%2; border:1px solid %3; border-radius:8px;")
        .arg(Theme::fondSurface(), Theme::textePrincipal(), Theme::bordureInteraction()));
}
int DialogueAccueil::jour() const { return m_ui->compteur_jour->value(); }
ServiceParametres::PreferenceTheme DialogueAccueil::preference() const
{
    switch (m_ui->liste_deroulante_theme->currentIndex()) {
    case 1: return ServiceParametres::PreferenceTheme::Sombre;
    case 2: return ServiceParametres::PreferenceTheme::Systeme;
    default: return ServiceParametres::PreferenceTheme::Clair;
    }
}
PlanDemo::Profil DialogueAccueil::profil() const
{
    switch (m_ui->liste_deroulante_profil->currentIndex()) {
    case 1: return PlanDemo::Profil::Depensier;
    case 2: return PlanDemo::Profil::Epargnant;
    case 3: return PlanDemo::Profil::EpargneIntensive;
    default: return PlanDemo::Profil::Equilibre;
    }
}
