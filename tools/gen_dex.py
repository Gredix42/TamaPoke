#!/usr/bin/env python3
"""Genera dex.h (tabla de la Pokedex para el firmware) desde dex_data.py.

  python3 tools/dex_import.py   # (solo si cambias de generacion o datos)
  python3 tools/gen_dex.py
"""
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from dex_data import (DEX, TYPE_ACCENTS, CLASSIC, MAX_GEN, DEX_COUNT, GEN_NAMES,
                      GEN_RANGES, STARTERS)
from dex_stats import BASE_STATS


def rgb565(hexcol):
    r, g, b = int(hexcol[1:3], 16), int(hexcol[3:5], 16), int(hexcol[5:7], 16)
    return (r >> 3) << 11 | (g >> 2) << 5 | (b >> 3)


# bioma de fondo por tipo (la luz la pone la hora real del RTC)
# 0 PRADERA, 1 PLAYA, 2 BOSQUE, 3 VOLCAN, 4 MONTANA, 5 NIEVE
TYPE_BIOME = {
    'agua': 1, 'planta': 2, 'bicho': 2, 'fuego': 3,
    'roca': 4, 'tierra': 4, 'dragon': 4, 'hielo': 5, 'acero': 4,
    'normal': 0, 'electrico': 0, 'lucha': 0, 'veneno': 0,
    'psiquico': 0, 'fantasma': 0, 'siniestro': 2, 'hada': 0, 'volador': 0,
}

# excepciones por dex# (el tipo no basta)
BIOME_OVERRIDE = {
    138: 1, 139: 1, 140: 1, 141: 1,  # fosiles marinos roca/agua -> playa
    147: 1, 148: 1, 149: 1,          # la linea de Dratini vive en el agua
    345: 1, 346: 1, 347: 1, 348: 1,  # fosiles de Hoenn (Lileep, Anorith) -> playa
    369: 1,                          # Relicanth
}

RARITY = {'comun': 'R_COMUN', 'raro': 'R_RARO', 'legendario': 'R_LEGENDARIO'}


def main():
    out = []
    out.append("#pragma once\n#include <stdint.h>\n\n")
    out.append("// GENERADO por tools/gen_dex.py desde tools/dex_data.py - no editar\n\n")
    out.append(f"#define DEX_COUNT {DEX_COUNT}\n")
    out.append(f"#define DEX_MAX_GEN {MAX_GEN}  // generaciones incluidas (1..{MAX_GEN})\n")
    out.append("#define DEX_BITMAP_BYTES ((DEX_COUNT + 7) / 8)\n\n")
    out.append(
        "// rareza de la especie COMO FORMA BASE (sale de huevo). Que sea base o no\n"
        "// depende de las generaciones activas: Pikachu es base en 'solo Kanto' y\n"
        "// en 'todas' lo es Pichu. R_EVO queda por compatibilidad (sin uso).\n"
        "enum : uint8_t { R_EVO = 0, R_COMUN, R_RARO, R_LEGENDARIO };\n\n"
        "#define DEXF_BABY 0x01  // bebe (Pichu, Munchlax...): crece aunque su\n"
        "                        // evolucion sea de una region desactivada\n\n"
        "struct DexEvo {\n"
        "  uint16_t to;     // numero de dex\n"
        "  uint8_t level;   // nivel de evolucion (piedras, intercambio... pasados a nivel)\n"
        "};\n\n"
        "struct DexEntry {\n"
        "  const char *name;\n"
        "  uint16_t prevo;       // de quien evoluciona (0 = nadie)\n"
        "  uint16_t evoFirst;    // indice de su primera evolucion en DEX_EVO\n"
        "  uint8_t evoCount;     // cuantas (0 = forma final; >1 = ramas al azar)\n"
        "  uint8_t gen;          // generacion 1..DEX_MAX_GEN\n"
        "  uint8_t flags;        // DEXF_*\n"
        "  uint8_t rarity;       // rareza como forma base\n"
        "  uint16_t accent;      // color RGB565 del tipo para la UI\n"
        "  uint8_t bHp, bAtk, bDef, bSpe;  // base stats\n"
        "  uint8_t biome;        // 0 pradera 1 playa 2 bosque 3 volcan 4 montana 5 nieve\n"
        "};\n\n")

    evo_rows = []
    rows = []
    for num, slug, display, typ, gen, prevo, baby, rar, evs in DEX:
        first = len(evo_rows)
        for to, lvl in evs:
            evo_rows.append((to, lvl, num))
        acc = rgb565(TYPE_ACCENTS[typ])
        hp, atk, df, spe = BASE_STATS[num]
        bio = BIOME_OVERRIDE.get(num, TYPE_BIOME[typ])
        flags = 'DEXF_BABY' if baby else '0'
        rows.append(f'  {{ "{display}", {prevo}, {first if evs else 0}, {len(evs)}, {gen}, {flags}, '
                    f'{RARITY[rar]}, 0x{acc:04X}, {hp}, {atk}, {df}, {spe}, {bio} }},  // {num} {typ}\n')

    out.append(f"static const DexEvo DEX_EVO[{len(evo_rows)}] = {{\n")
    for to, lvl, frm in evo_rows:
        out.append(f"  {{ {to}, {lvl} }},  // {frm} -> {to}\n")
    out.append("};\n\n")

    out.append("static const DexEntry DEX_TBL[DEX_COUNT + 1] = {\n")
    out.append('  { "?", 0, 0, 0, 1, 0, R_COMUN, 0x2946, 50, 50, 50, 50, 0 },  // 0: sin usar\n')
    out.extend(rows)
    out.append("};\n\n")

    gens = range(1, MAX_GEN + 1)
    out.append("// generaciones: indice 0 = 'todas' (lo usan el ajuste del huevo y la galeria)\n")
    out.append("static const uint16_t GEN_FIRST[DEX_MAX_GEN + 1] = { 1, %s };\n"
               % ", ".join(str(GEN_RANGES[g][0]) for g in gens))
    out.append("static const uint16_t GEN_LAST[DEX_MAX_GEN + 1] = { DEX_COUNT, %s };\n"
               % ", ".join(str(GEN_RANGES[g][1]) for g in gens))
    out.append("static const char *const GEN_NAME[DEX_MAX_GEN + 1] = { \"*\", %s };\n"
               % ", ".join(f'"{GEN_NAMES[g]}"' for g in gens))
    out.append("// iniciales de la primera partida segun la region elegida ('todas' = Kanto)\n")
    out.append("static const int16_t GEN_STARTERS[DEX_MAX_GEN + 1][3] = {\n")
    out.append("  { %s },\n" % ", ".join(map(str, STARTERS[1])))
    for g in gens:
        out.append("  { %s },  // %s\n" % (", ".join(map(str, STARTERS[g])), GEN_NAMES[g]))
    out.append("};\n\n")
    out.append("// el primer huevo de la partida: iniciales clasicos\n")
    out.append("static const int16_t CLASSIC_DEX[] = { %s };\n" % ", ".join(map(str, CLASSIC)))
    out.append(f"#define NUM_CLASSIC_DEX {len(CLASSIC)}\n")

    path = os.path.join(os.path.dirname(__file__), '..', 'dex.h')
    open(path, 'w').write(''.join(out))

    # copia para el visor de sprites del navegador (web/visor.html)
    import json
    rar_es = {'comun': 'comun', 'raro': 'raro', 'legendario': 'legendario'}
    web = {
        'maxGen': MAX_GEN,
        'genNames': {g: GEN_NAMES[g] for g in gens},
        'species': [{'n': num, 'name': display, 'type': typ, 'gen': gen, 'prevo': prevo,
                     'baby': baby, 'rarity': rar_es[rar], 'color': TYPE_ACCENTS[typ],
                     'evos': [[to, lvl] for to, lvl in evs]}
                    for num, slug, display, typ, gen, prevo, baby, rar, evs in DEX],
    }
    jpath = os.path.join(os.path.dirname(__file__), '..', 'web', 'dex.json')
    with open(jpath, 'w', encoding='utf-8') as f:
        json.dump(web, f, ensure_ascii=False, separators=(',', ':'))
    print(f"guardado {os.path.normpath(path)} ({len(DEX)} especies, {len(evo_rows)} evoluciones, "
          f"gen 1-{MAX_GEN})")


if __name__ == '__main__':
    main()
