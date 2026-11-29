#!/usr/bin/env python3
"""Gera imagens PPM simples para testar textura e relevo do planeta."""

import colorsys
import math
from pathlib import Path


LARGURA = 1024
ALTURA = 512
RAIZ_PROJETO = Path(__file__).resolve().parents[1]
PASTA_ASSETS = RAIZ_PROJETO / "assets"


def salvar_ppm(caminho, largura, altura, pixels):
    cabecalho = f"P6\n{largura} {altura}\n255\n".encode("ascii")
    caminho.write_bytes(cabecalho + pixels)


def perto_da_linha(valor, intervalo, tolerancia):
    distancia = valor % intervalo
    return min(distancia, intervalo - distancia) < tolerancia


def gerar_textura_cor():
    pixels = bytearray(LARGURA * ALTURA * 3)
    x_preto = round(0.25 * (LARGURA - 1))
    y_preto = round(0.50 * (ALTURA - 1))

    for y in range(ALTURA):
        v = y / (ALTURA - 1)
        latitude = 90.0 - 180.0 * v
        for x in range(LARGURA):
            u = x / (LARGURA - 1)
            longitude = 360.0 * u
            brilho = 0.58 + 0.24 * math.cos(math.radians(latitude)) ** 2
            matiz = (0.58 + 0.90 * u) % 1.0
            rgb = tuple(round(canal * 255) for canal in colorsys.hsv_to_rgb(matiz, 0.78, brilho))

            meridiano = perto_da_linha(longitude, 30.0, 0.65)
            paralelo = perto_da_linha(latitude, 30.0, 0.65)
            if meridiano or paralelo:
                rgb = (255, 255, 255)
            if y < 32:
                rgb = (255, 255, 255)
            elif y >= ALTURA - 32:
                rgb = (24, 27, 34)

            # Marcador preto centrado em u=0,25 / v=0,5 (lon +90 graus).
            if abs(x - x_preto) <= 10 and abs(y - y_preto) <= 10:
                rgb = (0, 0, 0)

            inicio = (y * LARGURA + x) * 3
            pixels[inicio:inicio + 3] = bytes(rgb)

    # Garante igualdade exata das cores em u=0 e u=1.
    for y in range(ALTURA):
        inicio = y * LARGURA * 3
        pixels[inicio + (LARGURA - 1) * 3:inicio + LARGURA * 3] = pixels[inicio:inicio + 3]

    salvar_ppm(PASTA_ASSETS / "planeta_cor.ppm", LARGURA, ALTURA, pixels)


def gerar_mapa_relevo():
    pixels = bytearray(LARGURA * ALTURA * 3)
    centro_longitude = math.pi / 2.0
    sigma_longitude = math.radians(14.0)
    sigma_latitude = math.radians(16.0)

    for y in range(ALTURA):
        latitude = math.pi / 2.0 - math.pi * y / (ALTURA - 1)
        cos_latitude2 = math.cos(latitude) ** 2
        for x in range(LARGURA):
            longitude = 2.0 * math.pi * x / LARGURA
            diferenca_longitude = math.atan2(
                math.sin(longitude - centro_longitude),
                math.cos(longitude - centro_longitude),
            )
            montanha = math.exp(
                -0.5 * (diferenca_longitude / sigma_longitude) ** 2
                -0.5 * (latitude / sigma_latitude) ** 2
            )
            colinas = 0.18 * (0.5 + 0.5 * math.cos(3.0 * longitude))
            altura = min(1.0, cos_latitude2 * (0.92 * montanha + colinas))
            canal = round(255 * altura)
            inicio = (y * LARGURA + x) * 3
            pixels[inicio:inicio + 3] = bytes((canal, canal, canal))

    salvar_ppm(PASTA_ASSETS / "planeta_relevo.ppm", LARGURA, ALTURA, pixels)


if __name__ == "__main__":
    PASTA_ASSETS.mkdir(parents=True, exist_ok=True)
    gerar_textura_cor()
    gerar_mapa_relevo()
    print(f"Textura de cor criada em: {PASTA_ASSETS / 'planeta_cor.ppm'}")
    print(f"Mapa de relevo criado em: {PASTA_ASSETS / 'planeta_relevo.ppm'}")
