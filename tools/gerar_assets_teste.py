#!/usr/bin/env python3
"""Gera PPMs de teste para o planeta, relevo e Sol."""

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


def gerar_textura_sol():
    pixels = bytearray(LARGURA * ALTURA * 3)

    for y in range(ALTURA):
        latitude = math.pi * y / (ALTURA - 1)
        for x in range(LARGURA - 1):
            longitude = 2.0 * math.pi * x / (LARGURA - 1)

            # Harmônicos inteiros em longitude criam granulação periódica sem emenda.
            granulado = (
                0.50 * math.sin(37.0 * longitude + 19.0 * latitude)
                + 0.30 * math.sin(83.0 * longitude - 31.0 * latitude)
                + 0.20 * math.sin(149.0 * longitude + 53.0 * latitude)
            )
            matiz = 0.075 + 0.035 * (0.5 + 0.5 * math.sin(5.0 * longitude + 3.0 * latitude))
            matiz += 0.012 * granulado
            saturacao = 0.76 + 0.15 * (0.5 + 0.5 * math.sin(11.0 * longitude - 7.0 * latitude))
            brilho = 0.72 + 0.20 * (0.5 + 0.5 * math.sin(23.0 * longitude + 17.0 * latitude))
            brilho = min(1.0, max(0.55, brilho + 0.08 * granulado))
            rgb = tuple(
                round(canal * 255)
                for canal in colorsys.hsv_to_rgb(matiz, saturacao, brilho)
            )
            inicio = (y * LARGURA + x) * 3
            pixels[inicio:inicio + 3] = bytes(rgb)

        inicio = (y * LARGURA) * 3
        final = inicio + (LARGURA - 1) * 3
        pixels[final:final + 3] = pixels[inicio:inicio + 3]

    salvar_ppm(PASTA_ASSETS / "sol_cor.ppm", LARGURA, ALTURA, pixels)


if __name__ == "__main__":
    PASTA_ASSETS.mkdir(parents=True, exist_ok=True)
    gerar_textura_cor()
    gerar_mapa_relevo()
    gerar_textura_sol()
    print(f"Textura de cor criada em: {PASTA_ASSETS / 'planeta_cor.ppm'}")
    print(f"Mapa de relevo criado em: {PASTA_ASSETS / 'planeta_relevo.ppm'}")
    print(f"Textura do Sol criada em: {PASTA_ASSETS / 'sol_cor.ppm'}")
