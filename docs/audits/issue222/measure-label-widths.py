"""Textbreiten und Tastenlayout fuer Issue #222 aus den Glyphentabellen der LVGL-Fonts.

Planungsnachweis, kein Darstellungsnachweis: der Umbruch ist eine Naeherung; die
abschliessende Pruefung erfolgt mit gebautem LVGL (Plan, T222-10).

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


# Alle Textschluessel, die FermentationTouchWorkspace in eine untere Taste setzt
# (setSlot-Literale, Tastaturmodi und der Ersatztext "messages").
SLOT_KEYS = """start programs status settings stop details continue messages ok resume-fallback
factory-reset recovery service unavailable back up down home manual new edit confirm reset cancel
backspace clear copy discard delete save manual-holding manual-timed technical stop-turn-off
stop-and-cool acknowledge mute fault-reset cool-now diagnostics sign-out pin forgot-pin
factory-reset-hold kbd-lower kbd-upper kbd-digits kbd-symbols network clock network-ap-only
network-home-wifi network-reconfigure web-access-open language""".split()
# Vorschlag Plan Rev. 2 mit den Empfehlungen zu O1-O3 (noch nicht in den Textpaketen).
PROPOSED = {
    ('stop-turn-off', 'de'): 'Stop und ausschalten',   # O1
    ('stop-and-cool', 'de'): 'Stop und kuehlen',       # O1 (Paar im STOP-Dialog)
    ('reset', 'de'): 'Reset',                          # O2
    ('acknowledge', 'es'): 'Enterado',                 # O3
    ('factory-reset', 'es'): 'Reset fabrica',          # O3
    ('acknowledge', 'en'): 'Acknowl-edge',
    ('mute', 'de'): 'Stumm-schalten',
    ('manual-holding', 'es'): 'Mantener manual',
    ('recovery', 'de'): 'Wieder-herstellung',          # eigener Tastenschluessel
    ('recovery', 'es'): 'Recupe-racion',               # eigener Tastenschluessel
}
# Alternativen zu O1-O3 fuer die Ownerentscheidung: (Text, Textbreite).
ALTERNATIVES = [
    ('O1', 'Stoppen und aus', 76), ('O1', 'Stoppen und kuehlen', 76), ('O1', 'Stoppen und kuehlen', 78),
    ('O1', 'Stoppen und ausschalten', 76), ('O1', 'Stoppen und ausschalten', 78),
    ('O2', 'Zurueck-setzen', 76), ('O3', 'Reconocer', 76), ('O3', 'Borrar todo', 76), ('O3', 'Config. WiFi', 76),
]
NEW_HOME = {'de': ('Schrank', 'Kuehlkoerper'), 'en': ('Cabinet', 'Heatsink'), 'es': ('Armario', 'Disipador')}
SLOT_TEXT_WIDTH = 76   # Taste 80 px, 2 px Einzug je Seite
SLOT_MAX_LINES = 2     # 2 x 16 px (Montserrat 14) bzw. 2 x 15 px in 40 px Tastenhoehe
BREAK_CHARS = ' ,.;:-_)]}'  # CONFIG_LV_TXT_BREAK_CHARS


def wrap(font, text, width=SLOT_TEXT_WIDTH):
    """Gierige Umbruchnaeherung wie lv_text_get_next_line; None, wenn ein Wort
    allein nicht passt (LVGL wuerde es mitten im Wort trennen)."""
    tokens = re.findall('[^%s]+|[%s]' % (re.escape(BREAK_CHARS), re.escape(BREAK_CHARS)), text)
    if any(font.width(t) > width for t in tokens):
        return None
    lines, current, spaces = [], '', ''
    for token in tokens:
        if token == ' ':
            spaces += token
            continue
        candidate = current + spaces + token if current else token
        if font.width(candidate) <= width:
            current = candidate
        else:
            lines.append(current)
            current = token
        spaces = ''
    lines.append(current)
    return lines


def fit(fonts, text, width=SLOT_TEXT_WIDTH):
    """Darstellungsregel: Montserrat 14 (bis zwei Zeilen), sonst Montserrat 12."""
    for size, font in fonts:
        lines = wrap(font, text, width)
        if lines and len(lines) <= SLOT_MAX_LINES:
            return size, lines, [font.width(line) for line in lines]
    return None


def slot_report(text, m14, m12, proposed):
    fonts = ((14, m14), (12, m12))
    counts, unfit = {}, []
    print('\nUntere Tasten, %s Texte: Darstellung ausser "Montserrat 14 einzeilig"' %
          ('vorgeschlagene' if proposed else 'heutige'))
    for key in SLOT_KEYS:
        for loc in ('de', 'en', 'es'):
            value = PROPOSED.get((key, loc), text[loc][key]) if proposed else text[loc][key]
            result = fit(fonts, value)
            if result is None:
                unfit.append((key, loc, value))
                tag = 'passt nicht'
            else:
                tag = 'M%d, %d Zeile(n)' % (result[0], len(result[1]))
            counts[tag] = counts.get(tag, 0) + 1
            if tag != 'M14, 1 Zeile(n)':
                shown = '' if result is None else '  %s  %s' % (' | '.join(result[1]), result[2])
                print(('  %-20s %s %-24s %-17s%s' % (key, loc, '"%s"' % value, tag, shown)).rstrip())
    print('  Summe (%d Schluessel x 3 Sprachen):' % len(SLOT_KEYS),
          ', '.join('%s: %d' % kv for kv in sorted(counts.items())))


def main():
    m14, m12, text = Font(14), Font(12), packs()
    for font in (m14, m12):
        digest = hashlib.sha256(read(font.path).encode()).hexdigest()
        print('font', font.path.split('/')[-1], 'sha256', digest)

    def row(label, value):
        print('  %-52s %s' % (label, value))

    for font in (m14, m12):
        height = re.search(r'\.line_height = (\d+)', read(font.path))[1]
        print('zeilenhoehe', font.path.split('/')[-1], height)

    slot_report(text, m14, m12, False)
    slot_report(text, m14, m12, True)

    print('\nAlternativen zu O1-O3:')
    for decision, value, width in ALTERNATIVES:
        result = fit(((14, m14), (12, m12)), value, width)
        shown = 'passt nicht' if result is None else 'M%d  %s  %s' % (result[0], ' | '.join(result[1]), result[2])
        row('%s "%s" bei Textbreite %d' % (decision, value, width), shown)

    print('\nGleiche Tastentexte fuer verschiedene Aktionen (heutige Texte):')
    for loc in ('de', 'en', 'es'):
        groups = {}
        for key in SLOT_KEYS:
            groups.setdefault(text[loc][key], []).append(key)
        row(loc, ', '.join('"%s": %s' % (v, '/'.join(k)) for v, k in groups.items() if len(k) > 1) or 'keine')

    print('\nHome-Kachel Rollenname (Rechteck 140 px), m14:')
    for loc in ('de', 'en', 'es'):
        for t in (NEW_HOME[loc][0], text[loc]['temperature-product']):
            row('%s "%s"' % (loc, t), m14.width(t))
    print('\nWerte (Rechteck 140 px), m14:')
    for t in ('--.- C', '-55.0 C', '125.0 C', '-127.9 C'):
        row(t, m14.width(t))

    labels = ('quality-stale', 'quality-failed', 'quality-unqualified', 'unavailable')
    print('\nQualitaetszeile mit Warnsymbol (Rechteck 146 px), m14:')
    for key in labels:
        for loc in ('de', 'en', 'es'):
            t = text[loc][key]
            row('%s %s "%s"' % (key, loc, t), m14.width(WARN + ' ' + t))

    print('\nKuehlkoerperzeile "<Symbol> <Name>: <Qualitaet>" (Rechteck 304 px), m14:')
    for key in ('quality-stale', 'quality-failed', 'unavailable'):
        for loc in ('de', 'en', 'es'):
            t = '%s %s: %s' % (WARN, NEW_HOME[loc][1], text[loc][key])
            row('%s %s' % (loc, t.replace(WARN, '[!]')), m14.width(t))


main()
