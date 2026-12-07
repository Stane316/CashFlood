# -*- coding: utf-8 -*-
"""Rendu du rapport final en DOCX (python-docx) et PDF (reportlab).

Une seule source de contenu (une liste de blocs) alimente les deux formats : le rapport ne peut
pas diverger entre le Word et le PDF, puisqu'il n'existe qu'une fois.

Blocs reconnus
--------------
("couverture", dict) · ("sommaire",) · ("h1"|"h2"|"h3", texte) · ("p", texte)
("lead", texte) · ("puces", [..]) · ("num", [..]) · ("citation", texte)
("table", dict(cols, rows, entete, note, largeurs, petit)) · ("image", dict(chemin, largeur_cm, legende))
("encadre", dict(titre, lignes)) · ("code", texte) · ("saut",) · ("chiffres", [(valeur, libelle), ...])

Dans les textes : **gras**, *italique*, et `code`.
"""
import os
import re

ENCRE = "#1F3A5F"
ACCENT = "#C7551F"
GRIS = "#8A94A6"
GRIS_CLAIR = "#F2F0EC"


# --------------------------------------------------------------------------- utilitaires

def _morceaux(texte):
    """Découpe un texte en (segment, gras, italique, code)."""
    motif = re.compile(r"(\*\*.+?\*\*|\*.+?\*|`.+?`)")
    sortie = []
    for partie in motif.split(texte):
        if not partie:
            continue
        if partie.startswith("**") and partie.endswith("**"):
            sortie.append((partie[2:-2], True, False, False))
        elif partie.startswith("`") and partie.endswith("`"):
            sortie.append((partie[1:-1], False, False, True))
        elif partie.startswith("*") and partie.endswith("*"):
            sortie.append((partie[1:-1], False, True, False))
        else:
            sortie.append((partie, False, False, False))
    return sortie


def _titres(blocs):
    """Liste des (niveau, texte) pour le sommaire."""
    return [(n, b[1]) for b in blocs for n in (b[0],) if n in ("h1", "h2")]


# --------------------------------------------------------------------------- PDF

def vers_pdf(blocs, chemin, figures=None, titre_courant="Rapport final — Ca$hfl00d"):
    from reportlab.lib.pagesizes import A4
    from reportlab.lib.units import cm
    from reportlab.lib import colors
    from reportlab.lib.styles import ParagraphStyle
    from reportlab.lib.enums import TA_JUSTIFY, TA_CENTER, TA_LEFT
    from reportlab.platypus import (BaseDocTemplate, PageTemplate, Frame, Paragraph, Spacer,
                                    Table, TableStyle, Image, PageBreak, KeepTogether,
                                    NextPageTemplate)
    from reportlab.platypus.tableofcontents import TableOfContents

    encre = colors.HexColor(ENCRE)
    accent = colors.HexColor(ACCENT)
    gris = colors.HexColor(GRIS)
    fond = colors.HexColor(GRIS_CLAIR)

    st = {
        "corps": ParagraphStyle("corps", fontName="Helvetica", fontSize=10, leading=14.6,
                                alignment=TA_JUSTIFY, textColor=colors.HexColor("#1A1A1A"),
                                spaceAfter=6),
        "lead": ParagraphStyle("lead", fontName="Helvetica", fontSize=11.2, leading=16,
                               alignment=TA_JUSTIFY, textColor=encre, spaceAfter=10),
        "h1": ParagraphStyle("h1", fontName="Helvetica-Bold", fontSize=17, leading=21,
                             textColor=encre, spaceBefore=6, spaceAfter=10),
        "h2": ParagraphStyle("h2", fontName="Helvetica-Bold", fontSize=12.4, leading=16,
                             textColor=encre, spaceBefore=14, spaceAfter=6),
        "h3": ParagraphStyle("h3", fontName="Helvetica-BoldOblique", fontSize=10.6, leading=14,
                             textColor=accent, spaceBefore=10, spaceAfter=4),
        "legende": ParagraphStyle("legende", fontName="Helvetica-Oblique", fontSize=8.4, leading=11,
                                  textColor=gris, alignment=TA_CENTER, spaceBefore=4, spaceAfter=12),
        "cellule": ParagraphStyle("cellule", fontName="Helvetica", fontSize=8.1, leading=11),
        "entete": ParagraphStyle("entete", fontName="Helvetica-Bold", fontSize=8.1, leading=11,
                                 textColor=colors.white),
        "citation": ParagraphStyle("citation", fontName="Helvetica-Oblique", fontSize=9.6, leading=14,
                                   textColor=encre, alignment=TA_JUSTIFY),
        "code": ParagraphStyle("code", fontName="Courier", fontSize=8, leading=10.6,
                               textColor=colors.HexColor("#243447")),
        "somt": ParagraphStyle("somt", fontName="Helvetica-Bold", fontSize=17, leading=21,
                               textColor=encre, spaceBefore=6, spaceAfter=10),
        "couvtitre": ParagraphStyle("couvtitre", fontName="Helvetica-Bold", fontSize=34, leading=38,
                                    textColor=encre),
        "couvssous": ParagraphStyle("couvssous", fontName="Helvetica", fontSize=15, leading=20,
                                   textColor=accent),
        "couvinfo": ParagraphStyle("couvinfo", fontName="Helvetica", fontSize=9.6, leading=15,
                                   textColor=colors.HexColor("#33415C")),
        "chiffre": ParagraphStyle("chiffre", fontName="Helvetica-Bold", fontSize=20, leading=23,
                                  textColor=encre, alignment=TA_CENTER),
        "chiffrelib": ParagraphStyle("chiffrelib", fontName="Helvetica", fontSize=7.8, leading=10,
                                     textColor=gris, alignment=TA_CENTER),
    }

    def p(texte, style="corps"):
        return Paragraph(_enrichir(texte), st[style])

    def _enrichir(texte):
        sortie = []
        for seg, gras, ital, code in _morceaux(texte):
            seg = (seg.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;"))
            if gras:
                seg = "<b>%s</b>" % seg
            if ital:
                seg = "<i>%s</i>" % seg
            if code:
                seg = '<font face="Courier" size="7.8">%s</font>' % seg
            sortie.append(seg)
        return "".join(sortie)

    class Doc(BaseDocTemplate):
        def __init__(self, nom, **kw):
            BaseDocTemplate.__init__(self, nom, pagesize=A4,
                                     leftMargin=2.1 * cm, rightMargin=2.1 * cm,
                                     topMargin=2.0 * cm, bottomMargin=1.9 * cm, **kw)
            cadre = Frame(self.leftMargin, self.bottomMargin, self.width, self.height, id="corps")
            couv = Frame(self.leftMargin, self.bottomMargin, self.width, self.height, id="couv")
            self.addPageTemplates([
                PageTemplate(id="couverture", frames=[couv]),
                PageTemplate(id="normal", frames=[cadre], onPage=self._pied),
            ])

        def _pied(self, canv, doc):
            canv.saveState()
            canv.setStrokeColor(gris)
            canv.setLineWidth(0.6)
            canv.line(2.1 * cm, 1.55 * cm, A4[0] - 2.1 * cm, 1.55 * cm)
            canv.setFont("Helvetica", 7.4)
            canv.setFillColor(gris)
            canv.drawString(2.1 * cm, 1.15 * cm, "Ca$hfl00d — Groupe 16 — IFRI/UAC — rapport final")
            canv.drawRightString(A4[0] - 2.1 * cm, 1.15 * cm, "%d" % doc.page)
            canv.restoreState()

        def afterFlowable(self, flot):
            if isinstance(flot, Paragraph) and flot.style.name in ("h1", "h2"):
                niveau = 0 if flot.style.name == "h1" else 1
                self.notify("TOCEntry", (niveau, flot.getPlainText(), self.page))

    histoire = []
    for bloc in blocs:
        genre = bloc[0]
        if genre == "couverture":
            d = bloc[1]
            histoire.append(NextPageTemplate("couverture"))
            histoire.append(Spacer(1, 3.2 * cm))
            histoire.append(Paragraph(d["titre"], st["couvtitre"]))
            histoire.append(Spacer(1, 0.3 * cm))
            histoire.append(Paragraph(d["sous_titre"], st["couvssous"]))
            histoire.append(Spacer(1, 1.0 * cm))
            barre = Table([[""]], colWidths=[6 * cm], rowHeights=[0.12 * cm])
            barre.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), accent)]))
            histoire.append(barre)
            histoire.append(Spacer(1, 1.2 * cm))
            if d.get("chapeau"):
                histoire.append(Paragraph(_enrichir(d["chapeau"]), st["lead"]))
                histoire.append(Spacer(1, 1.4 * cm))
            lignes = [[Paragraph("<b>%s</b>" % k, st["couvinfo"]), Paragraph(v, st["couvinfo"])]
                      for k, v in d.get("meta", [])]
            if lignes:
                t = Table(lignes, colWidths=[4.2 * cm, 11.5 * cm])
                t.setStyle(TableStyle([("VALIGN", (0, 0), (-1, -1), "TOP"),
                                       ("LINEBELOW", (0, 0), (-1, -2), 0.4, colors.HexColor("#DDDDDD")),
                                       ("TOPPADDING", (0, 0), (-1, -1), 4),
                                       ("BOTTOMPADDING", (0, 0), (-1, -1), 4)]))
                histoire.append(t)
            histoire.append(NextPageTemplate("normal"))
            histoire.append(PageBreak())
        elif genre == "sommaire":
            histoire.append(Paragraph("Sommaire", st["somt"]))
            toc = TableOfContents()
            toc.levelStyles = [
                ParagraphStyle("toc1", fontName="Helvetica-Bold", fontSize=9.6, leading=15,
                               textColor=encre, leftIndent=0, firstLineIndent=0),
                ParagraphStyle("toc2", fontName="Helvetica", fontSize=9, leading=13,
                               textColor=colors.HexColor("#33415C"), leftIndent=14),
            ]
            toc.dotsMinLevel = 0
            histoire.append(toc)
            histoire.append(PageBreak())
        elif genre == "h1":
            histoire.append(Paragraph(_enrichir(bloc[1]), st["h1"]))
        elif genre == "h2":
            histoire.append(Paragraph(_enrichir(bloc[1]), st["h2"]))
        elif genre == "h3":
            histoire.append(Paragraph(_enrichir(bloc[1]), st["h3"]))
        elif genre == "p":
            histoire.append(p(bloc[1]))
        elif genre == "lead":
            histoire.append(p(bloc[1], "lead"))
        elif genre == "citation":
            t = Table([[p(bloc[1], "citation")]], colWidths=[15.8 * cm])
            t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), fond),
                                   ("LINEBEFORE", (0, 0), (0, -1), 2.6, accent),
                                   ("LEFTPADDING", (0, 0), (-1, -1), 10),
                                   ("RIGHTPADDING", (0, 0), (-1, -1), 10),
                                   ("TOPPADDING", (0, 0), (-1, -1), 8),
                                   ("BOTTOMPADDING", (0, 0), (-1, -1), 8)]))
            histoire.append(Spacer(1, 3))
            histoire.append(t)
            histoire.append(Spacer(1, 10))
        elif genre in ("puces", "num"):
            style = ParagraphStyle("puce", parent=st["corps"], leftIndent=14, bulletIndent=2,
                                   spaceAfter=3)
            for i, item in enumerate(bloc[1], 1):
                puce = "•" if genre == "puces" else "%d." % i
                histoire.append(Paragraph(_enrichir(item), style, bulletText=puce))
            histoire.append(Spacer(1, 5))
        elif genre == "table":
            d = bloc[1]
            petit = d.get("petit", False)
            corps = ParagraphStyle("cellp", parent=st["cellule"],
                                   fontSize=7.4 if petit else 8.1, leading=9.8 if petit else 11)
            entete = ParagraphStyle("entp", parent=st["entete"],
                                    fontSize=7.4 if petit else 8.1, leading=9.8 if petit else 11)
            donnees = []
            if d.get("cols"):
                donnees.append([Paragraph(_enrichir(c), entete) for c in d["cols"]])
            for ligne in d["rows"]:
                cellules = []
                for c in ligne:
                    texte = str(c)
                    if texte in ("PASS", "FAIL"):
                        style_verdict = ParagraphStyle(
                            "verdict", parent=corps, fontName="Helvetica-Bold",
                            textColor=colors.HexColor("#2E7D5B") if texte == "PASS"
                            else colors.HexColor("#B3261E"))
                        cellules.append(Paragraph(texte, style_verdict))
                    else:
                        cellules.append(Paragraph(_enrichir(texte), corps))
                donnees.append(cellules)
            largeurs = d.get("largeurs")
            if largeurs:
                total = sum(largeurs)
                largeurs = [15.8 * cm * x / total for x in largeurs]
            t = Table(donnees, colWidths=largeurs, repeatRows=1 if d.get("cols") else 0)
            style = [("VALIGN", (0, 0), (-1, -1), "TOP"),
                     ("GRID", (0, 0), (-1, -1), 0.3, colors.HexColor("#C9CED6")),
                     ("LEFTPADDING", (0, 0), (-1, -1), 4),
                     ("RIGHTPADDING", (0, 0), (-1, -1), 4),
                     ("TOPPADDING", (0, 0), (-1, -1), 3.5),
                     ("BOTTOMPADDING", (0, 0), (-1, -1), 3.5)]
            if d.get("cols"):
                style.append(("BACKGROUND", (0, 0), (-1, 0), encre))
            for i in range(1 if d.get("cols") else 0, len(donnees)):
                if (i % 2 == 0):
                    style.append(("BACKGROUND", (0, i), (-1, i), colors.HexColor("#F7F6F3")))
            t.setStyle(TableStyle(style))
            bloc_final = [t]
            if d.get("entete"):
                bloc_final.insert(0, Paragraph("<b>%s</b>" % _enrichir(d["entete"]),
                                               ParagraphStyle("cap", parent=st["legende"],
                                                              alignment=TA_LEFT, spaceBefore=0)))
                bloc_final.insert(1, Spacer(1, 3))
            if d.get("note"):
                bloc_final.append(Paragraph(_enrichir(d["note"]), st["legende"]))
            histoire.append(Spacer(1, 4))
            histoire.append(KeepTogether(bloc_final) if len(d["rows"]) < 12 else bloc_final[0])
            if len(d["rows"]) >= 12:
                for reste in bloc_final[1:]:
                    histoire.append(reste)
            histoire.append(Spacer(1, 9))
        elif genre == "image":
            d = bloc[1]
            largeur = d.get("largeur_cm", 15.0) * cm
            from PIL import Image as PILImage
            with PILImage.open(d["chemin"]) as im:
                ratio = im.size[1] / float(im.size[0])
            img = Image(d["chemin"], width=largeur, height=largeur * ratio)
            groupe = [img]
            if d.get("legende"):
                groupe.append(Paragraph(_enrichir(d["legende"]), st["legende"]))
            histoire.append(Spacer(1, 6))
            histoire.append(KeepTogether(groupe))
            histoire.append(Spacer(1, 8))
        elif genre == "encadre":
            d = bloc[1]
            contenu = [Paragraph("<b>%s</b>" % _enrichir(d["titre"]),
                                 ParagraphStyle("et", parent=st["corps"], textColor=encre,
                                                fontSize=9.6, spaceAfter=3))]
            for ligne in d["lignes"]:
                contenu.append(Paragraph(_enrichir(ligne), st["corps"]))
            t = Table([[contenu]], colWidths=[15.8 * cm])
            t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), colors.HexColor("#FBF7F1")),
                                   ("BOX", (0, 0), (-1, -1), 0.8, accent),
                                   ("LEFTPADDING", (0, 0), (-1, -1), 9),
                                   ("RIGHTPADDING", (0, 0), (-1, -1), 9),
                                   ("TOPPADDING", (0, 0), (-1, -1), 8),
                                   ("BOTTOMPADDING", (0, 0), (-1, -1), 8)]))
            histoire.append(Spacer(1, 4))
            histoire.append(t)
            histoire.append(Spacer(1, 10))
        elif genre == "code":
            texte = bloc[1].replace(" ", "&nbsp;").replace("\n", "<br/>")
            t = Table([[Paragraph(texte, st["code"])]], colWidths=[15.8 * cm])
            t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), colors.HexColor("#F4F5F7")),
                                   ("BOX", (0, 0), (-1, -1), 0.5, colors.HexColor("#C9CED6")),
                                   ("LEFTPADDING", (0, 0), (-1, -1), 8),
                                   ("TOPPADDING", (0, 0), (-1, -1), 6),
                                   ("BOTTOMPADDING", (0, 0), (-1, -1), 6)]))
            histoire.append(Spacer(1, 3))
            histoire.append(t)
            histoire.append(Spacer(1, 9))
        elif genre == "chiffres":
            cases = [[Paragraph(v, st["chiffre"]) for v, _ in bloc[1]],
                     [Paragraph(lib, st["chiffrelib"]) for _, lib in bloc[1]]]
            n = len(bloc[1])
            t = Table(cases, colWidths=[15.8 * cm / n] * n)
            t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), fond),
                                   ("TOPPADDING", (0, 0), (-1, 0), 10),
                                   ("BOTTOMPADDING", (0, 1), (-1, 1), 10),
                                   ("LINEAFTER", (0, 0), (-2, -1), 0.5, colors.white)]))
            histoire.append(Spacer(1, 4))
            histoire.append(t)
            histoire.append(Spacer(1, 12))
        elif genre == "saut":
            histoire.append(PageBreak())

    doc = Doc(chemin)
    doc.multiBuild(histoire)
    return chemin


# --------------------------------------------------------------------------- DOCX

def vers_docx(blocs, chemin, figures=None):
    from docx import Document
    from docx.shared import Pt, Cm, RGBColor
    from docx.enum.text import WD_ALIGN_PARAGRAPH, WD_BREAK
    from docx.enum.table import WD_TABLE_ALIGNMENT
    from docx.enum.section import WD_SECTION
    from docx.oxml.ns import qn
    from docx.oxml import OxmlElement
    from PIL import Image as PILImage

    encre = RGBColor(0x1F, 0x3A, 0x5F)
    accent = RGBColor(0xC7, 0x55, 0x1F)
    gris = RGBColor(0x8A, 0x94, 0xA6)

    doc = Document()
    section = doc.sections[0]
    section.page_width, section.page_height = Cm(21), Cm(29.7)
    for cote in ("left_margin", "right_margin"):
        setattr(section, cote, Cm(2.1))
    section.top_margin, section.bottom_margin = Cm(2.0), Cm(1.9)

    normal = doc.styles["Normal"]
    normal.font.name = "Calibri"
    normal.font.size = Pt(10.5)
    normal.paragraph_format.space_after = Pt(5)
    normal.paragraph_format.line_spacing = 1.12
    normal._element.rPr.rFonts.set(qn("w:eastAsia"), "Calibri")

    def ombre(cellule, couleur):
        tcPr = cellule._tc.get_or_add_tcPr()
        shd = OxmlElement("w:shd")
        shd.set(qn("w:val"), "clear")
        shd.set(qn("w:color"), "auto")
        shd.set(qn("w:fill"), couleur)
        tcPr.append(shd)

    def bordures(table, couleur="C9CED6", taille=4):
        tbl = table._tbl
        tblPr = tbl.tblPr
        borders = OxmlElement("w:tblBorders")
        for cote in ("top", "left", "bottom", "right", "insideH", "insideV"):
            el = OxmlElement("w:" + cote)
            el.set(qn("w:val"), "single")
            el.set(qn("w:sz"), str(taille))
            el.set(qn("w:color"), couleur)
            borders.append(el)
        tblPr.append(borders)

    def rich(paragraphe, texte, taille=None, couleur=None):
        for seg, gras, ital, code in _morceaux(texte):
            r = paragraphe.add_run(seg)
            r.bold = gras or None
            r.italic = ital or None
            if code:
                r.font.name = "Consolas"
                r.font.size = Pt((taille or 10.5) - 1)
            if taille:
                r.font.size = Pt(taille)
            if couleur:
                r.font.color.rgb = couleur
        return paragraphe

    def pied_de_page():
        pied = section.footer
        para = pied.paragraphs[0]
        para.alignment = WD_ALIGN_PARAGRAPH.LEFT
        r = para.add_run("Ca$hfl00d — Groupe 16 — IFRI/UAC — rapport final          ")
        r.font.size = Pt(7.5)
        r.font.color.rgb = gris
        fld = OxmlElement("w:fldSimple")
        fld.set(qn("w:instr"), "PAGE")
        para._p.append(fld)

    for bloc in blocs:
        genre = bloc[0]
        if genre == "couverture":
            d = bloc[1]
            for _ in range(3):
                doc.add_paragraph()
            para = doc.add_paragraph()
            r = para.add_run(d["titre"])
            r.font.size = Pt(40)
            r.bold = True
            r.font.color.rgb = encre
            para = doc.add_paragraph()
            r = para.add_run(d["sous_titre"])
            r.font.size = Pt(16)
            r.font.color.rgb = accent
            table = doc.add_table(rows=1, cols=1)
            table.autofit = False
            cellule = table.cell(0, 0)
            cellule.width = Cm(6)
            ombre(cellule, "C7551F")
            cellule.paragraphs[0].add_run("").font.size = Pt(4)
            doc.add_paragraph()
            if d.get("chapeau"):
                para = doc.add_paragraph()
                rich(para, d["chapeau"], taille=11.5, couleur=encre)
                para.paragraph_format.space_after = Pt(16)
            for k, v in d.get("meta", []):
                para = doc.add_paragraph()
                r = para.add_run(k + " : ")
                r.bold = True
                r.font.size = Pt(9.5)
                r.font.color.rgb = encre
                r2 = para.add_run(v)
                r2.font.size = Pt(9.5)
            doc.add_page_break()
            pied_de_page()
        elif genre == "sommaire":
            para = doc.add_paragraph()
            r = para.add_run("Sommaire")
            r.bold = True
            r.font.size = Pt(17)
            r.font.color.rgb = encre
            for niveau, texte in _titres(blocs):
                para = doc.add_paragraph()
                para.paragraph_format.left_indent = Cm(0 if niveau == "h1" else 0.6)
                para.paragraph_format.space_after = Pt(2 if niveau == "h2" else 6)
                rich(para, texte, taille=10.5 if niveau == "h1" else 9.5,
                     couleur=encre if niveau == "h1" else None)
            para = doc.add_paragraph()
            r = para.add_run("Les numéros de page figurent dans la version PDF du rapport.")
            r.italic = True
            r.font.size = Pt(8)
            r.font.color.rgb = gris
            doc.add_page_break()
        elif genre in ("h1", "h2", "h3"):
            taille = {"h1": 17, "h2": 13, "h3": 11}[genre]
            para = doc.add_paragraph()
            para.paragraph_format.space_before = Pt({"h1": 4, "h2": 14, "h3": 10}[genre])
            para.paragraph_format.space_after = Pt({"h1": 10, "h2": 6, "h3": 4}[genre])
            para.paragraph_format.keep_with_next = True
            r = para.add_run(bloc[1])
            r.bold = True
            r.font.size = Pt(taille)
            r.font.color.rgb = encre if genre != "h3" else accent
            if genre == "h3":
                r.italic = True
        elif genre in ("p", "lead"):
            para = doc.add_paragraph()
            para.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
            rich(para, bloc[1], taille=11.5 if genre == "lead" else None,
                 couleur=encre if genre == "lead" else None)
        elif genre == "citation":
            table = doc.add_table(rows=1, cols=1)
            cellule = table.cell(0, 0)
            ombre(cellule, "F4F1EC")
            para = cellule.paragraphs[0]
            rich(para, bloc[1], taille=10.5)
            for r in para.runs:
                r.italic = True
                r.font.color.rgb = encre
            doc.add_paragraph()
        elif genre in ("puces", "num"):
            for item in bloc[1]:
                para = doc.add_paragraph(style="List Bullet" if genre == "puces" else "List Number")
                para.paragraph_format.space_after = Pt(3)
                rich(para, item)
        elif genre == "table":
            d = bloc[1]
            if d.get("entete"):
                para = doc.add_paragraph()
                rich(para, d["entete"], taille=8.6, couleur=accent)
                para.paragraph_format.space_after = Pt(3)
                for r in para.runs:
                    r.bold = True
            nb_cols = len(d.get("cols") or d["rows"][0])
            table = doc.add_table(rows=0, cols=nb_cols)
            table.alignment = WD_TABLE_ALIGNMENT.CENTER
            bordures(table)
            largeurs = d.get("largeurs")
            if d.get("cols"):
                ligne = table.add_row().cells
                for i, c in enumerate(d["cols"]):
                    ombre(ligne[i], "1F3A5F")
                    para = ligne[i].paragraphs[0]
                    para.paragraph_format.space_after = Pt(0)
                    r = para.add_run(c)
                    r.bold = True
                    r.font.size = Pt(7.6 if d.get("petit") else 8.4)
                    r.font.color.rgb = RGBColor(0xFF, 0xFF, 0xFF)
            for j, ligne_valeurs in enumerate(d["rows"]):
                ligne = table.add_row().cells
                for i, valeur in enumerate(ligne_valeurs):
                    if j % 2 == 1:
                        ombre(ligne[i], "F7F6F3")
                    para = ligne[i].paragraphs[0]
                    para.paragraph_format.space_after = Pt(0)
                    texte = str(valeur)
                    if texte in ("PASS", "FAIL"):
                        r = para.add_run(texte)
                        r.bold = True
                        r.font.size = Pt(7.6 if d.get("petit") else 8.4)
                        r.font.color.rgb = (RGBColor(0x2E, 0x7D, 0x5B) if texte == "PASS"
                                            else RGBColor(0xB3, 0x26, 0x1E))
                    else:
                        rich(para, texte, taille=7.6 if d.get("petit") else 8.4)
            if largeurs:
                total = sum(largeurs)
                for ligne in table.rows:
                    for i, cellule in enumerate(ligne.cells):
                        cellule.width = Cm(16.8 * largeurs[i] / total)
            if d.get("note"):
                para = doc.add_paragraph()
                rich(para, d["note"], taille=8, couleur=gris)
                for r in para.runs:
                    r.italic = True
            else:
                doc.add_paragraph()
        elif genre == "image":
            d = bloc[1]
            para = doc.add_paragraph()
            para.alignment = WD_ALIGN_PARAGRAPH.CENTER
            para.add_run().add_picture(d["chemin"], width=Cm(d.get("largeur_cm", 15.5)))
            if d.get("legende"):
                para = doc.add_paragraph()
                para.alignment = WD_ALIGN_PARAGRAPH.CENTER
                rich(para, d["legende"], taille=8, couleur=gris)
                for r in para.runs:
                    r.italic = True
        elif genre == "encadre":
            d = bloc[1]
            table = doc.add_table(rows=1, cols=1)
            bordures(table, "C7551F", 8)
            cellule = table.cell(0, 0)
            ombre(cellule, "FBF7F1")
            para = cellule.paragraphs[0]
            r = para.add_run(d["titre"])
            r.bold = True
            r.font.color.rgb = encre
            for ligne in d["lignes"]:
                para = cellule.add_paragraph()
                rich(para, ligne)
            doc.add_paragraph()
        elif genre == "code":
            table = doc.add_table(rows=1, cols=1)
            bordures(table, "C9CED6", 4)
            cellule = table.cell(0, 0)
            ombre(cellule, "F4F5F7")
            for i, ligne in enumerate(bloc[1].split("\n")):
                para = cellule.paragraphs[0] if i == 0 else cellule.add_paragraph()
                para.paragraph_format.space_after = Pt(0)
                r = para.add_run(ligne)
                r.font.name = "Consolas"
                r.font.size = Pt(8)
            doc.add_paragraph()
        elif genre == "chiffres":
            table = doc.add_table(rows=2, cols=len(bloc[1]))
            table.alignment = WD_TABLE_ALIGNMENT.CENTER
            for i, (valeur, libelle) in enumerate(bloc[1]):
                ombre(table.cell(0, i), "F4F1EC")
                ombre(table.cell(1, i), "F4F1EC")
                para = table.cell(0, i).paragraphs[0]
                para.alignment = WD_ALIGN_PARAGRAPH.CENTER
                r = para.add_run(valeur)
                r.bold = True
                r.font.size = Pt(19)
                r.font.color.rgb = encre
                para = table.cell(1, i).paragraphs[0]
                para.alignment = WD_ALIGN_PARAGRAPH.CENTER
                r = para.add_run(libelle)
                r.font.size = Pt(8)
                r.font.color.rgb = gris
            doc.add_paragraph()
        elif genre == "saut":
            doc.add_page_break()

    doc.save(chemin)
    return chemin
