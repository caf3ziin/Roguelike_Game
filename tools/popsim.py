"""Simula a populacao de inimigos ao longo de uma run.

Compara o sistema ATUAL (levas por tempo + 1 respawn por morte, teto 150) com
o PROPOSTO (populacao-alvo por dificuldade, sem respawn por morte).

Duas perguntas:
  1. hoje, matar diminui a horda? (nao: cada morte repoe 1, entao so sobe)
  2. no proposto, a cadencia de leva consegue sustentar o alvo sem esvaziar?

Roda com tres forcas de build, porque o ponto do rebalanceamento e justamente
a populacao responder ao build em vez de grudar no teto para todo mundo.
"""

DT = 0.05
DURATION = 600.0

KILLS_TO_MAX = 300
SECONDS_TO_MAX = 420.0
INTERVAL_START = 2.4
POP_CAP = 150


def progress(kills, t):
    return min(1.0, max(0.0, max(kills / KILLS_TO_MAX, t / SECONDS_TO_MAX)))


def interval(p, imin):
    return INTERVAL_START + (imin - INTERVAL_START) * p


def batch(p, bstart, bmax):
    return max(1, int(bstart + (bmax - bstart) * p))


def kill_rate(p, forca):
    """Mortes por segundo conforme a run avanca, vezes a forca do build.

    Base (forca 1,0): 0,30/s no comeco (dano 10, 1 tiro/s, zumbi de 35) e
    3,2/s no fim (dano ~60, ~3 tiros/s, multishot e perfurante contra inimigo
    com 3x de vida). Um build maximo passa de 8/s, dai a forca 2,0.
    """
    return (0.30 + (3.2 - 0.30) * p) * forca


def sim(initial, target_end, imin, bstart, bmax, forca,
        per_kill=0, use_target=True):
    pop = float(initial)
    kills = 0.0
    t = 0.0
    spawn_timer = interval(0.0, imin)
    trace = []

    while t < DURATION:
        p = progress(kills, t)
        target = initial + (target_end - initial) * p

        killed = min(kill_rate(p, forca) * DT, pop)
        pop -= killed
        kills += killed
        if per_kill:
            pop = min(POP_CAP, pop + killed * per_kill)

        spawn_timer -= DT
        if spawn_timer <= 0.0:
            vem = batch(p, bstart, bmax)
            if use_target:
                room = int(target - pop + 0.999)
                vem = min(vem, max(0, room))
            pop = min(POP_CAP, pop + vem)
            spawn_timer = interval(p, imin)

        t += DT
        trace.append((t, pop, kills, target))

    return trace


MARKS = [30, 60, 120, 180, 300, 420, 540]


def row(name, trace, mostrar_alvo=False):
    out = [f"{name:<26}"]
    for m in MARKS:
        i = min(len(trace) - 1, int(m / DT))
        out.append(f"{trace[i][1]:6.0f}")
    if mostrar_alvo:
        i = len(trace) - 1
        out.append(f"   (alvo {trace[i][3]:.0f})")
    print("".join(out))


def header(titulo):
    print()
    print(titulo)
    print(f"{'':<26}" + "".join(f"{m:>6}" for m in MARKS))
    print("-" * 70)


header("HOJE - populacao viva, por forca de build (os 3 modos sao iguais)")
for forca, rotulo in [(0.6, "build fraco"), (1.0, "build medio"), (2.0, "build forte")]:
    row(f"hoje, {rotulo}", sim(12, 0, 0.7, 1, 4, forca, per_kill=1, use_target=False))

# ---- varredura: que cadencia sustenta cada alvo ----
print()
print("varredura de cadencia (build medio, fim da run, alvo cheio?)")
print(f"{'alvo':>6} {'imin':>6} {'bmax':>6} {'enc/s':>7} {'pop 420s':>9} {'% do alvo':>10}")
print("-" * 52)
for target_end, imin_opcoes, bmax_opcoes in [
    (25, [0.9, 1.2, 1.6], [2, 3]),
    (45, [0.6, 0.8, 1.0], [3, 4, 5]),
    (150, [0.35, 0.5, 0.7], [5, 7, 9]),
]:
    for imin in imin_opcoes:
        for bmax in bmax_opcoes:
            tr = sim(10, target_end, imin, 1, bmax, 1.0)
            i = int(420 / DT)
            pop, alvo = tr[i][1], tr[i][3]
            print(f"{target_end:>6} {imin:>6.2f} {bmax:>6} {bmax / imin:>7.2f} "
                  f"{pop:>9.0f} {100 * pop / alvo:>9.0f}%")

# ---- candidatos finais ----
CAND = [
    ("FACIL",   6, 25,  1.1, 1, 3),
    ("NORMAL", 10, 45,  0.8, 1, 5),
    ("DIFICIL", 18, 150, 0.5, 2, 9),
]

for forca, rotulo in [(0.6, "fraco"), (1.0, "medio"), (2.0, "forte")]:
    header(f"PROPOSTO - populacao viva, build {rotulo}")
    for nome, ini, alvo, imin, bs, bm in CAND:
        row(f"{nome} ({ini} -> {alvo})", sim(ini, alvo, imin, bs, bm, forca),
            mostrar_alvo=True)

print()
print("1o chefe (100 mortes) e pico de populacao, build medio:")
for nome, ini, alvo, imin, bs, bm in CAND:
    tr = sim(ini, alvo, imin, bs, bm, 1.0)
    chefe = next((t for t, _, k, _ in tr if k >= 100), None)
    pico = max(p for _, p, _, _ in tr)
    print(f"  {nome:<9} chefe em {chefe:5.0f}s   pico {pico:5.0f} inimigos")

print()
print("alivio: tempo para repor metade do alvo (o 'limpei a volta' durar quanto)")
for nome, ini, alvo, imin, bs, bm in CAND:
    for p, rotulo in [(0.0, "inicio"), (0.5, "meio"), (1.0, "fim")]:
        taxa = batch(p, bs, bm) / interval(p, imin)
        metade = (ini + (alvo - ini) * p) / 2
        print(f"  {nome:<9} {rotulo:<7} {taxa:5.2f}/s -> repor {metade:5.1f} "
              f"leva {metade / taxa:5.1f}s")
