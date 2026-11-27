#pragma once
#include <stdint.h>

// GENERADO por tools/gen_dex.py desde tools/dex_data.py - no editar

#define DEX_COUNT 493
#define DEX_MAX_GEN 4  // generaciones incluidas (1..4)
#define DEX_BITMAP_BYTES ((DEX_COUNT + 7) / 8)

// rareza de la especie COMO FORMA BASE (sale de huevo). Que sea base o no
// depende de las generaciones activas: Pikachu es base en 'solo Kanto' y
// en 'todas' lo es Pichu. R_EVO queda por compatibilidad (sin uso).
enum : uint8_t { R_EVO = 0, R_COMUN, R_RARO, R_LEGENDARIO };

#define DEXF_BABY 0x01  // bebe (Pichu, Munchlax...): crece aunque su
                        // evolucion sea de una region desactivada

struct DexEvo {
  uint16_t to;     // numero de dex
  uint8_t level;   // nivel de evolucion (piedras, intercambio... pasados a nivel)
};

struct DexEntry {
  const char *name;
  uint16_t prevo;       // de quien evoluciona (0 = nadie)
  uint16_t evoFirst;    // indice de su primera evolucion en DEX_EVO
  uint8_t evoCount;     // cuantas (0 = forma final; >1 = ramas al azar)
  uint8_t gen;          // generacion 1..DEX_MAX_GEN
  uint8_t flags;        // DEXF_*
  uint8_t rarity;       // rareza como forma base
  uint16_t accent;      // color RGB565 del tipo para la UI
  uint8_t bHp, bAtk, bDef, bSpe;  // base stats
  uint8_t biome;        // 0 pradera 1 playa 2 bosque 3 volcan 4 montana 5 nieve
};

static const DexEvo DEX_EVO[246] = {
  { 2, 16 },  // 1 -> 2
  { 3, 32 },  // 2 -> 3
  { 5, 16 },  // 4 -> 5
  { 6, 36 },  // 5 -> 6
  { 8, 16 },  // 7 -> 8
  { 9, 36 },  // 8 -> 9
  { 11, 7 },  // 10 -> 11
  { 12, 12 },  // 11 -> 12
  { 14, 7 },  // 13 -> 14
  { 15, 12 },  // 14 -> 15
  { 17, 18 },  // 16 -> 17
  { 18, 36 },  // 17 -> 18
  { 20, 20 },  // 19 -> 20
  { 22, 20 },  // 21 -> 22
  { 24, 22 },  // 23 -> 24
  { 26, 30 },  // 25 -> 26
  { 28, 22 },  // 27 -> 28
  { 30, 16 },  // 29 -> 30
  { 31, 30 },  // 30 -> 31
  { 33, 16 },  // 32 -> 33
  { 34, 30 },  // 33 -> 34
  { 36, 30 },  // 35 -> 36
  { 38, 30 },  // 37 -> 38
  { 40, 30 },  // 39 -> 40
  { 42, 22 },  // 41 -> 42
  { 169, 35 },  // 42 -> 169
  { 44, 21 },  // 43 -> 44
  { 45, 36 },  // 44 -> 45
  { 182, 36 },  // 44 -> 182
  { 47, 24 },  // 46 -> 47
  { 49, 31 },  // 48 -> 49
  { 51, 26 },  // 50 -> 51
  { 53, 28 },  // 52 -> 53
  { 55, 33 },  // 54 -> 55
  { 57, 28 },  // 56 -> 57
  { 59, 30 },  // 58 -> 59
  { 61, 25 },  // 60 -> 61
  { 62, 36 },  // 61 -> 62
  { 186, 36 },  // 61 -> 186
  { 64, 16 },  // 63 -> 64
  { 65, 40 },  // 64 -> 65
  { 67, 28 },  // 66 -> 67
  { 68, 40 },  // 67 -> 68
  { 70, 21 },  // 69 -> 70
  { 71, 36 },  // 70 -> 71
  { 73, 30 },  // 72 -> 73
  { 75, 25 },  // 74 -> 75
  { 76, 40 },  // 75 -> 76
  { 78, 40 },  // 77 -> 78
  { 80, 37 },  // 79 -> 80
  { 199, 37 },  // 79 -> 199
  { 82, 30 },  // 81 -> 82
  { 462, 35 },  // 82 -> 462
  { 85, 31 },  // 84 -> 85
  { 87, 34 },  // 86 -> 87
  { 89, 38 },  // 88 -> 89
  { 91, 30 },  // 90 -> 91
  { 93, 25 },  // 92 -> 93
  { 94, 40 },  // 93 -> 94
  { 208, 40 },  // 95 -> 208
  { 97, 26 },  // 96 -> 97
  { 99, 28 },  // 98 -> 99
  { 101, 30 },  // 100 -> 101
  { 103, 30 },  // 102 -> 103
  { 105, 28 },  // 104 -> 105
  { 463, 35 },  // 108 -> 463
  { 110, 35 },  // 109 -> 110
  { 112, 42 },  // 111 -> 112
  { 464, 47 },  // 112 -> 464
  { 242, 35 },  // 113 -> 242
  { 465, 35 },  // 114 -> 465
  { 117, 32 },  // 116 -> 117
  { 230, 40 },  // 117 -> 230
  { 119, 33 },  // 118 -> 119
  { 121, 30 },  // 120 -> 121
  { 212, 40 },  // 123 -> 212
  { 466, 40 },  // 125 -> 466
  { 467, 40 },  // 126 -> 467
  { 130, 20 },  // 129 -> 130
  { 134, 30 },  // 133 -> 134
  { 135, 30 },  // 133 -> 135
  { 136, 30 },  // 133 -> 136
  { 196, 30 },  // 133 -> 196
  { 197, 30 },  // 133 -> 197
  { 470, 30 },  // 133 -> 470
  { 471, 30 },  // 133 -> 471
  { 233, 40 },  // 137 -> 233
  { 139, 40 },  // 138 -> 139
  { 141, 40 },  // 140 -> 141
  { 148, 30 },  // 147 -> 148
  { 149, 55 },  // 148 -> 149
  { 153, 16 },  // 152 -> 153
  { 154, 32 },  // 153 -> 154
  { 156, 14 },  // 155 -> 156
  { 157, 36 },  // 156 -> 157
  { 159, 18 },  // 158 -> 159
  { 160, 30 },  // 159 -> 160
  { 162, 15 },  // 161 -> 162
  { 164, 20 },  // 163 -> 164
  { 166, 18 },  // 165 -> 166
  { 168, 22 },  // 167 -> 168
  { 171, 27 },  // 170 -> 171
  { 25, 15 },  // 172 -> 25
  { 35, 15 },  // 173 -> 35
  { 39, 15 },  // 174 -> 39
  { 176, 15 },  // 175 -> 176
  { 468, 30 },  // 176 -> 468
  { 178, 25 },  // 177 -> 178
  { 180, 15 },  // 179 -> 180
  { 181, 30 },  // 180 -> 181
  { 184, 20 },  // 183 -> 184
  { 188, 18 },  // 187 -> 188
  { 189, 27 },  // 188 -> 189
  { 424, 35 },  // 190 -> 424
  { 192, 30 },  // 191 -> 192
  { 469, 35 },  // 193 -> 469
  { 195, 20 },  // 194 -> 195
  { 430, 30 },  // 198 -> 430
  { 429, 30 },  // 200 -> 429
  { 205, 31 },  // 204 -> 205
  { 472, 35 },  // 207 -> 472
  { 210, 23 },  // 209 -> 210
  { 461, 35 },  // 215 -> 461
  { 217, 30 },  // 216 -> 217
  { 219, 38 },  // 218 -> 219
  { 221, 33 },  // 220 -> 221
  { 473, 38 },  // 221 -> 473
  { 224, 25 },  // 223 -> 224
  { 229, 24 },  // 228 -> 229
  { 232, 25 },  // 231 -> 232
  { 474, 45 },  // 233 -> 474
  { 106, 20 },  // 236 -> 106
  { 107, 20 },  // 236 -> 107
  { 237, 20 },  // 236 -> 237
  { 124, 30 },  // 238 -> 124
  { 125, 30 },  // 239 -> 125
  { 126, 30 },  // 240 -> 126
  { 247, 30 },  // 246 -> 247
  { 248, 55 },  // 247 -> 248
  { 253, 16 },  // 252 -> 253
  { 254, 36 },  // 253 -> 254
  { 256, 16 },  // 255 -> 256
  { 257, 36 },  // 256 -> 257
  { 259, 16 },  // 258 -> 259
  { 260, 36 },  // 259 -> 260
  { 262, 18 },  // 261 -> 262
  { 264, 20 },  // 263 -> 264
  { 266, 7 },  // 265 -> 266
  { 268, 7 },  // 265 -> 268
  { 267, 12 },  // 266 -> 267
  { 269, 12 },  // 268 -> 269
  { 271, 14 },  // 270 -> 271
  { 272, 30 },  // 271 -> 272
  { 274, 14 },  // 273 -> 274
  { 275, 30 },  // 274 -> 275
  { 277, 22 },  // 276 -> 277
  { 279, 25 },  // 278 -> 279
  { 281, 20 },  // 280 -> 281
  { 282, 30 },  // 281 -> 282
  { 475, 30 },  // 281 -> 475
  { 284, 22 },  // 283 -> 284
  { 286, 23 },  // 285 -> 286
  { 288, 18 },  // 287 -> 288
  { 289, 36 },  // 288 -> 289
  { 291, 20 },  // 290 -> 291
  { 292, 20 },  // 290 -> 292
  { 294, 20 },  // 293 -> 294
  { 295, 40 },  // 294 -> 295
  { 297, 24 },  // 296 -> 297
  { 183, 15 },  // 298 -> 183
  { 476, 35 },  // 299 -> 476
  { 301, 30 },  // 300 -> 301
  { 305, 32 },  // 304 -> 305
  { 306, 42 },  // 305 -> 306
  { 308, 37 },  // 307 -> 308
  { 310, 26 },  // 309 -> 310
  { 407, 30 },  // 315 -> 407
  { 317, 26 },  // 316 -> 317
  { 319, 30 },  // 318 -> 319
  { 321, 40 },  // 320 -> 321
  { 323, 33 },  // 322 -> 323
  { 326, 32 },  // 325 -> 326
  { 329, 35 },  // 328 -> 329
  { 330, 45 },  // 329 -> 330
  { 332, 32 },  // 331 -> 332
  { 334, 35 },  // 333 -> 334
  { 340, 30 },  // 339 -> 340
  { 342, 30 },  // 341 -> 342
  { 344, 36 },  // 343 -> 344
  { 346, 40 },  // 345 -> 346
  { 348, 40 },  // 347 -> 348
  { 350, 35 },  // 349 -> 350
  { 354, 37 },  // 353 -> 354
  { 356, 37 },  // 355 -> 356
  { 477, 42 },  // 356 -> 477
  { 202, 15 },  // 360 -> 202
  { 362, 30 },  // 361 -> 362
  { 478, 30 },  // 361 -> 478
  { 364, 32 },  // 363 -> 364
  { 365, 44 },  // 364 -> 365
  { 367, 40 },  // 366 -> 367
  { 368, 40 },  // 366 -> 368
  { 372, 30 },  // 371 -> 372
  { 373, 50 },  // 372 -> 373
  { 375, 20 },  // 374 -> 375
  { 376, 45 },  // 375 -> 376
  { 388, 18 },  // 387 -> 388
  { 389, 32 },  // 388 -> 389
  { 391, 14 },  // 390 -> 391
  { 392, 36 },  // 391 -> 392
  { 394, 16 },  // 393 -> 394
  { 395, 36 },  // 394 -> 395
  { 397, 14 },  // 396 -> 397
  { 398, 34 },  // 397 -> 398
  { 400, 15 },  // 399 -> 400
  { 402, 10 },  // 401 -> 402
  { 404, 15 },  // 403 -> 404
  { 405, 30 },  // 404 -> 405
  { 315, 15 },  // 406 -> 315
  { 409, 30 },  // 408 -> 409
  { 411, 30 },  // 410 -> 411
  { 413, 20 },  // 412 -> 413
  { 414, 20 },  // 412 -> 414
  { 416, 21 },  // 415 -> 416
  { 419, 26 },  // 418 -> 419
  { 421, 25 },  // 420 -> 421
  { 423, 30 },  // 422 -> 423
  { 426, 28 },  // 425 -> 426
  { 428, 35 },  // 427 -> 428
  { 432, 38 },  // 431 -> 432
  { 358, 15 },  // 433 -> 358
  { 435, 34 },  // 434 -> 435
  { 437, 33 },  // 436 -> 437
  { 185, 15 },  // 438 -> 185
  { 122, 15 },  // 439 -> 122
  { 113, 15 },  // 440 -> 113
  { 444, 24 },  // 443 -> 444
  { 445, 48 },  // 444 -> 445
  { 143, 15 },  // 446 -> 143
  { 448, 15 },  // 447 -> 448
  { 450, 34 },  // 449 -> 450
  { 452, 40 },  // 451 -> 452
  { 454, 37 },  // 453 -> 454
  { 457, 31 },  // 456 -> 457
  { 226, 15 },  // 458 -> 226
  { 460, 40 },  // 459 -> 460
};

static const DexEntry DEX_TBL[DEX_COUNT + 1] = {
  { "?", 0, 0, 0, 1, 0, R_COMUN, 0x2946, 50, 50, 50, 50, 0 },  // 0: sin usar
  { "BULBASAUR", 0, 0, 1, 1, 0, R_COMUN, 0x3C49, 45, 49, 49, 45, 2 },  // 1 planta
  { "IVYSAUR", 1, 1, 1, 1, 0, R_COMUN, 0x3C49, 60, 62, 63, 60, 2 },  // 2 planta
  { "VENUSAUR", 2, 0, 0, 1, 0, R_COMUN, 0x3C49, 80, 82, 83, 80, 2 },  // 3 planta
  { "CHARMANDER", 0, 2, 1, 1, 0, R_COMUN, 0xEA87, 39, 52, 43, 65, 3 },  // 4 fuego
  { "CHARMELEON", 4, 3, 1, 1, 0, R_COMUN, 0xEA87, 58, 64, 58, 80, 3 },  // 5 fuego
  { "CHARIZARD", 5, 0, 0, 1, 0, R_COMUN, 0xEA87, 78, 84, 78, 100, 3 },  // 6 fuego
  { "SQUIRTLE", 0, 4, 1, 1, 0, R_COMUN, 0x4C98, 44, 48, 65, 43, 1 },  // 7 agua
  { "WARTORTLE", 7, 5, 1, 1, 0, R_COMUN, 0x4C98, 59, 63, 80, 58, 1 },  // 8 agua
  { "BLASTOISE", 8, 0, 0, 1, 0, R_COMUN, 0x4C98, 79, 83, 100, 78, 1 },  // 9 agua
  { "CATERPIE", 0, 6, 1, 1, 0, R_COMUN, 0x7CC4, 45, 30, 35, 45, 2 },  // 10 bicho
  { "METAPOD", 10, 7, 1, 1, 0, R_COMUN, 0x7CC4, 50, 20, 55, 30, 2 },  // 11 bicho
  { "BUTTERFREE", 11, 0, 0, 1, 0, R_COMUN, 0x7CC4, 60, 45, 50, 70, 2 },  // 12 bicho
  { "WEEDLE", 0, 8, 1, 1, 0, R_COMUN, 0x7CC4, 40, 35, 30, 50, 2 },  // 13 bicho
  { "KAKUNA", 13, 9, 1, 1, 0, R_COMUN, 0x7CC4, 45, 25, 50, 35, 2 },  // 14 bicho
  { "BEEDRILL", 14, 0, 0, 1, 0, R_COMUN, 0x7CC4, 65, 90, 40, 75, 2 },  // 15 bicho
  { "PIDGEY", 0, 10, 1, 1, 0, R_COMUN, 0x8C4D, 40, 45, 40, 56, 0 },  // 16 normal
  { "PIDGEOTTO", 16, 11, 1, 1, 0, R_COMUN, 0x8C4D, 63, 60, 55, 71, 0 },  // 17 normal
  { "PIDGEOT", 17, 0, 0, 1, 0, R_COMUN, 0x8C4D, 83, 80, 75, 101, 0 },  // 18 normal
  { "RATTATA", 0, 12, 1, 1, 0, R_COMUN, 0x8C4D, 30, 56, 35, 72, 0 },  // 19 normal
  { "RATICATE", 19, 0, 0, 1, 0, R_COMUN, 0x8C4D, 55, 81, 60, 97, 0 },  // 20 normal
  { "SPEAROW", 0, 13, 1, 1, 0, R_COMUN, 0x8C4D, 40, 60, 30, 70, 0 },  // 21 normal
  { "FEAROW", 21, 0, 0, 1, 0, R_COMUN, 0x8C4D, 65, 90, 65, 100, 0 },  // 22 normal
  { "EKANS", 0, 14, 1, 1, 0, R_COMUN, 0x8A73, 35, 60, 44, 55, 0 },  // 23 veneno
  { "ARBOK", 23, 0, 0, 1, 0, R_COMUN, 0x8A73, 60, 95, 69, 80, 0 },  // 24 veneno
  { "PIKACHU", 172, 15, 1, 1, 0, R_COMUN, 0xBCA1, 35, 55, 40, 90, 0 },  // 25 electrico
  { "RAICHU", 25, 0, 0, 1, 0, R_COMUN, 0xBCA1, 60, 90, 55, 110, 0 },  // 26 electrico
  { "SANDSHREW", 0, 16, 1, 1, 0, R_COMUN, 0xB447, 50, 75, 85, 40, 4 },  // 27 tierra
  { "SANDSLASH", 27, 0, 0, 1, 0, R_COMUN, 0xB447, 75, 100, 110, 65, 4 },  // 28 tierra
  { "NIDORAN H", 0, 17, 1, 1, 0, R_COMUN, 0x8A73, 55, 47, 52, 41, 0 },  // 29 veneno
  { "NIDORINA", 29, 18, 1, 1, 0, R_COMUN, 0x8A73, 70, 62, 67, 56, 0 },  // 30 veneno
  { "NIDOQUEEN", 30, 0, 0, 1, 0, R_COMUN, 0x8A73, 90, 92, 87, 76, 0 },  // 31 veneno
  { "NIDORAN M", 0, 19, 1, 1, 0, R_COMUN, 0x8A73, 46, 57, 40, 50, 0 },  // 32 veneno
  { "NIDORINO", 32, 20, 1, 1, 0, R_COMUN, 0x8A73, 61, 72, 57, 65, 0 },  // 33 veneno
  { "NIDOKING", 33, 0, 0, 1, 0, R_COMUN, 0x8A73, 81, 102, 77, 85, 0 },  // 34 veneno
  { "CLEFAIRY", 173, 21, 1, 1, 0, R_COMUN, 0x8C4D, 70, 45, 48, 35, 0 },  // 35 normal
  { "CLEFABLE", 35, 0, 0, 1, 0, R_COMUN, 0x8C4D, 95, 70, 73, 60, 0 },  // 36 normal
  { "VULPIX", 0, 22, 1, 1, 0, R_COMUN, 0xEA87, 38, 41, 40, 65, 3 },  // 37 fuego
  { "NINETALES", 37, 0, 0, 1, 0, R_COMUN, 0xEA87, 73, 76, 75, 100, 3 },  // 38 fuego
  { "JIGGLYPUFF", 174, 23, 1, 1, 0, R_COMUN, 0x8C4D, 115, 45, 20, 20, 0 },  // 39 normal
  { "WIGGLYTUFF", 39, 0, 0, 1, 0, R_COMUN, 0x8C4D, 140, 70, 45, 45, 0 },  // 40 normal
  { "ZUBAT", 0, 24, 1, 1, 0, R_COMUN, 0x8A73, 40, 45, 35, 55, 0 },  // 41 veneno
  { "GOLBAT", 41, 25, 1, 1, 0, R_COMUN, 0x8A73, 75, 80, 70, 90, 0 },  // 42 veneno
  { "ODDISH", 0, 26, 1, 1, 0, R_COMUN, 0x3C49, 45, 50, 55, 30, 2 },  // 43 planta
  { "GLOOM", 43, 27, 2, 1, 0, R_COMUN, 0x3C49, 60, 65, 70, 40, 2 },  // 44 planta
  { "VILEPLUME", 44, 0, 0, 1, 0, R_COMUN, 0x3C49, 75, 80, 85, 50, 2 },  // 45 planta
  { "PARAS", 0, 29, 1, 1, 0, R_COMUN, 0x7CC4, 35, 70, 55, 25, 2 },  // 46 bicho
  { "PARASECT", 46, 0, 0, 1, 0, R_COMUN, 0x7CC4, 60, 95, 80, 30, 2 },  // 47 bicho
  { "VENONAT", 0, 30, 1, 1, 0, R_COMUN, 0x7CC4, 60, 55, 50, 45, 2 },  // 48 bicho
  { "VENOMOTH", 48, 0, 0, 1, 0, R_COMUN, 0x7CC4, 70, 65, 60, 90, 2 },  // 49 bicho
  { "DIGLETT", 0, 31, 1, 1, 0, R_COMUN, 0xB447, 10, 55, 25, 95, 4 },  // 50 tierra
  { "DUGTRIO", 50, 0, 0, 1, 0, R_COMUN, 0xB447, 35, 100, 50, 120, 4 },  // 51 tierra
  { "MEOWTH", 0, 32, 1, 1, 0, R_COMUN, 0x8C4D, 40, 45, 35, 90, 0 },  // 52 normal
  { "PERSIAN", 52, 0, 0, 1, 0, R_COMUN, 0x8C4D, 65, 70, 60, 115, 0 },  // 53 normal
  { "PSYDUCK", 0, 33, 1, 1, 0, R_COMUN, 0x4C98, 50, 52, 48, 55, 1 },  // 54 agua
  { "GOLDUCK", 54, 0, 0, 1, 0, R_COMUN, 0x4C98, 80, 82, 78, 85, 1 },  // 55 agua
  { "MANKEY", 0, 34, 1, 1, 0, R_COMUN, 0xA2A5, 40, 80, 35, 70, 0 },  // 56 lucha
  { "PRIMEAPE", 56, 0, 0, 1, 0, R_COMUN, 0xA2A5, 65, 105, 60, 95, 0 },  // 57 lucha
  { "GROWLITHE", 0, 35, 1, 1, 0, R_RARO, 0xEA87, 55, 70, 45, 60, 3 },  // 58 fuego
  { "ARCANINE", 58, 0, 0, 1, 0, R_COMUN, 0xEA87, 90, 110, 80, 95, 3 },  // 59 fuego
  { "POLIWAG", 0, 36, 1, 1, 0, R_COMUN, 0x4C98, 40, 50, 40, 90, 1 },  // 60 agua
  { "POLIWHIRL", 60, 37, 2, 1, 0, R_COMUN, 0x4C98, 65, 65, 65, 90, 1 },  // 61 agua
  { "POLIWRATH", 61, 0, 0, 1, 0, R_COMUN, 0x4C98, 90, 95, 95, 70, 1 },  // 62 agua
  { "ABRA", 0, 39, 1, 1, 0, R_COMUN, 0xD28F, 25, 20, 15, 90, 0 },  // 63 psiquico
  { "KADABRA", 63, 40, 1, 1, 0, R_COMUN, 0xD28F, 40, 35, 30, 105, 0 },  // 64 psiquico
  { "ALAKAZAM", 64, 0, 0, 1, 0, R_COMUN, 0xD28F, 55, 50, 45, 120, 0 },  // 65 psiquico
  { "MACHOP", 0, 41, 1, 1, 0, R_COMUN, 0xA2A5, 70, 80, 50, 35, 0 },  // 66 lucha
  { "MACHOKE", 66, 42, 1, 1, 0, R_COMUN, 0xA2A5, 80, 100, 70, 45, 0 },  // 67 lucha
  { "MACHAMP", 67, 0, 0, 1, 0, R_COMUN, 0xA2A5, 90, 130, 80, 55, 0 },  // 68 lucha
  { "BELLSPROUT", 0, 43, 1, 1, 0, R_COMUN, 0x3C49, 50, 75, 35, 40, 2 },  // 69 planta
  { "WEEPINBELL", 69, 44, 1, 1, 0, R_COMUN, 0x3C49, 65, 90, 50, 55, 2 },  // 70 planta
  { "VICTREEBEL", 70, 0, 0, 1, 0, R_COMUN, 0x3C49, 80, 105, 65, 70, 2 },  // 71 planta
  { "TENTACOOL", 0, 45, 1, 1, 0, R_COMUN, 0x4C98, 40, 40, 35, 70, 1 },  // 72 agua
  { "TENTACRUEL", 72, 0, 0, 1, 0, R_COMUN, 0x4C98, 80, 70, 65, 100, 1 },  // 73 agua
  { "GEODUDE", 0, 46, 1, 1, 0, R_COMUN, 0x9407, 40, 80, 100, 20, 4 },  // 74 roca
  { "GRAVELER", 74, 47, 1, 1, 0, R_COMUN, 0x9407, 55, 95, 115, 35, 4 },  // 75 roca
  { "GOLEM", 75, 0, 0, 1, 0, R_COMUN, 0x9407, 80, 120, 130, 45, 4 },  // 76 roca
  { "PONYTA", 0, 48, 1, 1, 0, R_RARO, 0xEA87, 50, 85, 55, 90, 3 },  // 77 fuego
  { "RAPIDASH", 77, 0, 0, 1, 0, R_COMUN, 0xEA87, 65, 100, 70, 105, 3 },  // 78 fuego
  { "SLOWPOKE", 0, 49, 2, 1, 0, R_COMUN, 0x4C98, 90, 65, 65, 15, 1 },  // 79 agua
  { "SLOWBRO", 79, 0, 0, 1, 0, R_COMUN, 0x4C98, 95, 75, 110, 30, 1 },  // 80 agua
  { "MAGNEMITE", 0, 51, 1, 1, 0, R_COMUN, 0xBCA1, 25, 35, 70, 45, 0 },  // 81 electrico
  { "MAGNETON", 81, 52, 1, 1, 0, R_COMUN, 0xBCA1, 50, 60, 95, 70, 0 },  // 82 electrico
  { "FARFETCHD", 0, 0, 0, 1, 0, R_RARO, 0x8C4D, 52, 90, 55, 60, 0 },  // 83 normal
  { "DODUO", 0, 53, 1, 1, 0, R_COMUN, 0x8C4D, 35, 85, 45, 75, 0 },  // 84 normal
  { "DODRIO", 84, 0, 0, 1, 0, R_COMUN, 0x8C4D, 60, 110, 70, 110, 0 },  // 85 normal
  { "SEEL", 0, 54, 1, 1, 0, R_COMUN, 0x4C98, 65, 45, 55, 45, 1 },  // 86 agua
  { "DEWGONG", 86, 0, 0, 1, 0, R_COMUN, 0x4C98, 90, 70, 80, 70, 1 },  // 87 agua
  { "GRIMER", 0, 55, 1, 1, 0, R_RARO, 0x8A73, 80, 80, 50, 25, 0 },  // 88 veneno
  { "MUK", 88, 0, 0, 1, 0, R_COMUN, 0x8A73, 105, 105, 75, 50, 0 },  // 89 veneno
  { "SHELLDER", 0, 56, 1, 1, 0, R_COMUN, 0x4C98, 30, 65, 100, 40, 1 },  // 90 agua
  { "CLOYSTER", 90, 0, 0, 1, 0, R_COMUN, 0x4C98, 50, 95, 180, 70, 1 },  // 91 agua
  { "GASTLY", 0, 57, 1, 1, 0, R_COMUN, 0x6AD3, 30, 35, 30, 80, 0 },  // 92 fantasma
  { "HAUNTER", 92, 58, 1, 1, 0, R_COMUN, 0x6AD3, 45, 50, 45, 95, 0 },  // 93 fantasma
  { "GENGAR", 93, 0, 0, 1, 0, R_COMUN, 0x6AD3, 60, 65, 60, 110, 0 },  // 94 fantasma
  { "ONIX", 0, 59, 1, 1, 0, R_RARO, 0x9407, 35, 45, 160, 70, 4 },  // 95 roca
  { "DROWZEE", 0, 60, 1, 1, 0, R_COMUN, 0xD28F, 60, 48, 45, 42, 0 },  // 96 psiquico
  { "HYPNO", 96, 0, 0, 1, 0, R_COMUN, 0xD28F, 85, 73, 70, 67, 0 },  // 97 psiquico
  { "KRABBY", 0, 61, 1, 1, 0, R_COMUN, 0x4C98, 30, 105, 90, 50, 1 },  // 98 agua
  { "KINGLER", 98, 0, 0, 1, 0, R_COMUN, 0x4C98, 55, 130, 115, 75, 1 },  // 99 agua
  { "VOLTORB", 0, 62, 1, 1, 0, R_COMUN, 0xBCA1, 40, 30, 50, 100, 0 },  // 100 electrico
  { "ELECTRODE", 100, 0, 0, 1, 0, R_COMUN, 0xBCA1, 60, 50, 70, 150, 0 },  // 101 electrico
  { "EXEGGCUTE", 0, 63, 1, 1, 0, R_COMUN, 0x3C49, 60, 40, 80, 40, 2 },  // 102 planta
  { "EXEGGUTOR", 102, 0, 0, 1, 0, R_COMUN, 0x3C49, 95, 95, 85, 55, 2 },  // 103 planta
  { "CUBONE", 0, 64, 1, 1, 0, R_COMUN, 0xB447, 50, 50, 95, 35, 4 },  // 104 tierra
  { "MAROWAK", 104, 0, 0, 1, 0, R_COMUN, 0xB447, 60, 80, 110, 45, 4 },  // 105 tierra
  { "HITMONLEE", 236, 0, 0, 1, 0, R_RARO, 0xA2A5, 50, 120, 53, 87, 0 },  // 106 lucha
  { "HITMONCHAN", 236, 0, 0, 1, 0, R_RARO, 0xA2A5, 50, 105, 79, 76, 0 },  // 107 lucha
  { "LICKITUNG", 0, 65, 1, 1, 0, R_RARO, 0x8C4D, 90, 55, 75, 30, 0 },  // 108 normal
  { "KOFFING", 0, 66, 1, 1, 0, R_COMUN, 0x8A73, 40, 65, 95, 35, 0 },  // 109 veneno
  { "WEEZING", 109, 0, 0, 1, 0, R_COMUN, 0x8A73, 65, 90, 120, 60, 0 },  // 110 veneno
  { "RHYHORN", 0, 67, 1, 1, 0, R_RARO, 0xB447, 80, 85, 95, 25, 4 },  // 111 tierra
  { "RHYDON", 111, 68, 1, 1, 0, R_COMUN, 0xB447, 105, 130, 120, 40, 4 },  // 112 tierra
  { "CHANSEY", 440, 69, 1, 1, 0, R_RARO, 0x8C4D, 250, 5, 5, 50, 0 },  // 113 normal
  { "TANGELA", 0, 70, 1, 1, 0, R_RARO, 0x3C49, 65, 55, 115, 60, 2 },  // 114 planta
  { "KANGASKHAN", 0, 0, 0, 1, 0, R_RARO, 0x8C4D, 105, 95, 80, 90, 0 },  // 115 normal
  { "HORSEA", 0, 71, 1, 1, 0, R_COMUN, 0x4C98, 30, 40, 70, 60, 1 },  // 116 agua
  { "SEADRA", 116, 72, 1, 1, 0, R_COMUN, 0x4C98, 55, 65, 95, 85, 1 },  // 117 agua
  { "GOLDEEN", 0, 73, 1, 1, 0, R_COMUN, 0x4C98, 45, 67, 60, 63, 1 },  // 118 agua
  { "SEAKING", 118, 0, 0, 1, 0, R_COMUN, 0x4C98, 80, 92, 65, 68, 1 },  // 119 agua
  { "STARYU", 0, 74, 1, 1, 0, R_COMUN, 0x4C98, 30, 45, 55, 85, 1 },  // 120 agua
  { "STARMIE", 120, 0, 0, 1, 0, R_COMUN, 0x4C98, 60, 75, 85, 115, 1 },  // 121 agua
  { "MR. MIME", 439, 0, 0, 1, 0, R_RARO, 0xD28F, 40, 45, 65, 90, 0 },  // 122 psiquico
  { "SCYTHER", 0, 75, 1, 1, 0, R_RARO, 0x7CC4, 70, 110, 80, 105, 2 },  // 123 bicho
  { "JYNX", 238, 0, 0, 1, 0, R_RARO, 0x4DB8, 65, 50, 35, 95, 5 },  // 124 hielo
  { "ELECTABUZZ", 239, 76, 1, 1, 0, R_RARO, 0xBCA1, 65, 83, 57, 105, 0 },  // 125 electrico
  { "MAGMAR", 240, 77, 1, 1, 0, R_RARO, 0xEA87, 65, 95, 57, 93, 3 },  // 126 fuego
  { "PINSIR", 0, 0, 0, 1, 0, R_RARO, 0x7CC4, 65, 125, 100, 85, 2 },  // 127 bicho
  { "TAUROS", 0, 0, 0, 1, 0, R_RARO, 0x8C4D, 75, 100, 95, 110, 0 },  // 128 normal
  { "MAGIKARP", 0, 78, 1, 1, 0, R_COMUN, 0x4C98, 20, 10, 55, 80, 1 },  // 129 agua
  { "GYARADOS", 129, 0, 0, 1, 0, R_COMUN, 0x4C98, 95, 125, 79, 81, 1 },  // 130 agua
  { "LAPRAS", 0, 0, 0, 1, 0, R_RARO, 0x4C98, 130, 85, 80, 60, 1 },  // 131 agua
  { "DITTO", 0, 0, 0, 1, 0, R_RARO, 0x8C4D, 48, 48, 48, 48, 0 },  // 132 normal
  { "EEVEE", 0, 79, 7, 1, 0, R_COMUN, 0x8C4D, 55, 55, 50, 55, 0 },  // 133 normal
  { "VAPOREON", 133, 0, 0, 1, 0, R_COMUN, 0x4C98, 130, 65, 60, 65, 1 },  // 134 agua
  { "JOLTEON", 133, 0, 0, 1, 0, R_COMUN, 0xBCA1, 65, 65, 60, 130, 0 },  // 135 electrico
  { "FLAREON", 133, 0, 0, 1, 0, R_COMUN, 0xEA87, 65, 130, 60, 65, 3 },  // 136 fuego
  { "PORYGON", 0, 86, 1, 1, 0, R_RARO, 0x8C4D, 65, 60, 70, 40, 0 },  // 137 normal
  { "OMANYTE", 0, 87, 1, 1, 0, R_RARO, 0x9407, 35, 40, 100, 35, 1 },  // 138 roca
  { "OMASTAR", 138, 0, 0, 1, 0, R_COMUN, 0x9407, 70, 60, 125, 55, 1 },  // 139 roca
  { "KABUTO", 0, 88, 1, 1, 0, R_RARO, 0x9407, 30, 80, 90, 55, 1 },  // 140 roca
  { "KABUTOPS", 140, 0, 0, 1, 0, R_COMUN, 0x9407, 60, 115, 105, 80, 1 },  // 141 roca
  { "AERODACTYL", 0, 0, 0, 1, 0, R_RARO, 0x9407, 80, 105, 65, 130, 4 },  // 142 roca
  { "SNORLAX", 446, 0, 0, 1, 0, R_RARO, 0x8C4D, 160, 110, 65, 30, 0 },  // 143 normal
  { "ARTICUNO", 0, 0, 0, 1, 0, R_LEGENDARIO, 0x4DB8, 90, 85, 100, 85, 5 },  // 144 hielo
  { "ZAPDOS", 0, 0, 0, 1, 0, R_LEGENDARIO, 0xBCA1, 90, 90, 85, 100, 0 },  // 145 electrico
  { "MOLTRES", 0, 0, 0, 1, 0, R_LEGENDARIO, 0xEA87, 90, 100, 90, 90, 3 },  // 146 fuego
  { "DRATINI", 0, 89, 1, 1, 0, R_RARO, 0x5A98, 41, 64, 45, 50, 1 },  // 147 dragon
  { "DRAGONAIR", 147, 90, 1, 1, 0, R_COMUN, 0x5A98, 61, 84, 65, 70, 1 },  // 148 dragon
  { "DRAGONITE", 148, 0, 0, 1, 0, R_COMUN, 0x5A98, 91, 134, 95, 80, 1 },  // 149 dragon
  { "MEWTWO", 0, 0, 0, 1, 0, R_LEGENDARIO, 0xD28F, 106, 110, 90, 130, 0 },  // 150 psiquico
  { "MEW", 0, 0, 0, 1, 0, R_LEGENDARIO, 0xD28F, 100, 100, 100, 100, 0 },  // 151 psiquico
  { "CHIKORITA", 0, 91, 1, 2, 0, R_COMUN, 0x3C49, 45, 49, 65, 45, 2 },  // 152 planta
  { "BAYLEEF", 152, 92, 1, 2, 0, R_RARO, 0x3C49, 60, 62, 80, 60, 2 },  // 153 planta
  { "MEGANIUM", 153, 0, 0, 2, 0, R_RARO, 0x3C49, 80, 82, 100, 80, 2 },  // 154 planta
  { "CYNDAQUIL", 0, 93, 1, 2, 0, R_COMUN, 0xEA87, 39, 52, 43, 65, 3 },  // 155 fuego
  { "QUILAVA", 155, 94, 1, 2, 0, R_RARO, 0xEA87, 58, 64, 58, 80, 3 },  // 156 fuego
  { "TYPHLOSION", 156, 0, 0, 2, 0, R_RARO, 0xEA87, 78, 84, 78, 100, 3 },  // 157 fuego
  { "TOTODILE", 0, 95, 1, 2, 0, R_COMUN, 0x4C98, 50, 65, 64, 43, 1 },  // 158 agua
  { "CROCONAW", 158, 96, 1, 2, 0, R_RARO, 0x4C98, 65, 80, 80, 58, 1 },  // 159 agua
  { "FERALIGATR", 159, 0, 0, 2, 0, R_RARO, 0x4C98, 85, 105, 100, 78, 1 },  // 160 agua
  { "SENTRET", 0, 97, 1, 2, 0, R_COMUN, 0x8C4D, 35, 46, 34, 20, 0 },  // 161 normal
  { "FURRET", 161, 0, 0, 2, 0, R_COMUN, 0x8C4D, 85, 76, 64, 90, 0 },  // 162 normal
  { "HOOTHOOT", 0, 98, 1, 2, 0, R_COMUN, 0x8C4D, 60, 30, 30, 50, 0 },  // 163 normal
  { "NOCTOWL", 163, 0, 0, 2, 0, R_COMUN, 0x8C4D, 100, 50, 50, 70, 0 },  // 164 normal
  { "LEDYBA", 0, 99, 1, 2, 0, R_COMUN, 0x7CC4, 40, 20, 30, 55, 2 },  // 165 bicho
  { "LEDIAN", 165, 0, 0, 2, 0, R_COMUN, 0x7CC4, 55, 35, 50, 85, 2 },  // 166 bicho
  { "SPINARAK", 0, 100, 1, 2, 0, R_COMUN, 0x7CC4, 40, 60, 40, 30, 2 },  // 167 bicho
  { "ARIADOS", 167, 0, 0, 2, 0, R_COMUN, 0x7CC4, 70, 90, 70, 40, 2 },  // 168 bicho
  { "CROBAT", 42, 0, 0, 2, 0, R_RARO, 0x8A73, 85, 90, 80, 130, 0 },  // 169 veneno
  { "CHINCHOU", 0, 101, 1, 2, 0, R_COMUN, 0x4C98, 75, 38, 38, 67, 1 },  // 170 agua
  { "LANTURN", 170, 0, 0, 2, 0, R_COMUN, 0x4C98, 125, 58, 58, 67, 1 },  // 171 agua
  { "PICHU", 0, 102, 1, 2, DEXF_BABY, R_COMUN, 0xBCA1, 20, 40, 15, 60, 0 },  // 172 electrico
  { "CLEFFA", 0, 103, 1, 2, DEXF_BABY, R_COMUN, 0xCB33, 50, 25, 28, 15, 0 },  // 173 hada
  { "IGGLYBUFF", 0, 104, 1, 2, DEXF_BABY, R_COMUN, 0x8C4D, 90, 30, 15, 15, 0 },  // 174 normal
  { "TOGEPI", 0, 105, 1, 2, DEXF_BABY, R_COMUN, 0xCB33, 35, 20, 65, 20, 0 },  // 175 hada
  { "TOGETIC", 175, 106, 1, 2, 0, R_COMUN, 0xCB33, 55, 40, 85, 40, 0 },  // 176 hada
  { "NATU", 0, 107, 1, 2, 0, R_COMUN, 0xD28F, 40, 50, 45, 70, 0 },  // 177 psiquico
  { "XATU", 177, 0, 0, 2, 0, R_COMUN, 0xD28F, 65, 75, 70, 95, 0 },  // 178 psiquico
  { "MAREEP", 0, 108, 1, 2, 0, R_COMUN, 0xBCA1, 55, 40, 40, 35, 0 },  // 179 electrico
  { "FLAAFFY", 179, 109, 1, 2, 0, R_COMUN, 0xBCA1, 70, 55, 55, 45, 0 },  // 180 electrico
  { "AMPHAROS", 180, 0, 0, 2, 0, R_RARO, 0xBCA1, 90, 75, 85, 55, 0 },  // 181 electrico
  { "BELLOSSOM", 44, 0, 0, 2, 0, R_RARO, 0x3C49, 75, 80, 95, 50, 2 },  // 182 planta
  { "MARILL", 298, 110, 1, 2, 0, R_COMUN, 0x4C98, 70, 20, 50, 40, 1 },  // 183 agua
  { "AZUMARILL", 183, 0, 0, 2, 0, R_COMUN, 0x4C98, 100, 50, 80, 50, 1 },  // 184 agua
  { "SUDOWOODO", 438, 0, 0, 2, 0, R_COMUN, 0x9407, 70, 100, 115, 30, 4 },  // 185 roca
  { "POLITOED", 61, 0, 0, 2, 0, R_RARO, 0x4C98, 90, 75, 75, 70, 1 },  // 186 agua
  { "HOPPIP", 0, 111, 1, 2, 0, R_COMUN, 0x3C49, 35, 35, 40, 50, 2 },  // 187 planta
  { "SKIPLOOM", 187, 112, 1, 2, 0, R_COMUN, 0x3C49, 55, 45, 50, 80, 2 },  // 188 planta
  { "JUMPLUFF", 188, 0, 0, 2, 0, R_RARO, 0x3C49, 75, 55, 70, 110, 2 },  // 189 planta
  { "AIPOM", 0, 113, 1, 2, 0, R_RARO, 0x8C4D, 55, 70, 55, 85, 0 },  // 190 normal
  { "SUNKERN", 0, 114, 1, 2, 0, R_COMUN, 0x3C49, 30, 30, 30, 30, 2 },  // 191 planta
  { "SUNFLORA", 191, 0, 0, 2, 0, R_COMUN, 0x3C49, 75, 75, 55, 30, 2 },  // 192 planta
  { "YANMA", 0, 115, 1, 2, 0, R_COMUN, 0x7CC4, 65, 65, 45, 95, 2 },  // 193 bicho
  { "WOOPER", 0, 116, 1, 2, 0, R_COMUN, 0x4C98, 55, 45, 45, 15, 1 },  // 194 agua
  { "QUAGSIRE", 194, 0, 0, 2, 0, R_COMUN, 0x4C98, 95, 85, 85, 35, 1 },  // 195 agua
  { "ESPEON", 133, 0, 0, 2, 0, R_RARO, 0xD28F, 65, 65, 60, 110, 0 },  // 196 psiquico
  { "UMBREON", 133, 0, 0, 2, 0, R_RARO, 0x5A48, 95, 65, 110, 65, 2 },  // 197 siniestro
  { "MURKROW", 0, 117, 1, 2, 0, R_RARO, 0x5A48, 60, 85, 42, 91, 2 },  // 198 siniestro
  { "SLOWKING", 79, 0, 0, 2, 0, R_RARO, 0x4C98, 95, 75, 80, 30, 1 },  // 199 agua
  { "MISDREAVUS", 0, 118, 1, 2, 0, R_RARO, 0x6AD3, 60, 60, 60, 85, 0 },  // 200 fantasma
  { "UNOWN", 0, 0, 0, 2, 0, R_COMUN, 0xD28F, 48, 72, 48, 48, 0 },  // 201 psiquico
  { "WOBBUFFET", 360, 0, 0, 2, 0, R_RARO, 0xD28F, 190, 33, 58, 33, 0 },  // 202 psiquico
  { "GIRAFARIG", 0, 0, 0, 2, 0, R_RARO, 0x8C4D, 70, 80, 65, 85, 0 },  // 203 normal
  { "PINECO", 0, 119, 1, 2, 0, R_COMUN, 0x7CC4, 50, 65, 90, 15, 2 },  // 204 bicho
  { "FORRETRESS", 204, 0, 0, 2, 0, R_COMUN, 0x7CC4, 75, 90, 140, 40, 2 },  // 205 bicho
  { "DUNSPARCE", 0, 0, 0, 2, 0, R_COMUN, 0x8C4D, 100, 70, 70, 45, 0 },  // 206 normal
  { "GLIGAR", 0, 120, 1, 2, 0, R_RARO, 0xB447, 65, 75, 105, 85, 4 },  // 207 tierra
  { "STEELIX", 95, 0, 0, 2, 0, R_RARO, 0x7C53, 75, 85, 200, 30, 4 },  // 208 acero
  { "SNUBBULL", 0, 121, 1, 2, 0, R_COMUN, 0xCB33, 60, 80, 50, 30, 0 },  // 209 hada
  { "GRANBULL", 209, 0, 0, 2, 0, R_COMUN, 0xCB33, 90, 120, 75, 45, 0 },  // 210 hada
  { "QWILFISH", 0, 0, 0, 2, 0, R_RARO, 0x4C98, 65, 95, 85, 85, 1 },  // 211 agua
  { "SCIZOR", 123, 0, 0, 2, 0, R_RARO, 0x7CC4, 70, 130, 100, 65, 2 },  // 212 bicho
  { "SHUCKLE", 0, 0, 0, 2, 0, R_COMUN, 0x7CC4, 20, 10, 230, 5, 2 },  // 213 bicho
  { "HERACROSS", 0, 0, 0, 2, 0, R_RARO, 0x7CC4, 80, 125, 75, 85, 2 },  // 214 bicho
  { "SNEASEL", 0, 122, 1, 2, 0, R_RARO, 0x5A48, 55, 95, 55, 115, 2 },  // 215 siniestro
  { "TEDDIURSA", 0, 123, 1, 2, 0, R_COMUN, 0x8C4D, 60, 80, 50, 40, 0 },  // 216 normal
  { "URSARING", 216, 0, 0, 2, 0, R_RARO, 0x8C4D, 90, 130, 75, 55, 0 },  // 217 normal
  { "SLUGMA", 0, 124, 1, 2, 0, R_COMUN, 0xEA87, 40, 40, 40, 20, 3 },  // 218 fuego
  { "MAGCARGO", 218, 0, 0, 2, 0, R_COMUN, 0xEA87, 60, 50, 120, 30, 3 },  // 219 fuego
  { "SWINUB", 0, 125, 1, 2, 0, R_COMUN, 0x4DB8, 50, 50, 40, 50, 5 },  // 220 hielo
  { "PILOSWINE", 220, 126, 1, 2, 0, R_COMUN, 0x4DB8, 100, 100, 80, 50, 5 },  // 221 hielo
  { "CORSOLA", 0, 0, 0, 2, 0, R_RARO, 0x4C98, 65, 55, 95, 35, 1 },  // 222 agua
  { "REMORAID", 0, 127, 1, 2, 0, R_COMUN, 0x4C98, 35, 65, 35, 65, 1 },  // 223 agua
  { "OCTILLERY", 223, 0, 0, 2, 0, R_COMUN, 0x4C98, 75, 105, 75, 45, 1 },  // 224 agua
  { "DELIBIRD", 0, 0, 0, 2, 0, R_RARO, 0x4DB8, 45, 55, 45, 75, 5 },  // 225 hielo
  { "MANTINE", 458, 0, 0, 2, 0, R_RARO, 0x4C98, 85, 40, 70, 70, 1 },  // 226 agua
  { "SKARMORY", 0, 0, 0, 2, 0, R_RARO, 0x7C53, 65, 80, 140, 70, 4 },  // 227 acero
  { "HOUNDOUR", 0, 128, 1, 2, 0, R_COMUN, 0x5A48, 45, 60, 30, 65, 2 },  // 228 siniestro
  { "HOUNDOOM", 228, 0, 0, 2, 0, R_RARO, 0x5A48, 75, 90, 50, 95, 2 },  // 229 siniestro
  { "KINGDRA", 117, 0, 0, 2, 0, R_RARO, 0x4C98, 75, 95, 95, 85, 1 },  // 230 agua
  { "PHANPY", 0, 129, 1, 2, 0, R_COMUN, 0xB447, 90, 60, 60, 40, 4 },  // 231 tierra
  { "DONPHAN", 231, 0, 0, 2, 0, R_RARO, 0xB447, 90, 120, 120, 50, 4 },  // 232 tierra
  { "PORYGON2", 137, 130, 1, 2, 0, R_RARO, 0x8C4D, 85, 80, 90, 60, 0 },  // 233 normal
  { "STANTLER", 0, 0, 0, 2, 0, R_RARO, 0x8C4D, 73, 95, 62, 85, 0 },  // 234 normal
  { "SMEARGLE", 0, 0, 0, 2, 0, R_RARO, 0x8C4D, 55, 20, 35, 75, 0 },  // 235 normal
  { "TYROGUE", 0, 131, 3, 2, DEXF_BABY, R_RARO, 0xA2A5, 35, 35, 35, 35, 0 },  // 236 lucha
  { "HITMONTOP", 236, 0, 0, 2, 0, R_RARO, 0xA2A5, 50, 95, 95, 70, 0 },  // 237 lucha
  { "SMOOCHUM", 0, 134, 1, 2, DEXF_BABY, R_RARO, 0x4DB8, 45, 30, 15, 65, 5 },  // 238 hielo
  { "ELEKID", 0, 135, 1, 2, DEXF_BABY, R_RARO, 0xBCA1, 45, 63, 37, 95, 0 },  // 239 electrico
  { "MAGBY", 0, 136, 1, 2, DEXF_BABY, R_RARO, 0xEA87, 45, 75, 37, 83, 3 },  // 240 fuego
  { "MILTANK", 0, 0, 0, 2, 0, R_RARO, 0x8C4D, 95, 80, 105, 100, 0 },  // 241 normal
  { "BLISSEY", 113, 0, 0, 2, 0, R_RARO, 0x8C4D, 255, 10, 10, 55, 0 },  // 242 normal
  { "RAIKOU", 0, 0, 0, 2, 0, R_LEGENDARIO, 0xBCA1, 90, 85, 75, 115, 0 },  // 243 electrico
  { "ENTEI", 0, 0, 0, 2, 0, R_LEGENDARIO, 0xEA87, 115, 115, 85, 100, 3 },  // 244 fuego
  { "SUICUNE", 0, 0, 0, 2, 0, R_LEGENDARIO, 0x4C98, 100, 75, 115, 85, 1 },  // 245 agua
  { "LARVITAR", 0, 137, 1, 2, 0, R_RARO, 0x9407, 50, 64, 50, 41, 4 },  // 246 roca
  { "PUPITAR", 246, 138, 1, 2, 0, R_RARO, 0x9407, 70, 84, 70, 51, 4 },  // 247 roca
  { "TYRANITAR", 247, 0, 0, 2, 0, R_RARO, 0x9407, 100, 134, 110, 61, 4 },  // 248 roca
  { "LUGIA", 0, 0, 0, 2, 0, R_LEGENDARIO, 0xD28F, 106, 90, 130, 110, 0 },  // 249 psiquico
  { "HO-OH", 0, 0, 0, 2, 0, R_LEGENDARIO, 0xEA87, 106, 130, 90, 90, 3 },  // 250 fuego
  { "CELEBI", 0, 0, 0, 2, 0, R_LEGENDARIO, 0xD28F, 100, 100, 100, 100, 0 },  // 251 psiquico
  { "TREECKO", 0, 139, 1, 3, 0, R_COMUN, 0x3C49, 40, 45, 35, 70, 2 },  // 252 planta
  { "GROVYLE", 252, 140, 1, 3, 0, R_RARO, 0x3C49, 50, 65, 45, 95, 2 },  // 253 planta
  { "SCEPTILE", 253, 0, 0, 3, 0, R_RARO, 0x3C49, 70, 85, 65, 120, 2 },  // 254 planta
  { "TORCHIC", 0, 141, 1, 3, 0, R_COMUN, 0xEA87, 45, 60, 40, 45, 3 },  // 255 fuego
  { "COMBUSKEN", 255, 142, 1, 3, 0, R_RARO, 0xEA87, 60, 85, 60, 55, 3 },  // 256 fuego
  { "BLAZIKEN", 256, 0, 0, 3, 0, R_RARO, 0xEA87, 80, 120, 70, 80, 3 },  // 257 fuego
  { "MUDKIP", 0, 143, 1, 3, 0, R_COMUN, 0x4C98, 50, 70, 50, 40, 1 },  // 258 agua
  { "MARSHTOMP", 258, 144, 1, 3, 0, R_RARO, 0x4C98, 70, 85, 70, 50, 1 },  // 259 agua
  { "SWAMPERT", 259, 0, 0, 3, 0, R_RARO, 0x4C98, 100, 110, 90, 60, 1 },  // 260 agua
  { "POOCHYENA", 0, 145, 1, 3, 0, R_COMUN, 0x5A48, 35, 55, 35, 35, 2 },  // 261 siniestro
  { "MIGHTYENA", 261, 0, 0, 3, 0, R_COMUN, 0x5A48, 70, 90, 70, 70, 2 },  // 262 siniestro
  { "ZIGZAGOON", 0, 146, 1, 3, 0, R_COMUN, 0x8C4D, 38, 30, 41, 60, 0 },  // 263 normal
  { "LINOONE", 263, 0, 0, 3, 0, R_COMUN, 0x8C4D, 78, 70, 61, 100, 0 },  // 264 normal
  { "WURMPLE", 0, 147, 2, 3, 0, R_COMUN, 0x7CC4, 45, 45, 35, 20, 2 },  // 265 bicho
  { "SILCOON", 265, 149, 1, 3, 0, R_COMUN, 0x7CC4, 50, 35, 55, 15, 2 },  // 266 bicho
  { "BEAUTIFLY", 266, 0, 0, 3, 0, R_RARO, 0x7CC4, 60, 70, 50, 65, 2 },  // 267 bicho
  { "CASCOON", 265, 150, 1, 3, 0, R_COMUN, 0x7CC4, 50, 35, 55, 15, 2 },  // 268 bicho
  { "DUSTOX", 268, 0, 0, 3, 0, R_RARO, 0x7CC4, 60, 50, 70, 65, 2 },  // 269 bicho
  { "LOTAD", 0, 151, 1, 3, 0, R_COMUN, 0x4C98, 40, 30, 30, 30, 1 },  // 270 agua
  { "LOMBRE", 270, 152, 1, 3, 0, R_COMUN, 0x4C98, 60, 50, 50, 50, 1 },  // 271 agua
  { "LUDICOLO", 271, 0, 0, 3, 0, R_RARO, 0x4C98, 80, 70, 70, 70, 1 },  // 272 agua
  { "SEEDOT", 0, 153, 1, 3, 0, R_COMUN, 0x3C49, 40, 40, 50, 30, 2 },  // 273 planta
  { "NUZLEAF", 273, 154, 1, 3, 0, R_COMUN, 0x3C49, 70, 70, 40, 60, 2 },  // 274 planta
  { "SHIFTRY", 274, 0, 0, 3, 0, R_RARO, 0x3C49, 90, 100, 60, 80, 2 },  // 275 planta
  { "TAILLOW", 0, 155, 1, 3, 0, R_COMUN, 0x8C4D, 40, 55, 30, 85, 0 },  // 276 normal
  { "SWELLOW", 276, 0, 0, 3, 0, R_RARO, 0x8C4D, 60, 85, 60, 125, 0 },  // 277 normal
  { "WINGULL", 0, 156, 1, 3, 0, R_COMUN, 0x4C98, 40, 30, 30, 85, 1 },  // 278 agua
  { "PELIPPER", 278, 0, 0, 3, 0, R_RARO, 0x4C98, 60, 50, 100, 65, 1 },  // 279 agua
  { "RALTS", 0, 157, 1, 3, 0, R_COMUN, 0xD28F, 28, 25, 25, 40, 0 },  // 280 psiquico
  { "KIRLIA", 280, 158, 2, 3, 0, R_COMUN, 0xD28F, 38, 35, 35, 50, 0 },  // 281 psiquico
  { "GARDEVOIR", 281, 0, 0, 3, 0, R_RARO, 0xD28F, 68, 65, 65, 80, 0 },  // 282 psiquico
  { "SURSKIT", 0, 160, 1, 3, 0, R_COMUN, 0x7CC4, 40, 30, 32, 65, 2 },  // 283 bicho
  { "MASQUERAIN", 283, 0, 0, 3, 0, R_COMUN, 0x7CC4, 70, 60, 62, 80, 2 },  // 284 bicho
  { "SHROOMISH", 0, 161, 1, 3, 0, R_COMUN, 0x3C49, 60, 40, 60, 35, 2 },  // 285 planta
  { "BRELOOM", 285, 0, 0, 3, 0, R_COMUN, 0x3C49, 60, 130, 80, 70, 2 },  // 286 planta
  { "SLAKOTH", 0, 162, 1, 3, 0, R_COMUN, 0x8C4D, 60, 60, 60, 30, 0 },  // 287 normal
  { "VIGOROTH", 287, 163, 1, 3, 0, R_COMUN, 0x8C4D, 80, 80, 80, 90, 0 },  // 288 normal
  { "SLAKING", 288, 0, 0, 3, 0, R_RARO, 0x8C4D, 150, 160, 100, 100, 0 },  // 289 normal
  { "NINCADA", 0, 164, 2, 3, 0, R_COMUN, 0x7CC4, 31, 45, 90, 40, 2 },  // 290 bicho
  { "NINJASK", 290, 0, 0, 3, 0, R_COMUN, 0x7CC4, 61, 90, 45, 160, 2 },  // 291 bicho
  { "SHEDINJA", 290, 0, 0, 3, 0, R_RARO, 0x7CC4, 1, 90, 45, 40, 2 },  // 292 bicho
  { "WHISMUR", 0, 166, 1, 3, 0, R_COMUN, 0x8C4D, 64, 51, 23, 28, 0 },  // 293 normal
  { "LOUDRED", 293, 167, 1, 3, 0, R_COMUN, 0x8C4D, 84, 71, 43, 48, 0 },  // 294 normal
  { "EXPLOUD", 294, 0, 0, 3, 0, R_RARO, 0x8C4D, 104, 91, 63, 68, 0 },  // 295 normal
  { "MAKUHITA", 0, 168, 1, 3, 0, R_COMUN, 0xA2A5, 72, 60, 30, 25, 0 },  // 296 lucha
  { "HARIYAMA", 296, 0, 0, 3, 0, R_COMUN, 0xA2A5, 144, 120, 60, 50, 0 },  // 297 lucha
  { "AZURILL", 0, 169, 1, 3, DEXF_BABY, R_COMUN, 0x8C4D, 50, 20, 40, 20, 0 },  // 298 normal
  { "NOSEPASS", 0, 170, 1, 3, 0, R_COMUN, 0x9407, 30, 45, 135, 30, 4 },  // 299 roca
  { "SKITTY", 0, 171, 1, 3, 0, R_COMUN, 0x8C4D, 50, 45, 45, 50, 0 },  // 300 normal
  { "DELCATTY", 300, 0, 0, 3, 0, R_RARO, 0x8C4D, 70, 65, 65, 90, 0 },  // 301 normal
  { "SABLEYE", 0, 0, 0, 3, 0, R_RARO, 0x5A48, 50, 75, 75, 50, 2 },  // 302 siniestro
  { "MAWILE", 0, 0, 0, 3, 0, R_RARO, 0x7C53, 50, 85, 85, 50, 4 },  // 303 acero
  { "ARON", 0, 172, 1, 3, 0, R_COMUN, 0x7C53, 50, 70, 100, 30, 4 },  // 304 acero
  { "LAIRON", 304, 173, 1, 3, 0, R_COMUN, 0x7C53, 60, 90, 140, 40, 4 },  // 305 acero
  { "AGGRON", 305, 0, 0, 3, 0, R_RARO, 0x7C53, 70, 110, 180, 50, 4 },  // 306 acero
  { "MEDITITE", 0, 174, 1, 3, 0, R_COMUN, 0xA2A5, 30, 40, 55, 60, 0 },  // 307 lucha
  { "MEDICHAM", 307, 0, 0, 3, 0, R_COMUN, 0xA2A5, 60, 60, 75, 80, 0 },  // 308 lucha
  { "ELECTRIKE", 0, 175, 1, 3, 0, R_COMUN, 0xBCA1, 40, 45, 40, 65, 0 },  // 309 electrico
  { "MANECTRIC", 309, 0, 0, 3, 0, R_RARO, 0xBCA1, 70, 75, 60, 105, 0 },  // 310 electrico
  { "PLUSLE", 0, 0, 0, 3, 0, R_COMUN, 0xBCA1, 60, 50, 40, 95, 0 },  // 311 electrico
  { "MINUN", 0, 0, 0, 3, 0, R_COMUN, 0xBCA1, 60, 40, 50, 95, 0 },  // 312 electrico
  { "VOLBEAT", 0, 0, 0, 3, 0, R_COMUN, 0x7CC4, 65, 73, 75, 85, 2 },  // 313 bicho
  { "ILLUMISE", 0, 0, 0, 3, 0, R_COMUN, 0x7CC4, 65, 47, 75, 85, 2 },  // 314 bicho
  { "ROSELIA", 406, 176, 1, 3, 0, R_COMUN, 0x3C49, 50, 60, 45, 65, 2 },  // 315 planta
  { "GULPIN", 0, 177, 1, 3, 0, R_COMUN, 0x8A73, 70, 43, 53, 40, 0 },  // 316 veneno
  { "SWALOT", 316, 0, 0, 3, 0, R_COMUN, 0x8A73, 100, 73, 83, 55, 0 },  // 317 veneno
  { "CARVANHA", 0, 178, 1, 3, 0, R_COMUN, 0x4C98, 45, 90, 20, 65, 1 },  // 318 agua
  { "SHARPEDO", 318, 0, 0, 3, 0, R_RARO, 0x4C98, 70, 120, 40, 95, 1 },  // 319 agua
  { "WAILMER", 0, 179, 1, 3, 0, R_COMUN, 0x4C98, 130, 70, 35, 60, 1 },  // 320 agua
  { "WAILORD", 320, 0, 0, 3, 0, R_RARO, 0x4C98, 170, 90, 45, 60, 1 },  // 321 agua
  { "NUMEL", 0, 180, 1, 3, 0, R_COMUN, 0xEA87, 60, 60, 40, 35, 3 },  // 322 fuego
  { "CAMERUPT", 322, 0, 0, 3, 0, R_COMUN, 0xEA87, 70, 100, 70, 40, 3 },  // 323 fuego
  { "TORKOAL", 0, 0, 0, 3, 0, R_COMUN, 0xEA87, 70, 85, 140, 20, 3 },  // 324 fuego
  { "SPOINK", 0, 181, 1, 3, 0, R_COMUN, 0xD28F, 60, 25, 35, 60, 0 },  // 325 psiquico
  { "GRUMPIG", 325, 0, 0, 3, 0, R_RARO, 0xD28F, 80, 45, 65, 80, 0 },  // 326 psiquico
  { "SPINDA", 0, 0, 0, 3, 0, R_COMUN, 0x8C4D, 60, 60, 60, 60, 0 },  // 327 normal
  { "TRAPINCH", 0, 182, 1, 3, 0, R_COMUN, 0xB447, 45, 100, 45, 10, 4 },  // 328 tierra
  { "VIBRAVA", 328, 183, 1, 3, 0, R_COMUN, 0xB447, 50, 70, 50, 70, 4 },  // 329 tierra
  { "FLYGON", 329, 0, 0, 3, 0, R_RARO, 0xB447, 80, 100, 80, 100, 4 },  // 330 tierra
  { "CACNEA", 0, 184, 1, 3, 0, R_COMUN, 0x3C49, 50, 85, 40, 35, 2 },  // 331 planta
  { "CACTURNE", 331, 0, 0, 3, 0, R_RARO, 0x3C49, 70, 115, 60, 55, 2 },  // 332 planta
  { "SWABLU", 0, 185, 1, 3, 0, R_COMUN, 0x8C4D, 45, 40, 60, 50, 0 },  // 333 normal
  { "ALTARIA", 333, 0, 0, 3, 0, R_RARO, 0x5A98, 75, 70, 90, 80, 4 },  // 334 dragon
  { "ZANGOOSE", 0, 0, 0, 3, 0, R_COMUN, 0x8C4D, 73, 115, 60, 90, 0 },  // 335 normal
  { "SEVIPER", 0, 0, 0, 3, 0, R_COMUN, 0x8A73, 73, 100, 60, 65, 0 },  // 336 veneno
  { "LUNATONE", 0, 0, 0, 3, 0, R_RARO, 0x9407, 90, 55, 65, 70, 4 },  // 337 roca
  { "SOLROCK", 0, 0, 0, 3, 0, R_RARO, 0x9407, 90, 95, 85, 70, 4 },  // 338 roca
  { "BARBOACH", 0, 186, 1, 3, 0, R_COMUN, 0x4C98, 50, 48, 43, 60, 1 },  // 339 agua
  { "WHISCASH", 339, 0, 0, 3, 0, R_COMUN, 0x4C98, 110, 78, 73, 60, 1 },  // 340 agua
  { "CORPHISH", 0, 187, 1, 3, 0, R_COMUN, 0x4C98, 43, 80, 65, 35, 1 },  // 341 agua
  { "CRAWDAUNT", 341, 0, 0, 3, 0, R_COMUN, 0x4C98, 63, 120, 85, 55, 1 },  // 342 agua
  { "BALTOY", 0, 188, 1, 3, 0, R_COMUN, 0xB447, 40, 40, 55, 55, 4 },  // 343 tierra
  { "CLAYDOL", 343, 0, 0, 3, 0, R_COMUN, 0xB447, 60, 70, 105, 75, 4 },  // 344 tierra
  { "LILEEP", 0, 189, 1, 3, 0, R_RARO, 0x9407, 66, 41, 77, 23, 1 },  // 345 roca
  { "CRADILY", 345, 0, 0, 3, 0, R_RARO, 0x9407, 86, 81, 97, 43, 1 },  // 346 roca
  { "ANORITH", 0, 190, 1, 3, 0, R_RARO, 0x9407, 45, 95, 50, 75, 1 },  // 347 roca
  { "ARMALDO", 347, 0, 0, 3, 0, R_RARO, 0x9407, 75, 125, 100, 45, 1 },  // 348 roca
  { "FEEBAS", 0, 191, 1, 3, 0, R_COMUN, 0x4C98, 20, 15, 20, 80, 1 },  // 349 agua
  { "MILOTIC", 349, 0, 0, 3, 0, R_RARO, 0x4C98, 95, 60, 79, 81, 1 },  // 350 agua
  { "CASTFORM", 0, 0, 0, 3, 0, R_RARO, 0x8C4D, 70, 70, 70, 70, 0 },  // 351 normal
  { "KECLEON", 0, 0, 0, 3, 0, R_COMUN, 0x8C4D, 60, 90, 70, 40, 0 },  // 352 normal
  { "SHUPPET", 0, 192, 1, 3, 0, R_COMUN, 0x6AD3, 44, 75, 35, 45, 0 },  // 353 fantasma
  { "BANETTE", 353, 0, 0, 3, 0, R_RARO, 0x6AD3, 64, 115, 65, 65, 0 },  // 354 fantasma
  { "DUSKULL", 0, 193, 1, 3, 0, R_COMUN, 0x6AD3, 20, 40, 90, 25, 0 },  // 355 fantasma
  { "DUSCLOPS", 355, 194, 1, 3, 0, R_COMUN, 0x6AD3, 40, 70, 130, 25, 0 },  // 356 fantasma
  { "TROPIUS", 0, 0, 0, 3, 0, R_COMUN, 0x3C49, 99, 68, 83, 51, 2 },  // 357 planta
  { "CHIMECHO", 433, 0, 0, 3, 0, R_RARO, 0xD28F, 75, 50, 80, 65, 0 },  // 358 psiquico
  { "ABSOL", 0, 0, 0, 3, 0, R_RARO, 0x5A48, 65, 130, 60, 75, 2 },  // 359 siniestro
  { "WYNAUT", 0, 195, 1, 3, DEXF_BABY, R_RARO, 0xD28F, 95, 23, 48, 23, 0 },  // 360 psiquico
  { "SNORUNT", 0, 196, 2, 3, 0, R_COMUN, 0x4DB8, 50, 50, 50, 50, 5 },  // 361 hielo
  { "GLALIE", 361, 0, 0, 3, 0, R_COMUN, 0x4DB8, 80, 80, 80, 80, 5 },  // 362 hielo
  { "SPHEAL", 0, 198, 1, 3, 0, R_COMUN, 0x4DB8, 70, 40, 50, 25, 5 },  // 363 hielo
  { "SEALEO", 363, 199, 1, 3, 0, R_COMUN, 0x4DB8, 90, 60, 70, 45, 5 },  // 364 hielo
  { "WALREIN", 364, 0, 0, 3, 0, R_RARO, 0x4DB8, 110, 80, 90, 65, 5 },  // 365 hielo
  { "CLAMPERL", 0, 200, 2, 3, 0, R_COMUN, 0x4C98, 35, 64, 85, 32, 1 },  // 366 agua
  { "HUNTAIL", 366, 0, 0, 3, 0, R_RARO, 0x4C98, 55, 104, 105, 52, 1 },  // 367 agua
  { "GOREBYSS", 366, 0, 0, 3, 0, R_RARO, 0x4C98, 55, 84, 105, 52, 1 },  // 368 agua
  { "RELICANTH", 0, 0, 0, 3, 0, R_RARO, 0x4C98, 100, 90, 130, 55, 1 },  // 369 agua
  { "LUVDISC", 0, 0, 0, 3, 0, R_COMUN, 0x4C98, 43, 30, 55, 97, 1 },  // 370 agua
  { "BAGON", 0, 202, 1, 3, 0, R_RARO, 0x5A98, 45, 75, 60, 50, 4 },  // 371 dragon
  { "SHELGON", 371, 203, 1, 3, 0, R_RARO, 0x5A98, 65, 95, 100, 50, 4 },  // 372 dragon
  { "SALAMENCE", 372, 0, 0, 3, 0, R_RARO, 0x5A98, 95, 135, 80, 100, 4 },  // 373 dragon
  { "BELDUM", 0, 204, 1, 3, 0, R_RARO, 0x7C53, 40, 55, 80, 30, 4 },  // 374 acero
  { "METANG", 374, 205, 1, 3, 0, R_RARO, 0x7C53, 60, 75, 100, 50, 4 },  // 375 acero
  { "METAGROSS", 375, 0, 0, 3, 0, R_RARO, 0x7C53, 80, 135, 130, 70, 4 },  // 376 acero
  { "REGIROCK", 0, 0, 0, 3, 0, R_LEGENDARIO, 0x9407, 80, 100, 200, 50, 4 },  // 377 roca
  { "REGICE", 0, 0, 0, 3, 0, R_LEGENDARIO, 0x4DB8, 80, 50, 100, 50, 5 },  // 378 hielo
  { "REGISTEEL", 0, 0, 0, 3, 0, R_LEGENDARIO, 0x7C53, 80, 75, 150, 50, 4 },  // 379 acero
  { "LATIAS", 0, 0, 0, 3, 0, R_LEGENDARIO, 0x5A98, 80, 80, 90, 110, 4 },  // 380 dragon
  { "LATIOS", 0, 0, 0, 3, 0, R_LEGENDARIO, 0x5A98, 80, 90, 80, 110, 4 },  // 381 dragon
  { "KYOGRE", 0, 0, 0, 3, 0, R_LEGENDARIO, 0x4C98, 100, 100, 90, 90, 1 },  // 382 agua
  { "GROUDON", 0, 0, 0, 3, 0, R_LEGENDARIO, 0xB447, 100, 150, 140, 90, 4 },  // 383 tierra
  { "RAYQUAZA", 0, 0, 0, 3, 0, R_LEGENDARIO, 0x5A98, 105, 150, 90, 95, 4 },  // 384 dragon
  { "JIRACHI", 0, 0, 0, 3, 0, R_LEGENDARIO, 0x7C53, 100, 100, 100, 100, 4 },  // 385 acero
  { "DEOXYS", 0, 0, 0, 3, 0, R_LEGENDARIO, 0xD28F, 50, 150, 50, 150, 0 },  // 386 psiquico
  { "TURTWIG", 0, 206, 1, 4, 0, R_COMUN, 0x3C49, 55, 68, 64, 31, 2 },  // 387 planta
  { "GROTLE", 387, 207, 1, 4, 0, R_RARO, 0x3C49, 75, 89, 85, 36, 2 },  // 388 planta
  { "TORTERRA", 388, 0, 0, 4, 0, R_RARO, 0x3C49, 95, 109, 105, 56, 2 },  // 389 planta
  { "CHIMCHAR", 0, 208, 1, 4, 0, R_COMUN, 0xEA87, 44, 58, 44, 61, 3 },  // 390 fuego
  { "MONFERNO", 390, 209, 1, 4, 0, R_RARO, 0xEA87, 64, 78, 52, 81, 3 },  // 391 fuego
  { "INFERNAPE", 391, 0, 0, 4, 0, R_RARO, 0xEA87, 76, 104, 71, 108, 3 },  // 392 fuego
  { "PIPLUP", 0, 210, 1, 4, 0, R_COMUN, 0x4C98, 53, 51, 53, 40, 1 },  // 393 agua
  { "PRINPLUP", 393, 211, 1, 4, 0, R_RARO, 0x4C98, 64, 66, 68, 50, 1 },  // 394 agua
  { "EMPOLEON", 394, 0, 0, 4, 0, R_RARO, 0x4C98, 84, 86, 88, 60, 1 },  // 395 agua
  { "STARLY", 0, 212, 1, 4, 0, R_COMUN, 0x8C4D, 40, 55, 30, 60, 0 },  // 396 normal
  { "STARAVIA", 396, 213, 1, 4, 0, R_COMUN, 0x8C4D, 55, 75, 50, 80, 0 },  // 397 normal
  { "STARAPTOR", 397, 0, 0, 4, 0, R_RARO, 0x8C4D, 85, 120, 70, 100, 0 },  // 398 normal
  { "BIDOOF", 0, 214, 1, 4, 0, R_COMUN, 0x8C4D, 59, 45, 40, 31, 0 },  // 399 normal
  { "BIBAREL", 399, 0, 0, 4, 0, R_COMUN, 0x8C4D, 79, 85, 60, 71, 0 },  // 400 normal
  { "KRICKETOT", 0, 215, 1, 4, 0, R_COMUN, 0x7CC4, 37, 25, 41, 25, 2 },  // 401 bicho
  { "KRICKETUNE", 401, 0, 0, 4, 0, R_RARO, 0x7CC4, 77, 85, 51, 65, 2 },  // 402 bicho
  { "SHINX", 0, 216, 1, 4, 0, R_COMUN, 0xBCA1, 45, 65, 34, 45, 0 },  // 403 electrico
  { "LUXIO", 403, 217, 1, 4, 0, R_COMUN, 0xBCA1, 60, 85, 49, 60, 0 },  // 404 electrico
  { "LUXRAY", 404, 0, 0, 4, 0, R_RARO, 0xBCA1, 80, 120, 79, 70, 0 },  // 405 electrico
  { "BUDEW", 0, 218, 1, 4, DEXF_BABY, R_COMUN, 0x3C49, 40, 30, 35, 55, 2 },  // 406 planta
  { "ROSERADE", 315, 0, 0, 4, 0, R_RARO, 0x3C49, 60, 70, 65, 90, 2 },  // 407 planta
  { "CRANIDOS", 0, 219, 1, 4, 0, R_RARO, 0x9407, 67, 125, 40, 58, 4 },  // 408 roca
  { "RAMPARDOS", 408, 0, 0, 4, 0, R_RARO, 0x9407, 97, 165, 60, 58, 4 },  // 409 roca
  { "SHIELDON", 0, 220, 1, 4, 0, R_RARO, 0x9407, 30, 42, 118, 30, 4 },  // 410 roca
  { "BASTIODON", 410, 0, 0, 4, 0, R_RARO, 0x9407, 60, 52, 168, 30, 4 },  // 411 roca
  { "BURMY", 0, 221, 2, 4, 0, R_COMUN, 0x7CC4, 40, 29, 45, 36, 2 },  // 412 bicho
  { "WORMADAM", 412, 0, 0, 4, 0, R_RARO, 0x7CC4, 60, 59, 85, 36, 2 },  // 413 bicho
  { "MOTHIM", 412, 0, 0, 4, 0, R_RARO, 0x7CC4, 70, 94, 50, 66, 2 },  // 414 bicho
  { "COMBEE", 0, 223, 1, 4, 0, R_COMUN, 0x7CC4, 30, 30, 42, 70, 2 },  // 415 bicho
  { "VESPIQUEN", 415, 0, 0, 4, 0, R_RARO, 0x7CC4, 70, 80, 102, 40, 2 },  // 416 bicho
  { "PACHIRISU", 0, 0, 0, 4, 0, R_COMUN, 0xBCA1, 60, 45, 70, 95, 0 },  // 417 electrico
  { "BUIZEL", 0, 224, 1, 4, 0, R_COMUN, 0x4C98, 55, 65, 35, 85, 1 },  // 418 agua
  { "FLOATZEL", 418, 0, 0, 4, 0, R_COMUN, 0x4C98, 85, 105, 55, 115, 1 },  // 419 agua
  { "CHERUBI", 0, 225, 1, 4, 0, R_COMUN, 0x3C49, 45, 35, 45, 35, 2 },  // 420 planta
  { "CHERRIM", 420, 0, 0, 4, 0, R_COMUN, 0x3C49, 70, 60, 70, 85, 2 },  // 421 planta
  { "SHELLOS", 0, 226, 1, 4, 0, R_COMUN, 0x4C98, 76, 48, 48, 34, 1 },  // 422 agua
  { "GASTRODON", 422, 0, 0, 4, 0, R_COMUN, 0x4C98, 111, 83, 68, 39, 1 },  // 423 agua
  { "AMBIPOM", 190, 0, 0, 4, 0, R_RARO, 0x8C4D, 75, 100, 66, 115, 0 },  // 424 normal
  { "DRIFLOON", 0, 227, 1, 4, 0, R_COMUN, 0x6AD3, 90, 50, 34, 70, 0 },  // 425 fantasma
  { "DRIFBLIM", 425, 0, 0, 4, 0, R_RARO, 0x6AD3, 150, 80, 44, 80, 0 },  // 426 fantasma
  { "BUNEARY", 0, 228, 1, 4, 0, R_COMUN, 0x8C4D, 55, 66, 44, 85, 0 },  // 427 normal
  { "LOPUNNY", 427, 0, 0, 4, 0, R_RARO, 0x8C4D, 65, 76, 84, 105, 0 },  // 428 normal
  { "MISMAGIUS", 200, 0, 0, 4, 0, R_RARO, 0x6AD3, 60, 60, 60, 105, 0 },  // 429 fantasma
  { "HONCHKROW", 198, 0, 0, 4, 0, R_RARO, 0x5A48, 100, 125, 52, 71, 2 },  // 430 siniestro
  { "GLAMEOW", 0, 229, 1, 4, 0, R_COMUN, 0x8C4D, 49, 55, 42, 85, 0 },  // 431 normal
  { "PURUGLY", 431, 0, 0, 4, 0, R_COMUN, 0x8C4D, 71, 82, 64, 112, 0 },  // 432 normal
  { "CHINGLING", 0, 230, 1, 4, DEXF_BABY, R_RARO, 0xD28F, 45, 30, 50, 45, 0 },  // 433 psiquico
  { "STUNKY", 0, 231, 1, 4, 0, R_COMUN, 0x8A73, 63, 63, 47, 74, 0 },  // 434 veneno
  { "SKUNTANK", 434, 0, 0, 4, 0, R_RARO, 0x8A73, 103, 93, 67, 84, 0 },  // 435 veneno
  { "BRONZOR", 0, 232, 1, 4, 0, R_COMUN, 0x7C53, 57, 24, 86, 23, 4 },  // 436 acero
  { "BRONZONG", 436, 0, 0, 4, 0, R_COMUN, 0x7C53, 67, 89, 116, 33, 4 },  // 437 acero
  { "BONSLY", 0, 233, 1, 4, DEXF_BABY, R_COMUN, 0x9407, 50, 80, 95, 10, 4 },  // 438 roca
  { "MIME JR.", 0, 234, 1, 4, DEXF_BABY, R_RARO, 0xD28F, 20, 25, 45, 60, 0 },  // 439 psiquico
  { "HAPPINY", 0, 235, 1, 4, DEXF_BABY, R_RARO, 0x8C4D, 100, 5, 5, 30, 0 },  // 440 normal
  { "CHATOT", 0, 0, 0, 4, 0, R_RARO, 0x8C4D, 76, 65, 45, 91, 0 },  // 441 normal
  { "SPIRITOMB", 0, 0, 0, 4, 0, R_COMUN, 0x6AD3, 50, 92, 108, 35, 0 },  // 442 fantasma
  { "GIBLE", 0, 236, 1, 4, 0, R_RARO, 0x5A98, 58, 70, 45, 42, 4 },  // 443 dragon
  { "GABITE", 443, 237, 1, 4, 0, R_RARO, 0x5A98, 68, 90, 65, 82, 4 },  // 444 dragon
  { "GARCHOMP", 444, 0, 0, 4, 0, R_RARO, 0x5A98, 108, 130, 95, 102, 4 },  // 445 dragon
  { "MUNCHLAX", 0, 238, 1, 4, DEXF_BABY, R_RARO, 0x8C4D, 135, 85, 40, 5, 0 },  // 446 normal
  { "RIOLU", 0, 239, 1, 4, DEXF_BABY, R_RARO, 0xA2A5, 40, 70, 40, 60, 0 },  // 447 lucha
  { "LUCARIO", 447, 0, 0, 4, 0, R_RARO, 0xA2A5, 70, 110, 70, 90, 0 },  // 448 lucha
  { "HIPPOPOTAS", 0, 240, 1, 4, 0, R_COMUN, 0xB447, 68, 72, 78, 32, 4 },  // 449 tierra
  { "HIPPOWDON", 449, 0, 0, 4, 0, R_RARO, 0xB447, 108, 112, 118, 47, 4 },  // 450 tierra
  { "SKORUPI", 0, 241, 1, 4, 0, R_COMUN, 0x8A73, 40, 50, 90, 65, 0 },  // 451 veneno
  { "DRAPION", 451, 0, 0, 4, 0, R_RARO, 0x8A73, 70, 90, 110, 95, 0 },  // 452 veneno
  { "CROAGUNK", 0, 242, 1, 4, 0, R_COMUN, 0x8A73, 48, 61, 40, 50, 0 },  // 453 veneno
  { "TOXICROAK", 453, 0, 0, 4, 0, R_COMUN, 0x8A73, 83, 106, 65, 85, 0 },  // 454 veneno
  { "CARNIVINE", 0, 0, 0, 4, 0, R_COMUN, 0x3C49, 74, 100, 72, 46, 2 },  // 455 planta
  { "FINNEON", 0, 243, 1, 4, 0, R_COMUN, 0x4C98, 49, 49, 56, 66, 1 },  // 456 agua
  { "LUMINEON", 456, 0, 0, 4, 0, R_COMUN, 0x4C98, 69, 69, 76, 91, 1 },  // 457 agua
  { "MANTYKE", 0, 244, 1, 4, DEXF_BABY, R_RARO, 0x4C98, 45, 20, 50, 50, 1 },  // 458 agua
  { "SNOVER", 0, 245, 1, 4, 0, R_COMUN, 0x3C49, 60, 62, 50, 40, 2 },  // 459 planta
  { "ABOMASNOW", 459, 0, 0, 4, 0, R_RARO, 0x3C49, 90, 92, 75, 60, 2 },  // 460 planta
  { "WEAVILE", 215, 0, 0, 4, 0, R_RARO, 0x5A48, 70, 120, 65, 125, 2 },  // 461 siniestro
  { "MAGNEZONE", 82, 0, 0, 4, 0, R_RARO, 0xBCA1, 70, 70, 115, 60, 0 },  // 462 electrico
  { "LICKILICKY", 108, 0, 0, 4, 0, R_RARO, 0x8C4D, 110, 85, 95, 50, 0 },  // 463 normal
  { "RHYPERIOR", 112, 0, 0, 4, 0, R_RARO, 0xB447, 115, 140, 130, 40, 4 },  // 464 tierra
  { "TANGROWTH", 114, 0, 0, 4, 0, R_RARO, 0x3C49, 100, 100, 125, 50, 2 },  // 465 planta
  { "ELECTIVIRE", 125, 0, 0, 4, 0, R_RARO, 0xBCA1, 75, 123, 67, 95, 0 },  // 466 electrico
  { "MAGMORTAR", 126, 0, 0, 4, 0, R_RARO, 0xEA87, 75, 95, 67, 83, 3 },  // 467 fuego
  { "TOGEKISS", 176, 0, 0, 4, 0, R_RARO, 0xCB33, 85, 50, 95, 80, 0 },  // 468 hada
  { "YANMEGA", 193, 0, 0, 4, 0, R_RARO, 0x7CC4, 86, 76, 86, 95, 2 },  // 469 bicho
  { "LEAFEON", 133, 0, 0, 4, 0, R_RARO, 0x3C49, 65, 110, 130, 95, 2 },  // 470 planta
  { "GLACEON", 133, 0, 0, 4, 0, R_RARO, 0x4DB8, 65, 60, 110, 65, 5 },  // 471 hielo
  { "GLISCOR", 207, 0, 0, 4, 0, R_RARO, 0xB447, 75, 95, 125, 95, 4 },  // 472 tierra
  { "MAMOSWINE", 221, 0, 0, 4, 0, R_RARO, 0x4DB8, 110, 130, 80, 80, 5 },  // 473 hielo
  { "PORYGON-Z", 233, 0, 0, 4, 0, R_RARO, 0x8C4D, 85, 80, 70, 90, 0 },  // 474 normal
  { "GALLADE", 281, 0, 0, 4, 0, R_RARO, 0xD28F, 68, 125, 65, 80, 0 },  // 475 psiquico
  { "PROBOPASS", 299, 0, 0, 4, 0, R_RARO, 0x9407, 60, 55, 145, 40, 4 },  // 476 roca
  { "DUSKNOIR", 356, 0, 0, 4, 0, R_RARO, 0x6AD3, 45, 100, 135, 45, 0 },  // 477 fantasma
  { "FROSLASS", 361, 0, 0, 4, 0, R_RARO, 0x4DB8, 70, 80, 70, 110, 5 },  // 478 hielo
  { "ROTOM", 0, 0, 0, 4, 0, R_RARO, 0xBCA1, 50, 50, 77, 91, 0 },  // 479 electrico
  { "UXIE", 0, 0, 0, 4, 0, R_LEGENDARIO, 0xD28F, 75, 75, 130, 95, 0 },  // 480 psiquico
  { "MESPRIT", 0, 0, 0, 4, 0, R_LEGENDARIO, 0xD28F, 80, 105, 105, 80, 0 },  // 481 psiquico
  { "AZELF", 0, 0, 0, 4, 0, R_LEGENDARIO, 0xD28F, 75, 125, 70, 115, 0 },  // 482 psiquico
  { "DIALGA", 0, 0, 0, 4, 0, R_LEGENDARIO, 0x7C53, 100, 120, 120, 90, 4 },  // 483 acero
  { "PALKIA", 0, 0, 0, 4, 0, R_LEGENDARIO, 0x4C98, 90, 120, 100, 100, 1 },  // 484 agua
  { "HEATRAN", 0, 0, 0, 4, 0, R_LEGENDARIO, 0xEA87, 91, 90, 106, 77, 3 },  // 485 fuego
  { "REGIGIGAS", 0, 0, 0, 4, 0, R_LEGENDARIO, 0x8C4D, 110, 160, 110, 100, 0 },  // 486 normal
  { "GIRATINA", 0, 0, 0, 4, 0, R_LEGENDARIO, 0x6AD3, 150, 100, 120, 90, 0 },  // 487 fantasma
  { "CRESSELIA", 0, 0, 0, 4, 0, R_LEGENDARIO, 0xD28F, 120, 70, 110, 85, 0 },  // 488 psiquico
  { "PHIONE", 0, 0, 0, 4, 0, R_LEGENDARIO, 0x4C98, 80, 80, 80, 80, 1 },  // 489 agua
  { "MANAPHY", 0, 0, 0, 4, 0, R_LEGENDARIO, 0x4C98, 100, 100, 100, 100, 1 },  // 490 agua
  { "DARKRAI", 0, 0, 0, 4, 0, R_LEGENDARIO, 0x5A48, 70, 90, 90, 125, 2 },  // 491 siniestro
  { "SHAYMIN", 0, 0, 0, 4, 0, R_LEGENDARIO, 0x3C49, 100, 100, 100, 100, 2 },  // 492 planta
  { "ARCEUS", 0, 0, 0, 4, 0, R_LEGENDARIO, 0x8C4D, 120, 120, 120, 120, 0 },  // 493 normal
};

// generaciones: indice 0 = 'todas' (lo usan el ajuste del huevo y la galeria)
static const uint16_t GEN_FIRST[DEX_MAX_GEN + 1] = { 1, 1, 152, 252, 387 };
static const uint16_t GEN_LAST[DEX_MAX_GEN + 1] = { DEX_COUNT, 151, 251, 386, 493 };
static const char *const GEN_NAME[DEX_MAX_GEN + 1] = { "*", "KANTO", "JOHTO", "HOENN", "SINNOH" };
// iniciales de la primera partida segun la region elegida ('todas' = Kanto)
static const int16_t GEN_STARTERS[DEX_MAX_GEN + 1][3] = {
  { 1, 4, 7 },
  { 1, 4, 7 },  // KANTO
  { 152, 155, 158 },  // JOHTO
  { 252, 255, 258 },  // HOENN
  { 387, 390, 393 },  // SINNOH
};

// el primer huevo de la partida: iniciales clasicos
static const int16_t CLASSIC_DEX[] = { 1, 4, 7, 25, 133 };
#define NUM_CLASSIC_DEX 5
