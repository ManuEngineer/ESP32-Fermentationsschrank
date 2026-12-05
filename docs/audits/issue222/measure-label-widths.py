"""Textbreiten fuer Issue #222 aus den Glyphentabellen der LVGL-Fonts.

Nachbildung von lv_font_get_glyph_dsc_fmt_txt / lv_text_get_width (LVGL 9.6.0,
letter_space wie angegeben) auf managed_components/lvgl__lvgl. Reine
Dateiauswertung, kein Build. Aufruf aus dem Repository-Root:

    python3 -I docs/audits/issue222/measure-label-widths.py .
"""
import hashlib
import re
import sys

REPO = sys.argv[1]
FONT = REPO + '/managed_components/lvgl__lvgl/src/font/lv_font_montserrat_%d.c'
TEXTS = REPO + '/lib/fermentation_app/src/fermentation_ui_text.cpp'
WARN = ''  # LV_SYMBOL_WARNING


def read(path):
    with open(path, encoding='utf-8') as handle:
        return handle.read()


class Font:
    def __init__(self, size):
        self.path = FONT % size
        src = read(self.path)

        def block(name):
            return re.search(name + r'\[\]\s*=\s*\{(.*?)\n\};', src, re.S).group(1)

        def numbers(name):
            body = re.sub(r'/\*.*?\*/', '', block(name), flags=re.S)
            return [int(v, 0) for v in re.findall(r'-?0x[0-9a-fA-F]+|-?\d+', body)]

        self.adv = [int(v) for v in re.findall(r'\.adv_w = (\d+)', block('glyph_dsc'))]
        self.left = numbers('kern_left_class_mapping')
        self.right = numbers('kern_right_class_mapping')
        self.pairs = numbers('kern_class_values')
        self.sparse = numbers('unicode_list_1')
        self.right_count = int(re.search(r'\.right_class_cnt\s*=\s*(\d+)', src)[1])
        self.scale = int(re.search(r'\.kern_scale = (\d+)', src)[1])

    def glyph(self, code):
        if 32 <= code < 127:
            return code - 31
        return 96 + self.sparse.index(code - 176)

    def width(self, text, letter_space=0):
        codes = [ord(c) for c in text]
        total = 0
        for index, code in enumerate(codes):
            gid = self.glyph(code)
            nxt = self.glyph(codes[index + 1]) if index + 1 < len(codes) else 0
            kern = 0
            if nxt and self.left[gid] and self.right[nxt]:
                kern = self.pairs[(self.left[gid] - 1) * self.right_count + self.right[nxt] - 1]
            total += (max(0, self.adv[gid] + ((kern * self.scale) >> 4)) + 8) >> 4
            total += letter_space
        return total - letter_space


def packs():
    src = read(TEXTS)
    result = {}
    for locale, name in (('de', 'kGermanTexts'), ('en', 'kEnglishTexts'), ('es', 'kSpanishTexts')):
        start = src.index('> ' + name + '{{')
        body = src[start:src.index('}};', start)]
        result[locale] = dict(re.findall(r'\{"([a-z0-9-]+)",\s*"((?:[^"\\]|\\.)*)"\}', body))
    return result


def main():
    m14, m12, text = Font(14), Font(12), packs()
    for font in (m14, m12):
        digest = hashlib.sha256(read(font.path).encode()).hexdigest()
        print('font', font.path.split('/')[-1], 'sha256', digest)

    def row(label, value):
        print('  %-44s %s' % (label, value))

    print('\nUntere Tasten (Slot 80 px, Label heute 68 px):')
    for key in ('messages', 'diagnostics', 'technical'):
        for loc in ('de', 'en', 'es'):
            t = text[loc][key]
            row('%s %s "%s"' % (key, loc, t),
                'm14=%d  m14/ls-1=%d  m12=%d' % (m14.width(t), m14.width(t, -1), m12.width(t)))
    for t in ('Meldung', 'Hinweise'):
        row('Alternativtext de "%s"' % t, 'm14=%d' % m14.width(t))

    print('\nHome-Kachel Titel (Rechteck 140 px), m14:')
    for t in ('Schrank', 'Cabinet', 'Armario'):
        row('neuer Kurztext "%s"' % t, m14.width(t))
    for key in ('temperature-cabinet-air', 'temperature-product'):
        for loc in ('de', 'en', 'es'):
            row('%s %s "%s"' % (key, loc, text[loc][key]), m14.width(text[loc][key]))

    print('\nWerte (Rechteck 140 px), m14:')
    for t in ('--.- C', '-55.0 C', '125.0 C', '-127.9 C'):
        row(t, m14.width(t))

    labels = ('quality-stale', 'quality-failed', 'quality-unqualified', 'unavailable')
    print('\nQualitaetszeile (Rechteck 144 px), m14: ohne / mit Warnsymbol')
    for key in labels:
        for loc in ('de', 'en', 'es'):
            t = text[loc][key]
            row('%s %s "%s"' % (key, loc, t), '%d / %d' % (m14.width(t), m14.width(WARN + ' ' + t)))

    print('\nKuehlkoerperzeile "<Symbol> <temperature-cooling>: <Qualitaet>" (Rechteck 304 px), m14:')
    for key in ('quality-stale', 'quality-failed', 'unavailable'):
        for loc in ('de', 'en', 'es'):
            t = '%s %s: %s' % (WARN, text[loc]['temperature-cooling'], text[loc][key])
            row('%s %s' % (loc, t.replace(WARN, '[!]')), m14.width(t))

    print('\nAlle Slot-Schluessel mit Vorschubbreite > 68 px (Befund, nicht Scope):')
    workspace = read(REPO + '/lib/fermentation_app/src/fermentation_touch_workspace.cpp')
    keys = sorted(set(re.findall(r'setSlot\(\s*(?:view,\s*)?\w+,\s*"([a-z0-9-]+)"', workspace)))
    for loc in ('de', 'en', 'es'):
        over = sorted(((m14.width(text[loc][k]), text[loc][k]) for k in keys
                       if m14.width(text[loc][k]) > 68), reverse=True)
        row(loc, ', '.join('%s %d' % (t, w) for w, t in over))


main()
