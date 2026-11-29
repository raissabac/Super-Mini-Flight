#!/usr/bin/env python3
"""Gera assets procedurais para o simulador (PPM P6, 8 bits):

  assets/planeta_cor.ppm     cor do planeta   (2048x1024, equirretangular 2:1)
  assets/planeta_relevo.ppm  mapa de altura   (1024x512,  tons de cinza, oceano = 0)
  assets/sol_cor.ppm         textura do Sol   (1024x512)

Requer Python 3 e numpy
Uso:  python tools/gerar_assets_planeta.py [--saida assets] [--semente 7]
"""
import argparse
import math
from pathlib import Path

import numpy as np

def _hash(ix, iy, iz, semente):
    h = (ix.astype(np.uint32) * np.uint32(374761393)
         + iy.astype(np.uint32) * np.uint32(668265263)
         + iz.astype(np.uint32) * np.uint32(2246822519)
         + np.uint32((semente * 3266489917) % (2 ** 32)))
    h = (h ^ (h >> np.uint32(13))) * np.uint32(1274126177)
    return h ^ (h >> np.uint32(16))


def _fade(t):
    return t * t * t * (t * (t * 6 - 15) + 10)


def ruido(x, y, z, semente=0):
    xi, yi, zi = np.floor(x), np.floor(y), np.floor(z)
    xf, yf, zf = x - xi, y - yi, z - zi
    xi, yi, zi = xi.astype(np.int64), yi.astype(np.int64), zi.astype(np.int64)
    u, v, w = _fade(xf), _fade(yf), _fade(zf)
    total = 0.0
    for dx in (0, 1):
        for dy in (0, 1):
            for dz in (0, 1):
                h = _hash(xi + dx, yi + dy, zi + dz, semente)
                gx = (h & np.uint32(255)) / 127.5 - 1.0
                gy = ((h >> np.uint32(8)) & np.uint32(255)) / 127.5 - 1.0
                gz = ((h >> np.uint32(16)) & np.uint32(255)) / 127.5 - 1.0
                d = gx * (xf - dx) + gy * (yf - dy) + gz * (zf - dz)
                peso = (u if dx else 1 - u) * (v if dy else 1 - v) * (w if dz else 1 - w)
                total = total + d * peso
    return np.clip(total * 1.15, -1.0, 1.0)


def fbm(p, freq, oitavas, semente, crista=False):
    x, y, z = p
    soma, amp, norma = 0.0, 1.0, 0.0
    for k in range(oitavas):
        n = ruido(x * freq, y * freq, z * freq, semente + 17 * k)
        if crista:
            # modulo suavizado: cristas arredondadas (sem "quinas" de declive infinito)
            n = 1.0 - (np.sqrt(n * n + 0.02) - math.sqrt(0.02))
            n = n * n
        soma = soma + amp * n
        norma += amp
        freq *= 2.0
        amp *= 0.5
    return soma / norma


def suave(a, b, x):
    t = np.clip((x - a) / (b - a), 0.0, 1.0)
    return t * t * (3.0 - 2.0 * t)


def misturar(a, b, t):
    t = t[..., None]
    return a * (1.0 - t) + b * t



def direcao(lon, lat):
    return (np.cos(lat) * np.cos(lon), np.sin(lat), np.cos(lat) * np.sin(lon))


def dir_const(lon_graus, lat_graus):
    lo, la = math.radians(lon_graus), math.radians(lat_graus)
    return (math.cos(la) * math.cos(lo), math.sin(la), math.cos(la) * math.sin(lo))


def angulo(d, centro):
    c = d[0] * centro[0] + d[1] * centro[1] + d[2] * centro[2]
    return np.arccos(np.clip(c, -1.0, 1.0))


VULCAO = dir_const(90.0, 0.0)     # ilha do vulcao: direcao +Z, equador (u=0,25; v=0,5)
MESA = dir_const(270.0, -20.0)    # mesa de arenito: planalto de bordas ingremes



class Terreno:
    def __init__(self, semente, nivel_do_mar):
        self.s = semente
        self.mar = nivel_do_mar

    def continente(self, d):
        w = [0.30 * ruido(d[0] * 2.1 + 3.1 * k, d[1] * 2.1 - 1.7 * k, d[2] * 2.1 + 5.3 * k, self.s + 100 + k)
             for k in range(3)]
        p = (d[0] * 1.25 + w[0], d[1] * 1.25 + w[1], d[2] * 1.25 + w[2])
        return fbm(p, 1.0, 5, self.s)

    def calcular(self, lon, lat):
        d = direcao(lon, lat)
        terra = self.continente(d) - self.mar
        a_v, a_m = angulo(d, VULCAO), angulo(d, MESA)
        irr_v = 1.0 + 0.40 * fbm(d, 9.0, 3, self.s + 500)
        irr_m = 1.0 + 0.40 * fbm(d, 7.0, 3, self.s + 520)
        a_v_irr, a_m_irr = a_v * irr_v, a_m * irr_m
        terra = np.maximum(terra, 0.32 * (1.0 - suave(0.03, 0.22, a_v_irr)))
        terra = np.maximum(terra, 0.32 * (1.0 - suave(0.05, 0.26, a_m_irr)))

        interior = np.clip(terra / 0.22, 0.0, 1.0)
        mascara = suave(-0.05, 0.35, fbm(d, 2.3, 3, self.s + 40))
        cordilheira = fbm(d, 4.5, 4, self.s + 60, crista=True)
        colinas = 0.5 + 0.5 * fbm(d, 10.0, 3, self.s + 80)
        h = 0.05 + 0.18 * interior ** 0.8 + 0.12 * colinas * interior + 0.85 * mascara * cordilheira * interior
        h = h * suave(0.0, 0.05, terra)          

        cone = np.clip(1.0 - a_v * (1.0 + 0.12 * (irr_v - 1.0)) / 0.11, 0.0, 1.0) ** 1.3
        planalto = 0.52 * (1.0 - suave(0.09, 0.16, a_m_irr))
        h = np.maximum(h, cone * suave(0.0, 0.06, terra))
        h = np.maximum(h, planalto * (terra > 0))

        h = h * (1.0 - suave(math.radians(76), math.radians(88), np.abs(lat)))
        return dict(h=np.clip(h, 0.0, 1.0), terra=terra, d=d, a_v=a_v, a_m=a_m_irr, interior=interior)


def cor_planeta(t, lat, semente):
    h, terra, d = t["h"], t["terra"], t["d"]
    # ---- oceano
    prof = np.clip(-terra / 0.16, 0.0, 1.0) ** 0.8
    raso, fundo = np.array([60, 178, 196.0]), np.array([6, 24, 82.0])
    cor = misturar(raso, fundo, prof)
    # ---- biomas de terra
    alt = h
    temp = np.cos(lat) ** 1.2 - 0.45 * alt
    umid = 0.62 + 0.55 * fbm(d, 3.0, 4, semente + 200)
    umid = umid - 0.30 * np.exp(-(((np.abs(lat) - math.radians(24)) / math.radians(10)) ** 2))
    umid = umid + 0.25 * np.exp(-((lat / math.radians(10)) ** 2))
    deserto, savana = np.array([214, 178, 110.0]), np.array([168, 158, 78.0])
    campo, floresta = np.array([98, 150, 62.0]), np.array([28, 98, 46.0])
    tundra, rocha, neve = np.array([150, 150, 122.0]), np.array([118, 106, 96.0]), np.array([246, 249, 255.0])
    seco = misturar(deserto, savana, suave(0.25, 0.45, umid))
    umido = misturar(campo, floresta, suave(0.45, 0.72, umid))
    bio = misturar(seco, umido, suave(0.40, 0.56, umid))
    bio = misturar(bio, np.broadcast_to(tundra, bio.shape), 1.0 - suave(0.22, 0.50, temp))
    bio = misturar(bio, np.broadcast_to(rocha, bio.shape), suave(0.34, 0.60, alt))
    ruido_neve = 0.12 * fbm(d, 14.0, 3, semente + 300)
    bio = misturar(bio, np.broadcast_to(neve, bio.shape), suave(0.70, 0.84, alt + ruido_neve))
    praia = (1.0 - suave(0.0, 0.035, h)) * (terra > 0)
    bio = misturar(bio, np.broadcast_to(np.array([226, 208, 150.0]), bio.shape), praia * 0.9)
    # ---- mesa de arenito: camadas vermelhas
    faixas = 0.5 + 0.5 * np.sin(h * 140.0)
    arenito = misturar(np.array([176, 78, 44.0]), np.array([222, 140, 82.0]), faixas)
    mesa = (1.0 - suave(0.10, 0.165, t["a_m"])) * (terra > 0)
    bio = misturar(bio, arenito, mesa)
    # ---- vulcao
    lava = 1.0 - suave(0.010, 0.020, t["a_v"])
    bio = misturar(bio, np.broadcast_to(np.array([255, 90, 20.0]), bio.shape), lava)
    # ---- juncao terra/oceano
    cor = misturar(cor, bio, (terra > 0).astype(float))
    # ---- calotas polares
    limite = math.radians(71) + math.radians(7) * fbm(d, 4.0, 3, semente + 400)
    gelo = suave(0.0, math.radians(5), np.abs(lat) - limite)
    cor = misturar(cor, np.broadcast_to(np.array([236, 245, 255.0]), cor.shape), gelo)
    # ---- detalhe fino
    detalhe = 0.88 + 0.24 * (0.5 + 0.5 * fbm(d, 70.0, 3, semente + 500))
    return np.clip(cor * detalhe[..., None], 0, 255)


def cor_sol(lon, lat, semente):
    d = direcao(lon, lat)
    gran = 0.5 + 0.5 * fbm(d, 14.0, 4, semente + 10)
    fino = 0.5 + 0.5 * fbm(d, 60.0, 3, semente + 20)
    t = np.clip(0.55 * gran + 0.35 * fino + 0.10, 0.0, 1.0)
    c0, c1, c2, c3 = (np.array(c, float) for c in ((205, 75, 8), (255, 140, 15), (255, 214, 60), (255, 246, 205)))
    cor = np.where(t[..., None] < 0.45, misturar(c0, c1, suave(0.15, 0.45, t)),
          np.where(t[..., None] < 0.75, misturar(c1, c2, suave(0.45, 0.75, t)), misturar(c2, c3, suave(0.75, 1.0, t))))
    # manchas solares em baixas latitudes
    m = fbm(d, 3.2, 3, semente + 30) * np.exp(-((lat / 0.6) ** 2))
    pen, umb = suave(0.14, 0.26, m), suave(0.22, 0.34, m)
    cor = misturar(cor, cor * 0.55, pen)
    cor = misturar(cor, np.broadcast_to(np.array([95, 32, 0.0]), cor.shape), umb * 0.8)
    return np.clip(cor, 0, 255)


def por_blocos(func, largura, altura, lon_de, lat_de, bloco=64):
    """Avalia func(lon2d, lat2d) em blocos de linhas e junta o resultado."""
    partes = []
    xs = np.arange(largura)
    for y0 in range(0, altura, bloco):
        ys = np.arange(y0, min(y0 + bloco, altura))
        lon = lon_de(xs)[None, :] * np.ones((len(ys), 1))
        lat = lat_de(ys)[:, None] * np.ones((1, largura))
        partes.append(func(lon, lat))
    return np.concatenate(partes, axis=0)


def salvar_ppm(caminho, rgb):
    altura, largura = rgb.shape[:2]
    caminho.write_bytes(f"P6\n{largura} {altura}\n255\n".encode("ascii") + rgb.astype(np.uint8).tobytes())
    print(f"  {caminho}  {largura}x{altura}  {caminho.stat().st_size / 1e6:.1f} MB")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--saida", default=str(Path(__file__).resolve().parents[1] / "assets"))
    ap.add_argument("--semente", type=int, default=7)
    a = ap.parse_args()
    saida = Path(a.saida)
    saida.mkdir(parents=True, exist_ok=True)

    # nivel do mar: ~38% de terra firme
    grade = Terreno(a.semente, 0.0)
    amostra = por_blocos(lambda lo, la: grade.continente(direcao(lo, la)), 256, 128,
                         lambda x: 2 * math.pi * (x + .5) / 256, lambda y: math.pi / 2 - math.pi * (y + .5) / 128)
    mar = float(np.quantile(amostra, 0.62))
    terreno = Terreno(a.semente, mar)
    print(f"nivel do mar = {mar:.3f}")

    # --- relevo: pixel (i, j) em u = i/W e v = j/(H-1), a mesma convencao de MapaAltura
    W, H = 1024, 512
    h = por_blocos(lambda lo, la: terreno.calcular(lo, la)["h"], W, H,
                   lambda x: 2 * math.pi * x / W, lambda y: math.pi / 2 - math.pi * y / (H - 1))
    # suavizacao leve [1 2 1]/4 (longitude com wrap): a malha do simulador tem menos
    # divisoes que esta imagem; sem isto o relevo fino serrilha e os declives ficam extremos
    for _ in range(2):
        h = 0.25 * np.roll(h, 1, axis=1) + 0.5 * h + 0.25 * np.roll(h, -1, axis=1)
        h[1:-1] = 0.25 * h[:-2] + 0.5 * h[1:-1] + 0.25 * h[2:]
    h[0, :] = 0.0
    h[-1, :] = 0.0
    img = np.round(np.clip(h, 0.0, 1.0) * 255).astype(np.uint8)
    salvar_ppm(saida / "planeta_relevo.ppm", np.repeat(img[..., None], 3, axis=2))

    # --- cor: centros de pixel (convencao do OpenGL)
    W2, H2 = 2048, 1024
    def f_cor(lo, la):
        return cor_planeta(terreno.calcular(lo, la), la, a.semente)
    cor = por_blocos(f_cor, W2, H2, lambda x: 2 * math.pi * (x + .5) / W2,
                     lambda y: math.pi / 2 - math.pi * (y + .5) / H2, bloco=32)
    salvar_ppm(saida / "planeta_cor.ppm", cor)

    # --- Sol
    W3, H3 = 1024, 512
    sol = por_blocos(lambda lo, la: cor_sol(lo, la, a.semente), W3, H3,
                     lambda x: 2 * math.pi * (x + .5) / W3, lambda y: math.pi / 2 - math.pi * (y + .5) / H3, bloco=32)
    salvar_ppm(saida / "sol_cor.ppm", sol)


if __name__ == "__main__":
    main()
