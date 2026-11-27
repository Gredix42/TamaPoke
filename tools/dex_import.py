#!/usr/bin/env python3
"""Construye la Pokedex de TamaPoke hasta la generacion MAX_GEN.

Mezcla los 151 ajustados a mano (tools/dex_gen1.py + dex_stats_gen1.py) con
los datos de PokeAPI para las generaciones siguientes, y escribe:

  tools/dex_data.py    (GENERADO: especies, evoluciones, rarezas, iniciales)
  tools/dex_stats.py   (GENERADO: stats base)

Despues hay que regenerar dex.h con tools/gen_dex.py.

  python3 tools/dex_import.py            # hasta MAX_GEN
  python3 tools/dex_import.py --gen 5    # otra generacion maxima

Para ampliar a mas generaciones en el futuro: sube MAX_GEN (o usa --gen),
comprueba en SpriteCollab que esten todos los sprites (pack_pmd.py avisa de
los que fallen) y repite el ciclo dex_import -> gen_dex -> pack_pmd ->
make_thumbs. Los CSV de PokeAPI se guardan en tools/pokeapi_cache/.

Como se convierten las evoluciones a nivel (TamaPoke solo evoluciona por nivel):
  - por nivel: el nivel real
  - bebe (Pichu, Munchlax...) por amistad/objeto/movimiento: nivel 15
  - piedra: 30 | intercambio: 40 | amistad, movimiento, lugar...: 35
  - ramas (Eevee, Tyrogue, Wurmple...): todas al nivel de la mas temprana
  - cada evolucion al menos 5 niveles despues de la anterior de su linea
"""
import argparse
import csv
import io
import os
import sys
import urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from dex_gen1 import DEX as GEN1, TYPE_ACCENTS as GEN1_ACCENTS, CLASSIC, RARE as GEN1_RARE, \
    LEGENDARY as GEN1_LEG
from dex_stats_gen1 import BASE_STATS as GEN1_STATS

MAX_GEN = 4

CACHE = os.path.join(HERE, 'pokeapi_cache')
CSV_URL = 'https://raw.githubusercontent.com/PokeAPI/pokeapi/master/data/v2/csv/{}.csv'

GEN_NAMES = {1: 'KANTO', 2: 'JOHTO', 3: 'HOENN', 4: 'SINNOH', 5: 'TESELIA',
             6: 'KALOS', 7: 'ALOLA', 8: 'GALAR', 9: 'PALDEA'}
# iniciales de cada region (pantalla de eleccion de la primera partida)
STARTERS = {1: [1, 4, 7], 2: [152, 155, 158], 3: [252, 255, 258], 4: [387, 390, 393],
            5: [495, 498, 501], 6: [650, 653, 656], 7: [722, 725, 728],
            8: [810, 813, 816], 9: [906, 909, 912]}

TYPE_ES = {
    'normal': 'normal', 'fighting': 'lucha', 'flying': 'volador', 'poison': 'veneno',
    'ground': 'tierra', 'rock': 'roca', 'bug': 'bicho', 'ghost': 'fantasma',
    'steel': 'acero', 'fire': 'fuego', 'water': 'agua', 'grass': 'planta',
    'electric': 'electrico', 'psychic': 'psiquico', 'ice': 'hielo', 'dragon': 'dragon',
    'dark': 'siniestro', 'fairy': 'hada',
}
TYPE_ACCENTS = dict(GEN1_ACCENTS)
TYPE_ACCENTS.update({
    'volador':   '#7a86c8',
    'acero':     '#7f8a99',
    'siniestro': '#5c4a44',
    'hada':      '#c8649e',
})

# triggers de PokeAPI
TRIG_LEVEL, TRIG_TRADE, TRIG_ITEM, TRIG_SHED = 1, 2, 3, 4
LVL_BABY, LVL_STONE, LVL_TRADE, LVL_OTHER = 15, 30, 40, 35
MIN_GAP = 5

# rareza de las formas base de gen 2+: raro si cuesta capturarlo
RARE_CAPTURE_MAX = 60
# niveles retocados a mano (desde, hacia) -> nivel; ganan a todo lo demas
LEVEL_OVERRIDE = {}
# rarezas retocadas a mano para gen 2+ (dex -> 'comun' | 'raro')
RARITY_OVERRIDE = {}


def load_csv(name):
    os.makedirs(CACHE, exist_ok=True)
    path = os.path.join(CACHE, name + '.csv')
    if not os.path.exists(path):
        print(f'descargando {name}.csv ...')
        req = urllib.request.Request(CSV_URL.format(name), headers={'User-Agent': 'TamaPoke'})
        data = urllib.request.urlopen(req, timeout=60).read()
        open(path, 'wb').write(data)
    with open(path, encoding='utf-8') as f:
        return list(csv.DictReader(f))


def ascii_name(name):
    tr = {'♀': ' H', '♂': ' M', 'é': 'E', 'É': 'E', '’': "'", '‘': "'"}
    out = ''.join(tr.get(ch, ch) for ch in name).upper()
    out = out.encode('ascii', 'ignore').decode()
    return out.strip()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--gen', type=int, default=MAX_GEN)
    args = ap.parse_args()
    max_gen = args.gen

    species = {int(r['id']): r for r in load_csv('pokemon_species')}
    nums = sorted(n for n, r in species.items() if int(r['generation_id']) <= max_gen)
    last = nums[-1]
    if nums != list(range(1, last + 1)):
        sys.exit('la numeracion no es continua: revisa la generacion maxima')

    names = {}
    for r in load_csv('pokemon_species_names'):
        if r['local_language_id'] == '9':  # ingles
            names[int(r['pokemon_species_id'])] = r['name']
    type_names = {int(r['id']): r['identifier'] for r in load_csv('types')}
    ptypes = {}
    for r in load_csv('pokemon_types'):
        pid, slot = int(r['pokemon_id']), int(r['slot'])
        if pid <= last and slot == 1:
            ptypes[pid] = TYPE_ES[type_names[int(r['type_id'])]]
    stat_ids = {1: 0, 2: 1, 3: 2, 6: 3}  # hp, atk, def, speed
    stats = {}
    for r in load_csv('pokemon_stats'):
        pid = int(r['pokemon_id'])
        if pid <= last and int(r['stat_id']) in stat_ids:
            stats.setdefault(pid, [0, 0, 0, 0])[stat_ids[int(r['stat_id'])]] = int(r['base_stat'])

    # una fila por especie evolucionada (la primera, que es el metodo clasico)
    evo_rows = {}
    for r in load_csv('pokemon_evolution'):
        to = int(r['evolved_species_id'])
        if to <= last and to not in evo_rows:
            evo_rows[to] = r

    gen1 = {e[0]: e for e in GEN1}
    gen = {n: int(species[n]['generation_id']) for n in nums}
    prevo = {n: int(species[n]['evolves_from_species_id'] or 0) for n in nums}
    baby = {n: species[n]['is_baby'] == '1' for n in nums}

    # --- niveles de evolucion ---
    def api_level(frm, to):
        r = evo_rows.get(to)
        if r is None:
            return LVL_OTHER
        trig = int(r['evolution_trigger_id'])
        if r['minimum_level']:
            return int(r['minimum_level'])
        if baby[frm]:
            return LVL_BABY
        if trig == TRIG_ITEM:
            return LVL_STONE
        if trig == TRIG_TRADE:
            return LVL_TRADE
        return LVL_OTHER

    edges = {}  # frm -> {to: lvl}
    for to in nums:
        frm = prevo[to]
        if not frm:
            continue
        g1 = gen1.get(frm)
        if g1 and g1[4] == to:
            lvl = g1[5]  # el nivel ajustado a mano de la gen 1 manda
        elif frm == 133:
            lvl = gen1[133][5]  # Eevee: todas sus ramas al mismo nivel
        else:
            lvl = api_level(frm, to)
        lvl = LEVEL_OVERRIDE.get((frm, to), lvl)
        edges.setdefault(frm, {})[to] = lvl
    # ramas: todas al mismo nivel (asi el sorteo es justo). Si una de ellas es
    # la evolucion original de la gen 1, manda su nivel ajustado a mano
    # (Gloom: Vileplume a 36, y Bellossom tambien); si no, la mas temprana.
    for frm, tos in edges.items():
        if len(tos) > 1:
            g1 = gen1.get(frm)
            m = tos[g1[4]] if g1 and g1[4] in tos else min(tos.values())
            for t in tos:
                if (frm, t) not in LEVEL_OVERRIDE:
                    tos[t] = m

    # nivel al que se llega a cada especie (para escalonar la linea)
    reached = {}

    def reach(n):
        if n in reached:
            return reached[n]
        p = prevo[n]
        reached[n] = 0 if not p else edges[p][n]
        return reached[n]

    for frm in sorted(edges, key=lambda f: reach(f)):
        base = reach(frm)
        for to in edges[frm]:
            if edges[frm][to] < base + MIN_GAP and (frm, to) not in LEVEL_OVERRIDE:
                edges[frm][to] = base + MIN_GAP
            reached[to] = edges[frm][to]

    # --- rareza como forma base (el juego decide en vivo si es base, segun
    #     las generaciones activas: Pikachu es base en "solo Kanto") ---
    leg = {n for n in nums if species[n]['is_legendary'] == '1' or species[n]['is_mythical'] == '1'}
    starter_bases = {s for ss in STARTERS.values() for s in ss}
    rarity = {}
    for n in nums:
        if n in leg or n in GEN1_LEG:
            rarity[n] = 'legendario'
        elif n <= 151:
            rarity[n] = 'raro' if n in GEN1_RARE else 'comun'
        elif n in starter_bases:
            rarity[n] = 'comun'
        elif prevo[n] and gen[prevo[n]] < gen[n]:
            # evolucion nueva de un Pokemon de otra region (Crobat, Magnezone...):
            # solo sale de huevo en modo de una region, y es un premio
            rarity[n] = 'raro'
        else:
            rarity[n] = 'raro' if int(species[n]['capture_rate']) <= RARE_CAPTURE_MAX else 'comun'
        rarity[n] = RARITY_OVERRIDE.get(n, rarity[n])
    # los bebes heredan la rareza de su evolucion (Elekid raro como Electabuzz)
    for n in nums:
        if baby[n] and n in edges:
            kids = [rarity[t] for t in edges[n]]
            rarity[n] = 'raro' if 'raro' in kids else rarity[n]

    # --- escribir dex_data.py ---
    lines = []
    lines.append('# -*- coding: utf-8 -*-\n')
    lines.append('"""GENERADO por tools/dex_import.py - no editar a mano.\n\n'
                 'Para retocar: los 151 en tools/dex_gen1.py; el resto con LEVEL_OVERRIDE /\n'
                 'RARITY_OVERRIDE en dex_import.py. Luego tools/gen_dex.py -> dex.h.\n\n'
                 'Entrada: (num, slug, display, tipo, gen, prevo, bebe, rareza, [(evo, nivel), ...])\n'
                 '"""\n\n')
    lines.append(f'MAX_GEN = {max_gen}\n')
    lines.append(f'DEX_COUNT = {last}\n\n')
    lines.append('GEN_NAMES = {\n' + ''.join(f'    {g}: {GEN_NAMES[g]!r},\n' for g in range(1, max_gen + 1)) + '}\n')
    lines.append('GEN_RANGES = {\n')
    for g in range(1, max_gen + 1):
        gn = [n for n in nums if gen[n] == g]
        lines.append(f'    {g}: ({gn[0]}, {gn[-1]}),\n')
    lines.append('}\n')
    lines.append('STARTERS = {\n' + ''.join(f'    {g}: {STARTERS[g]},\n' for g in range(1, max_gen + 1)) + '}\n')
    lines.append(f'CLASSIC = {CLASSIC}\n\n')
    lines.append('TYPE_ACCENTS = {\n' + ''.join(f'    {k!r}: {v!r},\n' for k, v in TYPE_ACCENTS.items()) + '}\n\n')
    lines.append('DEX = [\n')
    for n in nums:
        if n in gen1:
            _, slug, disp, typ, _, _ = gen1[n]
        else:
            slug = species[n]['identifier']
            disp = ascii_name(names[n])
            typ = ptypes[n]
        evs = sorted(edges.get(n, {}).items())
        lines.append(f'    ({n}, {slug!r}, {disp!r}, {typ!r}, {gen[n]}, {prevo[n]}, '
                     f'{baby[n]}, {rarity[n]!r}, {evs}),\n')
    lines.append(']\n')
    open(os.path.join(HERE, 'dex_data.py'), 'w', encoding='utf-8').write(''.join(lines))

    st = ['# GENERADO por tools/dex_import.py (gen 1: dex_stats_gen1.py; resto: PokeAPI)\n',
          '# num -> (hp, atk, def, vel)\n', 'BASE_STATS = {\n']
    for n in nums:
        hp, atk, df, spe = GEN1_STATS[n] if n in GEN1_STATS else stats[n]
        st.append(f'    {n}: ({hp}, {atk}, {df}, {spe}),\n')
    st.append('}\n')
    open(os.path.join(HERE, 'dex_stats.py'), 'w', encoding='utf-8').write(''.join(st))

    from collections import Counter
    c = Counter(rarity[n] for n in nums if not prevo[n] or gen[prevo[n]] != gen[n])
    longest = max((ascii_name(names[n]) for n in nums), key=len)
    print(f'{last} especies (gen 1-{max_gen}); bases por region: {dict(c)}')
    print(f'nombre mas largo: {longest} ({len(longest)})')
    print('escrito tools/dex_data.py y tools/dex_stats.py -> ahora: python3 tools/gen_dex.py')


if __name__ == '__main__':
    main()
