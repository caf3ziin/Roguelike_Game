"""Confere se o quadro de status cabe nos dois lugares onde ele e desenhado.

Repete a MESMA aritmetica do drawRunStatsPanel: se mudar um passo la, muda
aqui. Desenha tambem uma maquete com as coordenadas de verdade, porque numero
que cabe na conta ainda pode ficar feio na tela.
"""

from PIL import Image, ImageDraw, ImageFont

# ---- medidas, iguais as do main.cpp ----
PADDING = 18
STAT_FONT = 16
STAT_STEP = 19
HEADER_FONT = 15
HEADER_ABOVE = 12
HEADER_BELOW = 7
TOP = 46
BOTTOM_PAD = 14

SCREEN_W, SCREEN_H = 1280, 720

# ---- os dois lugares ----
PAUSE_WINDOW = (440, 150, 400, 420)
PAUSE_PANEL = (852, 58, 398, 588)
LEVELUP_PANEL = (384, 58, 512, 588)
LEVELUP_STATS_BUTTON = (40, 548, 210, 44)
LEVELUP_CONFIRM = (490, 538, 300, 54)

# ---- conteudo: (titulo da secao, quantas linhas) ----
SECOES = [
    ("DANO", 5),
    ("DEFENSIVO", 3),
    ("TIRO", 4),
    ("MOVIMENTO", 3),
    ("PODERES  4 / 4", 4),   # pior caso: os 4 slots ocupados
]


def altura_necessaria():
    y = TOP
    for i, (_, linhas) in enumerate(SECOES):
        if i > 0:
            y += HEADER_ABOVE
        y += HEADER_FONT + HEADER_BELOW
        y += linhas * STAT_STEP
    return y + BOTTOM_PAD


def sobrepoe(a, b):
    ax, ay, aw, ah = a
    bx, by, bw, bh = b
    return ax < bx + bw and bx < ax + aw and ay < by + bh and by < ay + ah


falhas = 0
precisa = altura_necessaria()
total_linhas = sum(n for _, n in SECOES)

print(f"conteudo: {len(SECOES)} secoes, {total_linhas} linhas")
print(f"altura necessaria (pior caso, 4 poderes): {precisa}px")
print()

for nome, r in [("pausa", PAUSE_PANEL), ("tela de melhoria", LEVELUP_PANEL)]:
    x, y, w, h = r
    folga = h - precisa
    ok = folga >= 0
    dentro = x >= 0 and y >= 0 and x + w <= SCREEN_W and y + h <= SCREEN_H

    print(f"{nome:<18} {w}x{h} em ({x},{y})")
    print(f"  cabe na tela         {'sim' if dentro else 'NAO'}")
    print(f"  cabe o conteudo      {'sim' if ok else 'NAO'}  (folga {folga}px)")

    if not ok or not dentro:
        falhas += 1

# A pausa fica AO LADO da janela de pausa: os botoes nao podem ser cobertos.
if sobrepoe(PAUSE_PANEL, PAUSE_WINDOW):
    print("  FALHA: o quadro da pausa cobre a janela de pausa")
    falhas += 1
else:
    gap = PAUSE_PANEL[0] - (PAUSE_WINDOW[0] + PAUSE_WINDOW[2])
    print(f"  folga ate a janela de pausa: {gap}px")

# Na tela de melhoria o quadro e sobreposicao (desenhado por cima, com o
# clique consumido antes das cartas), mas o botao que o abre nao pode ficar
# embaixo dele - senao nao da para fechar.
print()
if sobrepoe(LEVELUP_PANEL, LEVELUP_STATS_BUTTON):
    print("FALHA: o quadro cobre o proprio botao VER STATUS")
    falhas += 1
else:
    print("o botao VER STATUS fica livre do quadro (da para fechar)")

if sobrepoe(LEVELUP_PANEL, LEVELUP_CONFIRM):
    print("o quadro cobre o botao de confirmar - precisa do clickUsedByStats")

# ---- maquete ----
LARGURA_CHAR = 0.5   # aproximacao da fonte padrao do raylib

try:
    fonte_t = ImageFont.load_default()
except Exception:
    fonte_t = None

CONTEUDO = [
    ("DANO", [("dano por bala", "24"), ("ataque magico", "35"),
              ("machado", "72 por golpe"), ("investida (dash)", "120 por inimigo"),
              ("vida por morte", "+6")]),
    ("DEFENSIVO", [("vida", "87 / 160"), ("dano recebido", "-24%"),
                   ("regeneracao", "+1.5 por seg")]),
    ("TIRO", [("cadencia", "2.38 disparo/s"), ("balas por disparo", "3"),
              ("atravessa", "+5 inimigos"), ("alcance", "+95%")]),
    ("MOVIMENTO", [("velocidade", "5.8  (+2.0)"), ("dash a cada", "2.6s"),
                   ("raio de coleta", "+120%")]),
    ("PODERES  4 / 4", [("ESTILHACO", "nivel 3, 21 por acerto"),
                        ("RELAMPAGO", "nivel 2, 56 por acerto"),
                        ("CHICOTE", "nivel 1, 24 por acerto"),
                        ("AURA", "nivel 3, 19 por acerto")]),
]


def maquete(caminho):
    img = Image.new("RGB", (SCREEN_W, SCREEN_H), (26, 30, 24))
    d = ImageDraw.Draw(img)

    # janela de pausa, para ver a convivencia
    px, py, pw, ph = PAUSE_WINDOW
    d.rectangle([px, py, px + pw, py + ph], fill=(70, 70, 70), outline=(255, 255, 255), width=3)
    d.text((px + 130, py + 30), "PAUSA", fill=(255, 255, 255))

    ax, ay, aw, ah = PAUSE_PANEL
    d.rectangle([ax, ay, ax + aw, ay + ah], fill=(18, 20, 28), outline=(140, 140, 140), width=2)
    d.text((ax + PADDING, ay + 14), "STATUS DA RUN", fill=(255, 203, 0))

    y = ay + TOP
    for i, (titulo, linhas) in enumerate(CONTEUDO):
        if i > 0:
            y += HEADER_ABOVE

        d.text((ax + PADDING, y), titulo, fill=(200, 160, 0))
        largura_t = int(len(titulo) * STAT_FONT * LARGURA_CHAR)
        rule_y = y + HEADER_FONT // 2
        d.line([ax + PADDING + largura_t + 10, rule_y, ax + aw - PADDING, rule_y],
               fill=(80, 65, 10))
        y += HEADER_FONT + HEADER_BELOW

        for rotulo, valor in linhas:
            d.text((ax + PADDING, y), rotulo, fill=(150, 150, 150))
            largura_v = int(len(valor) * STAT_FONT * LARGURA_CHAR)
            d.text((ax + aw - PADDING - largura_v, y), valor, fill=(255, 255, 255))
            y += STAT_STEP

    # onde o conteudo terminou vs onde a borda esta
    d.line([ax, y + BOTTOM_PAD, ax + aw, y + BOTTOM_PAD], fill=(0, 255, 0))
    d.text((ax + aw + 6, y + BOTTOM_PAD - 6), "fim do conteudo", fill=(0, 255, 0))

    img.save(caminho)
    return y + BOTTOM_PAD


fim = maquete("status_mockup.png")
print()
print(f"maquete: conteudo termina em y={fim}, borda do quadro em "
      f"y={PAUSE_PANEL[1] + PAUSE_PANEL[3]}")

# A linha mais larga nao pode encostar no rotulo.
print()
print("largura: rotulo mais longo + valor mais longo por secao")
for titulo, linhas in CONTEUDO:
    for rotulo, valor in linhas:
        usado = PADDING * 2 + int((len(rotulo) + len(valor)) * STAT_FONT * LARGURA_CHAR)
        for nome, r in [("pausa", PAUSE_PANEL), ("melhoria", LEVELUP_PANEL)]:
            if usado + 20 > r[2]:
                print(f"  FALHA em {nome}: '{rotulo}' + '{valor}' = {usado}px de {r[2]}")
                falhas += 1

mais_larga = max((len(r) + len(v), r, v) for _, ls in CONTEUDO for r, v in ls)
print(f"  pior caso: '{mais_larga[1]}' + '{mais_larga[2]}' = "
      f"{PADDING * 2 + int(mais_larga[0] * STAT_FONT * LARGURA_CHAR)}px "
      f"(pausa tem {PAUSE_PANEL[2]})")

print()
print("TUDO OK" if falhas == 0 else f"ERRO: {falhas} falhas")
