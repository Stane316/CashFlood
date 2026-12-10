#include "generateur_pdf.h"

#include <QBuffer>
#include <QDate>
#include <QFileInfo>
#include <QPageLayout>
#include <QPageSize>
#include <QRegularExpression>
#include <QLocale>
#include <QMarginsF>
#include <QPainter>
#include <QSaveFile>
#include <QTextDocument>
#include <QUrl>
#ifdef CASHFLOOD_AVEC_PRINTSUPPORT
#include <QPdfWriter>
#endif
#include "core/formatage_montant.h"

namespace {
QString echapper(const QString &texte) { return texte.toHtmlEscaped(); }
QString couleur_sure(const QString &couleur)
{
    static const QRegularExpression re(QStringLiteral("^#[0-9A-Fa-f]{6}$"));
    return re.match(couleur).hasMatch() ? couleur : QStringLiteral("#4385F5");
}
QString date_lisible(const QDate &date)
{
    return QLocale(QLocale::French).toString(date, QStringLiteral("d MMMM yyyy"));
}
QString variation(const QString &texte)
{
    return texte.isEmpty() ? QStringLiteral("<span class='muted'>Pas de comparaison disponible</span>")
                           : echapper(texte);
}
QByteArray image_png(const QImage &image)
{
    if (image.isNull()) return QByteArray();
    // QTextDocument (Qt 5.12 included) ne respecte pas toujours width:100% sur une image
    // intégrée et peut conserver sa largeur native, ce qui ferait déborder la page A4.
    // Limiter les dimensions intrinsèques avant l'encodage garantit un rendu dans la page.
    const QImage image_rapport = image.scaled(QSize(700, 190), Qt::KeepAspectRatio,
                                               Qt::SmoothTransformation);
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    image_rapport.save(&buffer, "PNG");
    return bytes;
}
QString html_document(const DonneesRapport &d, const QByteArray &png, bool avec_image)
{
    const qint64 total_depenses = d.courant.depenses;
    QString html = QStringLiteral(
        "<!doctype html><html><head><meta charset='utf-8'><style>"
        "@page{size:A4 portrait;margin:10mm}body{font-family:Arial,sans-serif;color:#182230;font-size:9pt;margin:0}"
        "h1{font-size:17pt;margin:0 0 2px}h2{font-size:10pt;margin:9px 0 4px;color:#31527a}"
        ".muted{color:#64748b;font-size:8pt}.header{border-bottom:2px solid #2563eb;padding-bottom:5px}"
        ".kpis{width:100%;border-collapse:separate;border-spacing:4px;margin:5px 0}"
        ".kpis td{width:25%;background:#f1f5f9;padding:6px;border-radius:5px;vertical-align:top}"
        ".value{font-size:12pt;font-weight:bold}.label{font-size:8pt;color:#475569}"
        "table.data{width:100%;border-collapse:collapse;font-size:8pt}table.data th{background:#eaf0f8;text-align:left}"
        "table.data td,table.data th{padding:3px 5px;border-bottom:1px solid #dbe3ed}"
        ".right{text-align:right}.footer{border-top:1px solid #cbd5e1;margin-top:7px;padding-top:4px;font-size:7pt;color:#64748b}"
        "img.graph{display:block;width:100%;height:190px;object-fit:contain;margin:2px auto}"
        "</style></head><body>");
    html += QStringLiteral("<div class='header'><h1>Ca$hfl00d — Rapport mensuel</h1><div>%1 au %2</div>"
                           "<div class='muted'>Généré le %3</div></div>")
        .arg(date_lisible(d.periode.debut()), date_lisible(d.periode.fin()),
             date_lisible(QDate::currentDate()));

    if (d.courant.est_vide()) {
        html += QStringLiteral("<p><b>Aucune transaction sur cette période.</b> Les chiffres ci-dessous ne sont pas présentés comme des résultats.</p>");
    } else {
        html += QStringLiteral("<table class='kpis'><tr>");
        const QStringList labels = QStringList() << "Revenus" << "Dépenses" << "Flux net" << "Budget restant";
        const QStringList values = QStringList()
            << formater_montant(d.courant.revenus) << formater_montant(d.courant.depenses)
            << formater_montant(d.courant.flux_net()) << formater_montant(d.budget_restant);
        const QStringList variations = QStringList() << variation(d.variation_revenus)
            << variation(d.variation_depenses) << variation(d.variation_flux)
            << QStringLiteral("<span class='muted'>Aucune comparaison pour cet indicateur</span>");
        for (int i = 0; i < labels.size(); ++i)
            html += QStringLiteral("<td><div class='label'>%1</div><div class='value'>%2</div><div class='muted'>%3</div></td>")
                .arg(labels[i], echapper(values[i]), variations[i]);
        html += QStringLiteral("</tr></table>");
    }

    html += QStringLiteral("<h2>Dépenses par catégorie</h2>");
    if (d.categories.isEmpty()) {
        html += QStringLiteral("<div class='muted'>Aucune dépense catégorisée sur cette période.</div>");
    } else {
        html += QStringLiteral("<table class='data'><tr><th>Catégorie</th><th class='right'>Montant</th><th class='right'>Part des dépenses</th></tr>");
        for (const CategorieRapport &c : d.categories) {
            const int part = total_depenses > 0
                ? int((100.0 * static_cast<double>(c.montant) / static_cast<double>(total_depenses)) + 0.5)
                : 0;
            html += QStringLiteral("<tr><td><span style='color:%1'>●</span> %2</td><td class='right'>%3</td><td class='right'>%4 %</td></tr>")
                .arg(couleur_sure(c.couleur), echapper(c.nom),
                     echapper(formater_montant(c.montant)), QString::number(part));
        }
        if (d.autres_categories > 0)
            html += QStringLiteral("<tr><td colspan='3' class='muted'>et %1 autre(s) catégorie(s)</td></tr>").arg(d.autres_categories);
        html += QStringLiteral("</table>");
    }

    html += QStringLiteral("<h2>Budgets de la période</h2>");
    if (d.budgets.isEmpty()) {
        html += QStringLiteral("<div class='muted'>Aucun budget défini.</div>");
    } else {
        html += QStringLiteral("<table class='data'><tr><th>Budget</th><th class='right'>Plafond</th><th class='right'>Consommé</th><th class='right'>État</th></tr>");
        for (const BudgetRapport &b : d.budgets) {
            html += QStringLiteral("<tr><td>%1</td><td class='right'>%2</td><td class='right'>%3</td><td class='right'>%4 %</td></tr>")
                .arg(echapper(b.nom), echapper(formater_montant(b.plafond)),
                     echapper(formater_montant(b.consomme)), QString::number(b.pourcentage));
        }
        if (d.autres_budgets > 0)
            html += QStringLiteral("<tr><td colspan='4' class='muted'>%1 autre(s) budget(s) non détaillé(s)</td></tr>").arg(d.autres_budgets);
        html += QStringLiteral("</table>");
    }

    html += QStringLiteral("<h2>Répartition des dépenses</h2>");
    if (avec_image && !png.isEmpty())
        html += QStringLiteral("<img class='graph' src='data:image/png;base64,%1' alt='Graphique des dépenses par catégorie'>").arg(QString::fromLatin1(png.toBase64()));
    else
        html += QStringLiteral("<div class='muted'>Graphique indisponible pour cette génération; les tableaux restent disponibles.</div>");
    html += QStringLiteral("<div class='footer'>Ca$hfl00d · généré le %1 · Page 1 / 1</div></body></html>")
        .arg(date_lisible(QDate::currentDate()));
    return html;
}
}

bool GenerateurPdf::disponible()
{
#ifdef CASHFLOOD_AVEC_PRINTSUPPORT
    return true;
#else
    return false;
#endif
}

QString GenerateurPdf::extension()
{
    return disponible() ? QStringLiteral("pdf") : QStringLiteral("html");
}

QString GenerateurPdf::filtre_fichier()
{
    return disponible() ? QStringLiteral("Document PDF (*.pdf)") : QStringLiteral("Rapport HTML imprimable (*.html)");
}

QString GenerateurPdf::type_sortie()
{
    return disponible() ? QStringLiteral("PDF") : QStringLiteral("HTML imprimable");
}

bool GenerateurPdf::generer(const DonneesRapport &donnees, const QImage &graphique,
                            const QString &chemin, QString *erreur)
{
    if (erreur) erreur->clear();
    if (chemin.trimmed().isEmpty() || !donnees.periode.est_valide()) {
        if (erreur) *erreur = QStringLiteral("Le chemin ou la période du rapport est invalide.");
        return false;
    }
    const QByteArray png = image_png(graphique);
    const QString html = html_document(donnees, png, !graphique.isNull());
#ifdef CASHFLOOD_AVEC_PRINTSUPPORT
    QSaveFile sortie(chemin);
    if (!sortie.open(QIODevice::WriteOnly)) {
        if (erreur) *erreur = sortie.errorString();
        return false;
    }
    {
        QPdfWriter writer(&sortie);
        writer.setResolution(96);
        writer.setPageLayout(QPageLayout(QPageSize(QPageSize::A4), QPageLayout::Portrait,
                                         QMarginsF(9, 9, 9, 9)));
        QTextDocument document;
        document.setHtml(html);
        const QRect page = writer.pageLayout().paintRectPixels(writer.resolution());
        document.setTextWidth(page.width());
        document.adjustSize();
        const QSizeF contenu = document.size();
        if (page.isEmpty() || contenu.width() <= 0.0 || contenu.height() <= 0.0) {
            sortie.cancelWriting();
            if (erreur) *erreur = QStringLiteral("Le contenu du rapport est vide ou la page A4 est invalide.");
            return false;
        }
        const qreal echelle = qMin(1.0, qMin(page.width() / contenu.width(),
                                             page.height() / contenu.height()));
        QPainter peintre(&writer);
        if (!peintre.isActive() || echelle <= 0.0) {
            sortie.cancelWriting();
            if (erreur) *erreur = QStringLiteral("Impossible de composer la page A4 du rapport.");
            return false;
        }
        // Dessiner le document dans le paint-rect et le réduire proportionnellement si
        // nécessaire. QTextDocument::print() ajoute parfois une seconde page sous Qt 5.12
        // pour le pied de page malgré un pageCount() calculé à un; le rendu direct fixe
        // explicitement le PDF à une seule page A4.
        peintre.translate(page.topLeft());
        peintre.scale(echelle, echelle);
        document.drawContents(&peintre, QRectF(QPointF(0, 0), contenu));
        peintre.end();
    }
    if (!sortie.commit()) {
        if (erreur) *erreur = sortie.errorString();
        return false;
    }
    return true;
#else
    QSaveFile sortie(chemin);
    if (!sortie.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (erreur) *erreur = sortie.errorString();
        return false;
    }
    const QByteArray bytes = html.toUtf8();
    if (sortie.write(bytes) != bytes.size() || !sortie.commit()) {
        if (erreur) *erreur = sortie.errorString();
        return false;
    }
    return true;
#endif
}
