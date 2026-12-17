#!/usr/bin/env python3
# Builds the Word task sheet for Lab 5 (2026/27) from ../Lab5_predlog.md.
# The Lab 4 sheet is the template: its header table, styles, headers and footers are
# kept, only the lab number, the topic and the body are replaced.
# Run from anywhere: python3 make_docx.py
import os
import re
import zipfile
from xml.sax.saxutils import escape

HERE = os.path.dirname(os.path.abspath(__file__))
LAB = os.path.join(HERE, "..")
TEMPLATE = os.path.join(LAB, "..", "Lab4", "2026_2027_OS_Lab4_SysCalls_predlog.docx")
SOURCE = os.path.join(LAB, "Lab5_predlog.md")
OUT = os.path.join(LAB, "2026_2027_OS_Lab5_Drivers_predlog.docx")

SANS = '<w:rFonts w:asciiTheme="minorHAnsi" w:hAnsiTheme="minorHAnsi" w:cstheme="minorHAnsi"/>'
MONO = '<w:rFonts w:ascii="Consolas" w:hAnsi="Consolas" w:cs="Consolas"/>'
TABS = '<w:tabs><w:tab w:val="left" w:pos="600"/><w:tab w:val="left" w:pos="5505"/></w:tabs>'


def run(text, bold=False, code=False, small=False):
    props = MONO if code else SANS
    if bold:
        props += "<w:b/><w:bCs/>"
    if code:
        size = "18" if small else "20"
        props += '<w:sz w:val="%s"/><w:szCs w:val="%s"/>' % (size, size)
    props += '<w:lang w:val="mk-MK"/>'
    return '<w:r><w:rPr>%s</w:rPr><w:t xml:space="preserve">%s</w:t></w:r>' % (props, escape(text))


def inline(text):
    """**bold** and `code` inside one line of markdown -> runs."""
    out = []
    for part in re.split(r"(\*\*.+?\*\*|`.+?`)", text):
        if not part:
            continue
        if part.startswith("**"):
            # bold text may itself contain `code`
            for sub in re.split(r"(`.+?`)", part[2:-2]):
                if sub.startswith("`"):
                    out.append(run(sub[1:-1], bold=True, code=True))
                elif sub:
                    out.append(run(sub, bold=True))
        elif part.startswith("`"):
            out.append(run(part[1:-1], code=True))
        else:
            out.append(run(part))
    return "".join(out)


def para(text):
    return ('<w:p><w:pPr>%s<w:jc w:val="both"/><w:rPr>%s<w:lang w:val="mk-MK"/></w:rPr></w:pPr>%s</w:p>'
            % (TABS, SANS, inline(text)))


def code_line(text):
    return ('<w:p><w:pPr><w:spacing w:after="0"/><w:ind w:left="284"/><w:rPr>%s'
            '<w:sz w:val="18"/><w:szCs w:val="18"/></w:rPr></w:pPr>%s</w:p>'
            % (MONO, run(text, code=True, small=True) if text else ""))


def table(rows):
    border = "".join('<w:%s w:val="single" w:sz="4" w:space="0" w:color="auto"/>' % s
                     for s in ("top", "left", "bottom", "right", "insideH", "insideV"))
    widths = [2200, 2600]
    xml = ('<w:tbl><w:tblPr><w:tblW w:w="%d" w:type="dxa"/><w:tblInd w:w="284" w:type="dxa"/>'
           '<w:tblBorders>%s</w:tblBorders></w:tblPr><w:tblGrid>%s</w:tblGrid>'
           % (sum(widths), border, "".join('<w:gridCol w:w="%d"/>' % w for w in widths)))
    for n, cells in enumerate(rows):
        xml += "<w:tr>"
        for w, cell in zip(widths, cells):
            text = "**%s**" % cell if n == 0 else cell
            xml += ('<w:tc><w:tcPr><w:tcW w:w="%d" w:type="dxa"/></w:tcPr><w:p><w:pPr>'
                    '<w:spacing w:after="0"/></w:pPr>%s</w:p></w:tc>' % (w, inline(text)))
        xml += "</w:tr>"
    return xml + "</w:tbl>" + code_line("")


def body_from_markdown(md):
    lines = md.split("\n")
    start = next(i for i, l in enumerate(lines) if l.startswith("## "))
    out, i = [], start
    while i < len(lines):
        line = lines[i]
        if line.startswith("## "):
            out.append(para("**%s**" % line[3:]))
        elif line.startswith("```"):
            i += 1
            while not lines[i].startswith("```"):
                out.append(code_line(lines[i]))
                i += 1
            out.append(code_line(""))
        elif line.startswith("|"):
            rows = []
            while i < len(lines) and lines[i].startswith("|"):
                cells = [c.strip() for c in lines[i].strip("|").split("|")]
                if not set(cells[0]) <= set("-: "):
                    rows.append(cells)
                i += 1
            out.append(table(rows))
            continue
        elif line.strip():
            out.append(para(line.strip()))
        i += 1
    return "".join(out)


def main():
    md = open(SOURCE, encoding="utf-8").read()
    topic = re.search(r"\*\*Тема:\*\*\s*(.+)", md).group(1).strip()
    src = zipfile.ZipFile(TEMPLATE)
    doc = src.read("word/document.xml").decode("utf-8")

    head_end = doc.index("</w:tbl>") + len("</w:tbl>")
    sect = doc.rindex("<w:sectPr")
    head = doc[:head_end]
    assert head.count("<w:t>4</w:t>") == 1 and "Системски повици - пренасочување" in head
    head = head.replace("<w:t>4</w:t>", "<w:t>5</w:t>")
    head = head.replace("Системски повици - пренасочување", escape(topic))
    spacer = ('<w:p><w:pPr>%s<w:spacing w:after="0"/><w:jc w:val="both"/></w:pPr></w:p>' % TABS)
    doc = head + spacer + body_from_markdown(md) + doc[sect:]

    with zipfile.ZipFile(OUT, "w", zipfile.ZIP_DEFLATED) as dst:
        for item in src.infolist():
            if item.is_dir():
                continue
            data = doc.encode("utf-8") if item.filename == "word/document.xml" else src.read(item.filename)
            dst.writestr(item.filename, data)
    print("wrote", os.path.basename(OUT))


if __name__ == "__main__":
    main()
