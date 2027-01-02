"""Concha mineral do Cais: modelo original, feito só por este código. Uso: python3 gerar.py [pasta de saída]

Escreve concha-do-cais.glb. Precisa de numpy, Pillow e g++ (para a oclusão). Mesma entrada, mesma malha.
Unidades em metros, Z para cima e a boca virada para -Y; na exportação vira a convenção do glTF (Y para cima, frente em +Z).
"""
import io, json, pathlib, struct, subprocess, sys, tempfile
import numpy as np
from PIL import Image

AQUI = pathlib.Path(__file__).resolve().parent
TAM = 2048          # lado do atlas de cor; relevo e superfície saem com a metade
TAU = 2 * np.pi
lerp = lambda a, b, t: a + (b - a) * t
def passo(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def cor(*c): return np.array(c, float)
def mistura(a, b, t): return a + (b - a) * np.asarray(t)[..., None]
def unit(v): return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-12)

# ---------------------------------------------------------------- ruído
def _sorte(i, j, k, s):
    h = (i.astype(np.int64) * 374761393 + j.astype(np.int64) * 668265263 + k.astype(np.int64) * 2147483647 + int(s) * 1274126177) & 0xffffffff
    h = ((h ^ (h >> 13)) * 1274126177) & 0xffffffff
    return ((h ^ (h >> 16)) & 0xffff) / 65535.
def ruido(p, s=0):
    """Ruído de valor em 3D, de -1 a 1."""
    i = np.floor(p).astype(np.int64); f = p - i; f = f * f * f * (f * (f * 6 - 15) + 10); r = 0
    for a in (0, 1):
        for b in (0, 1):
            for c in (0, 1):
                w = (f[..., 0] if a else 1 - f[..., 0]) * (f[..., 1] if b else 1 - f[..., 1]) * (f[..., 2] if c else 1 - f[..., 2])
                r = r + w * _sorte(i[..., 0] + a, i[..., 1] + b, i[..., 2] + c, s)
    return r * 2 - 1
def nuvem(p, s=0, oitavas=4):
    r, a = 0, .5
    for o in range(oitavas): r = r + a * ruido(p * 2. ** o + 17.3 * o, s + o); a *= .5
    return r
def xyz(*c): return np.stack(np.broadcast_arrays(*c), -1).astype(float)

# ---------------------------------------------------------------- peças
class Peca:
    """Malha em grade com um retângulo no atlas. ponto(u,v) é a forma; relevo(u,v) só entra no mapa de relevo."""
    def __init__(s, nome, grupo, ret, u, v, uv, ponto, relevo, pele, vira=False, seguro=lambda u, v: (u, v)):
        s.nome, s.grupo, s.ret, s.ponto, s.relevo, s.pele, s.vira, s.seguro = nome, grupo, ret, ponto, relevo, pele, vira, seguro
        U, V = uv(*np.meshgrid(u, v, indexing="ij"))
        s.uv = np.stack([U, V], -1); s.p = ponto(U, V); a, b = s.p.shape[:2]
        n = np.arange(a * b).reshape(a, b)
        q = [n[:-1, :-1], n[1:, :-1], n[1:, 1:], n[:-1, 1:]]
        t = np.concatenate([np.stack([q[0], q[1], q[2]], -1).reshape(-1, 3), np.stack([q[0], q[2], q[3]], -1).reshape(-1, 3)])
        if vira: t = t[:, ::-1]
        P = s.p.reshape(-1, 3)
        area = np.linalg.norm(np.cross(P[t[:, 1]] - P[t[:, 0]], P[t[:, 2]] - P[t[:, 0]]), axis=1)
        s.t = t[area > 1e-9]
    def quadro(s, U, V, com_relevo=False):
        """Tangente, bitangente e normal de quem usa o atlas. A bitangente aponta para cima na imagem."""
        e = 1e-3; U, V = s.seguro(U, V)
        def f(a, b):
            p = s.ponto(a, b)
            return p + s.relevo(a, b)[..., None] * N0 if com_relevo else p
        if com_relevo: N0 = s.quadro(U, V)[2]; e = .6 / (TAM / 2 * (s.ret[2] - s.ret[0]) / 16)
        du, dv = f(U + e, V) - f(U - e, V), f(U, V + e) - f(U, V - e)
        n = unit(np.cross(du, dv)) * (-1 if s.vira else 1)
        t = unit(du - n * (du * n).sum(-1, keepdims=True))
        b = np.cross(n, t); lado = np.sign((b * -dv).sum(-1, keepdims=True)); lado[lado == 0] = 1
        return t, b * lado, n, lado

def gira(p, rx=0., rz=0.):
    c, s = np.cos(rx), np.sin(rx); x, y, z = p[..., 0], p[..., 1] * c - p[..., 2] * s, p[..., 1] * s + p[..., 2] * c
    c, s = np.cos(rz), np.sin(rz); return np.stack([x * c - y * s, x * s + y * c, z], -1)

MARFIM, OSSO, SULCO = cor(.80, .76, .72), cor(.86, .70, .47), cor(.20, .135, .085)
def nacar(p, s):
    """Madrepérola pintada: rosa, verde-água e lilás, com pouca saturação."""
    h = nuvem(p * 2.3, 40 + s, 3) * 2.2 + p[..., 0] * 1.3
    return xyz(.5 + .5 * np.cos(TAU * h), .5 + .5 * np.cos(TAU * (h + .36)), .5 + .5 * np.cos(TAU * (h + .62)))

def valva(nome, grupo, ret_cima, ret_baixo, larg, fundo, alto, lugar, rx, rz, semente, setores, aneis):
    """Uma lâmina de concha: campo de altura sobre o plano, com a borda ondulada, em cima e embaixo."""
    centro = np.array([0., fundo * .22]); lado = max(larg, fundo) * .62; s = semente
    def borda(a):
        ca, sa = np.cos(a), np.sin(a)
        # distância do umbo até a elipse, e por cima dela os lóbulos
        A = (ca / (larg / 2)) ** 2 + (sa / (fundo / 2)) ** 2; B = 2 * centro[1] * sa / (fundo / 2) ** 2; C = (centro[1] / (fundo / 2)) ** 2 - 1
        r = (-B + np.sqrt(B * B - 4 * A * C)) / (2 * A); frente = .35 + .65 * passo(-.9, .5, -sa)
        return r * (1 + frente * (.055 * np.sin(5 * a + s) + .050 * np.sin(8 * a + 2.1 * s) + .034 * np.sin(13 * a + s * .7) + .018 * np.sin(23 * a + s * 1.9)))
    def polar(x, y):
        a = np.arctan2(y - centro[1], x - centro[0]); d = np.hypot(x - centro[0], y - centro[1]); return a, d / borda(a)
    def anel(a, r):
        """Linhas de crescimento, tortas como as de uma ostra. Parte inteira = lâmina, fração = onde está nela."""
        k = r + .030 * np.sin(5 * a + s) * r + .022 * nuvem(xyz(np.cos(a) * 1.7, np.sin(a) * 1.7, r * 2), s + 3, 3)
        return np.maximum(k, 0) * 3.3
    def gomo(a, r):
        """Gomos largos em leque: 1 na crista, 0 no vale. É o que dá o pano dobrado das conchas em docs/arte."""
        return 1 - np.abs(np.sin(5.5 * a + s + .35 * np.sin(3 * a + s) + .25 * r)) ** 1.5
    def altura(x, y):
        a, r = polar(x, y); r1 = np.minimum(r, 1.)
        z = alto * (1 - r1 ** 2.1)
        frente = .35 + .65 * passo(-.9, .5, -np.sin(a))
        z = z + r1 ** 3.2 * frente * lado / .9 * (.050 * np.sin(5 * a + s + .5) + .045 * np.sin(8 * a + 2.1 * s + .4) + .030 * np.sin(13 * a + .7 * s + .3))
        return z + .075 * lado * (gomo(a, r1) - .5) * passo(.12, .7, r1) * (.5 + .5 * frente) + .016 * nuvem(xyz(x, y, 0) * 3.1, s + 9, 3)
    def espessura(r): return lerp(.050, .030, np.clip(r, 0, 1)) * (1 - passo(.94, 1., r)) + .004
    def plano(U, V): return (U - .5) * 2 * lado, (.5 - V) * 2 * lado
    def mundo(x, y, z): return gira(xyz(x, y, z), rx, rz) + lugar
    def cima(U, V):
        x, y = plano(U, V); return mundo(x, y, altura(x, y))
    def baixo(U, V):
        x, y = plano(U, V); _, r = polar(x, y); return mundo(x, y, altura(x, y) - espessura(r))
    def disco(a, r):
        b = borda(a) * r; x, y = centro[0] + np.cos(a) * b, centro[1] + np.sin(a) * b
        return .5 + x / (2 * lado), .5 - y / (2 * lado)
    def relevo(U, V):
        x, y = plano(U, V); a, r = polar(x, y); k = anel(a, r); fr = k - np.floor(k); fino = k * 4 - np.floor(k * 4)
        estria = np.sin(a * 46 + 3 * nuvem(xyz(x, y, 1) * 5, s, 2))
        return (.0045 * (1 - fr) * passo(0, .10, fr) * passo(.1, .3, r) - .0016 * fino * passo(.1, .3, r) + .0012 * estria * passo(.15, .6, r) + .0035 * nuvem(xyz(x, y, 2) * 22, s + 5, 3)) 
    def pele(U, V, baixo_=False):
        x, y = plano(U, V); a, r = polar(x, y); k = anel(a, r); lam = np.floor(k); fr = k - lam; q = xyz(x, y, 0)
        pincel = nuvem(xyz(a * 9, r * 2.2, 3.), s + 21, 3)                       # pinceladas no sentido do crescimento
        brilho = nacar(q + lam[..., None] * .13, s)
        zona = passo(-.25, .35, nuvem(q * 2.6, s + 51, 3)) * (1 - passo(.55, .95, fr))      # onde o nácar está exposto
        c = mistura(cor(.60, .50, .39), cor(.74, .68, .60), np.clip(.5 + pincel, 0, 1)); c = mistura(c, MARFIM * (.62 + .46 * brilho), zona * .85)
        c = c * (1 + .34 * pincel + .22 * nuvem(q * 9, s + 8, 3))[..., None]
        tom = _sorte(lam, lam * 0 + s, lam * 0, 77); c = c * (.80 + .28 * tom)[..., None]
        c = mistura(c, OSSO * 1.04, passo(.70, .97, fr) * passo(.1, .35, r) * .75)    # beira clara de cada lâmina
        c = mistura(c, SULCO, np.exp(-(fr / .07) ** 2) * passo(.1, .25, r) * .42)      # sombra logo depois da beira
        estria = np.sin(a * 46 + 3 * nuvem(xyz(x, y, 1) * 5, s, 2)); c = mistura(c, cor(.34, .26, .18), passo(.45, 1., estria) * passo(.2, .5, r) * .16); g = gomo(a, r) * passo(.1, .5, r)
        c = mistura(c * (.66 + .50 * g)[..., None], MARFIM * (.70 + .55 * brilho), passo(.45, .95, g) * .55)
        c = mistura(c, cor(.36, .27, .18), passo(-.1, .8, nuvem(q * 5.2, s + 31, 4) + .35 * (1 - r)) * .32)   # manchas de mineral
        c = mistura(c, OSSO * 1.08, passo(.90, .965, r) * .9); c = mistura(c, SULCO, passo(.985, .999, r) * .6)
        asp = .30 + .30 * passo(.66, 1., fr) + .12 * (pincel + 1) / 2 + .25 * passo(.9, .97, r)
        if baixo_: c = c * cor(.80, .70, .62); asp = asp * .8
        return c, np.clip(asp, .16, 1), np.zeros_like(r)
    def seguro(U, V):   # na beira, a inclinação é medida um pouco para dentro
        x, y = plano(U, V); a, r = polar(x, y); k = np.minimum(1, .972 / np.maximum(r, 1e-6)); x, y = centro[0] + (x - centro[0]) * k, centro[1] + (y - centro[1]) * k
        return .5 + x / (2 * lado), .5 - y / (2 * lado)
    a = np.linspace(-np.pi, np.pi, setores + 1) - np.pi / 2; r = np.concatenate([[0], np.linspace(.12, 1, aneis) ** .85])
    return [Peca(nome + "_cima", grupo, ret_cima, a, r, disco, cima, relevo, pele, True, seguro),
            Peca(nome + "_baixo", grupo, ret_baixo, a, r, disco, baixo, relevo, lambda U, V: pele(U, V, True), False, seguro)]

# Base de calcário em terraços, com uma bacia de água na frente
def base(ret):
    perfil = np.array([(.00, .335), (.30, .335), (.40, .345), (.455, .30), (.48, .215), (.60, .190), (.665, .205), (.70, .165), (.715, .085), (.80, .062), (.855, .070), (.89, .035), (.905, -.03)])
    comp = np.concatenate([[0], np.cumsum(np.hypot(*np.diff(perfil, axis=0).T))]); comp /= comp[-1]
    def forma(U, V):
        a = U * TAU - np.pi / 2; c, s = np.cos(a), np.sin(a)
        r, z = np.interp(V, comp, perfil[:, 0]), np.interp(V, comp, perfil[:, 1])
        for d in (.012, .024): r = (r + np.interp(V - d, comp, perfil[:, 0]) + np.interp(V + d, comp, perfil[:, 0])) / 3; z = (z + np.interp(V - d, comp, perfil[:, 1]) + np.interp(V + d, comp, perfil[:, 1])) / 3
        q = passo(.05, .6, r)
        onda = .060 * np.sin(4 * a + .7 + z * 5) + .050 * np.sin(7 * a + 2. - z * 9) + .05 * nuvem(xyz(c * 2.2, s * 2.2, z * 3), 61, 3)
        r = r * (1 + onda * q); z = z * (1 + .22 * q * nuvem(xyz(c * 1.6, s * 1.6, 0), 66, 2))
        frente = passo(.1, 1., -s)
        return xyz(r * c * .93, r * s * (.70 + .10 * frente) + .02, z - frente * passo(.44, .62, r) * .012)
    def relevo(U, V):
        a = U * TAU; p = forma(U, V); parede = np.abs(np.interp(V, comp, np.gradient(perfil[:, 1], comp))) ; parede = passo(.3, 1.2, parede)
        gota = np.sin(a * 44 + 7 * nuvem(p * 4, 71, 3)) * .0060 * (.25 + parede)
        return gota + .013 * nuvem(p * 11, 72, 4) - .005 * np.abs(nuvem(p * 26, 73, 2))
    def pele(U, V):
        a = U * TAU; p = forma(U, V); z = p[..., 2]; n = nuvem(p * 7, 81, 4); alt = np.interp(V, comp, perfil[:, 1]); d = np.gradient(perfil[:, 1], comp); parede = passo(.3, 1.2, np.abs(np.interp(V, comp, d)))
        gota = nuvem(xyz(np.cos(a) * 9, np.sin(a) * 9, z * 5), 82, 4)
        c = mistura(cor(.50, .42, .32), cor(.70, .60, .46), np.clip(.5 + n, 0, 1)); c = mistura(c, cor(.30, .22, .15), parede * np.clip(.45 + gota * 1.5, 0, 1) * .80); c = mistura(c, cor(.24, .17, .115), passo(.15, 1., -np.sin(a * 44 + 7 * nuvem(p * 4, 71, 3))) * (.20 + .45 * parede)); c = mistura(c, cor(.33, .25, .17), np.exp(-(nuvem(p * 5, 85, 3) / .035) ** 2) * .55)
        beira = sum(np.exp(-((V - comp[i]) / .020) ** 2) for i in (2, 6, 10)); c = mistura(c, OSSO * 1.05, np.clip(beira, 0, 1) * .8)
        c = mistura(c, cor(.08, .20, .18), passo(.12, .0, z + .05 * n) * .75); c = mistura(c, cor(.16, .24, .10), passo(.12, .45, nuvem(p * 5, 91, 3)) * passo(.30, .10, z) * .55)
        return c * (1 + .18 * nuvem(p * 26, 83, 2))[..., None], np.clip(.78 - .35 * passo(.14, .02, z) + .1 * n, .2, 1), np.zeros_like(z)
    v = np.unique(np.concatenate([comp, (comp[1:] + comp[:-1]) / 2, [comp[3] + .01, comp[7] + .01]]))
    return [Peca("calcario", "Concha", ret, np.linspace(0, 1, 91), v, lambda u, v: (u, v), forma, relevo, pele, True)], forma, comp

def pescoco(ret):
    """Coluna de calcário que prende a tampa à base, atrás do âmbar."""
    alt = np.array([.20, .30, .42, .55, .68, .80]); raio = np.array([.40, .33, .27, .26, .31, .36])
    def forma(U, V):
        a = U * TAU + np.pi / 2; z = lerp(alt[0], alt[-1], V); r = np.interp(z, alt, raio); r = (r + np.interp(z - .04, alt, raio) + np.interp(z + .04, alt, raio)) / 3
        r = r * (1 + .07 * np.sin(9 * a + 6 * z) + .05 * np.sin(5 * a + 1. - 5 * z) + .16 * nuvem(xyz(np.cos(a) * 1.6, np.sin(a) * 1.6, z * 2.2), 101, 3))
        return xyz(np.cos(a) * r * 1.15, .22 + np.sin(a) * r * .62 + (z - .2) * .10, z)
    def relevo(U, V): a = U * TAU; p = forma(U, V); return .006 * np.sin(a * 24 + 6 * nuvem(p * 3, 102, 3)) + .006 * nuvem(p * 12, 103, 4)
    def pele(U, V):
        a = U * TAU; p = forma(U, V); n = nuvem(p * 6, 104, 4); e = np.sin(a * 24 + 6 * nuvem(p * 3, 102, 3))
        c = mistura(cor(.42, .33, .24), cor(.66, .55, .41), np.clip(.5 + n, 0, 1)); c = mistura(c, cor(.22, .155, .10), passo(.1, 1., -e) * .6)
        return c * (1 + .2 * nuvem(p * 22, 105, 2))[..., None], np.clip(.7 + .2 * n, .3, 1), np.zeros_like(V)
    return [Peca("pescoco", "Concha", ret, np.linspace(0, 1, 37), np.linspace(0, 1, 8), lambda u, v: (u, v), forma, relevo, pele)]

def agua(ret, forma, comp):
    """Duas lâminas de água nos degraus. Opacas, para custar pouco."""
    saida = []
    for i, (v0, v1, z) in enumerate([(4.15, 6.2, .212), (8.2, 10.15, .084)]):
        a0, a1 = np.interp([v0, v1], range(len(comp)), comp)
        def ponto(U, V, a0=a0, a1=a1, z=z):
            p = forma(U, lerp(a0, a1, V)); p[..., 2] = z * (1 + .16 * nuvem(xyz(np.cos(U * TAU) * 1.6, np.sin(U * TAU) * 1.6, 0), 66, 2)) - passo(.1, 1., -np.sin(U * TAU - np.pi / 2)) * .010; return p
        def relevo(U, V, z=z): p = ponto(U, V); return .0050 * np.sin(38 * np.hypot(p[..., 0], p[..., 1]) + 3 * nuvem(p * 5, 95, 2)) + .003 * nuvem(p * 20, 96, 2)
        def pele(U, V):
            p = ponto(U, V); n = nuvem(xyz(p[..., 0] * 9, p[..., 1] * 9, 0), 97, 3); espuma = np.clip(passo(.16, .02, V) + passo(.84, .98, V), 0, 1) * np.clip(.55 + n, 0, 1)
            return mistura(mistura(cor(.008, .075, .085), cor(.03, .20, .20), np.clip(.5 + n, 0, 1)), cor(.62, .76, .72), espuma * .8), .07 + .4 * espuma, np.zeros_like(V)
        r = (ret[0], ret[1] + i * (ret[3] - ret[1]) / 2, ret[2], ret[1] + (i + 1) * (ret[3] - ret[1]) / 2)
        saida.append(Peca(f"agua{i}", "Concha", r, np.linspace(0, 1, 91), np.linspace(0, 1, 3), lambda u, v: (u, v), ponto, relevo, pele, True))
    return saida

def alga(nome, ret, raiz, rumo, sementes):
    """Fitas vermelhas que caem da concha, como as das casas em docs/arte."""
    saida = []; n = len(sementes)
    for i, s in enumerate(sementes):
        g = np.random.default_rng(s); az = rumo + g.uniform(-.8, .8); alc = g.uniform(.10, .22); comp = g.uniform(.42, .66); fase = g.uniform(0, 6); o = np.array(raiz) + [g.uniform(-.06, .06), g.uniform(-.05, .05), 0]
        def eixo(t, az=az, alc=alc, comp=comp, fase=fase, o=o):
            sobe = .08 * np.sin(np.minimum(t * 1.9, 1.) * np.pi / 2); cai = comp * np.maximum(t - .28, 0) ** 1.35 * 1.5
            d = alc * np.maximum(t * 1.5, 0) ** .8; lado = .022 * np.sin(t * 11 + fase) * t
            return np.stack([o[0] + np.cos(az) * d - np.sin(az) * lado, o[1] + np.sin(az) * d + np.cos(az) * lado, np.maximum(o[2] + sobe - cai, .012)], -1)
        def ponto(U, V, eixo=eixo, fase=fase):
            p = eixo(V); d = unit(eixo(V + .01) - eixo(V - .01)); x = unit(np.cross(d, cor(0.1, .2, 1.) + 0 * d)); y = np.cross(x, d); a = U * TAU
            r = .0125 * (1 - .65 * V) * (1 + .40 * np.sin(V * 42 + fase)) * passo(1.0, .97, V) + .0005
            return p + (x * (np.cos(a) * r * 1.5)[..., None] + y * (np.sin(a) * r)[..., None])
        def pele(U, V, s=s): n_ = nuvem(xyz(np.cos(U * TAU), np.sin(U * TAU), V * 20), s, 3); return mistura(cor(.24, .035, .03), cor(.66, .12, .08), np.clip(.45 + n_ + .3 * V, 0, 1)), np.full_like(V, .42), np.zeros_like(V)
        x0, x1 = (lerp(ret[0], ret[2], (i + k) / n) for k in (0, 1))
        saida.append(Peca(f"{nome}{i}", "Concha", (x0, ret[1], x1, ret[3]), np.linspace(0, 1, 6), np.linspace(0, 1, 15), lambda u, v: (u, v), ponto, lambda U, V, s=s: .002 * nuvem(xyz(np.cos(U * TAU), np.sin(U * TAU), V * 30), s, 2), pele, True))
    return saida

CRISTAIS = [  # posição, inclinação (x, y), altura, raio
    ((-.02, -.30, .30), (.02, -.40), .40, .070), ((.13, -.28, .30), (.34, -.34), .32, .056), ((-.16, -.27, .30), (-.42, -.32), .31, .055),
    ((.05, -.36, .27), (.16, -.78), .25, .046), ((-.09, -.37, .27), (-.20, -.82), .22, .042), ((.24, -.23, .30), (.72, -.22), .24, .043), ((-.28, -.21, .30), (-.80, -.18), .23, .042),
    ((.02, -.18, .30), (.03, -.10), .36, .062)]
def face_plana(U, V):
    """Mede a inclinação dentro de uma face só, para as quinas ficarem vivas."""
    k = np.clip(np.floor(U * 6), 0, 5); return (k + np.clip(U * 6 - k, .02, .98)) / 6, np.clip(V, .02, .97)
def ambar(ret, inteiro):
    """Prismas de seis faces. Esgotado: o mesmo lugar, quebrado perto da raiz e sem luz."""
    saida = []; n = len(CRISTAIS)
    for i, (o, inc, alt, raio) in enumerate(CRISTAIS):
        g = np.random.default_rng(500 + i); faces = g.uniform(.82, 1.14, 6); torce = g.uniform(0, TAU); d = unit(cor(inc[0], inc[1], 1.)); x = unit(np.cross(d, cor(.2, 1, .1))); y = np.cross(d, x)
        h = alt if inteiro else alt * g.uniform(.16, .30); corte = g.uniform(-.5, .5, 6); ponta = g.uniform(-.25, .25, 2)
        nv = 6 if inteiro else 4
        def ponto(U, V, o=o, d=d, x=x, y=y, h=h, raio=raio, faces=faces, torce=torce, corte=corte, ponta=ponta):
            k = np.clip(np.floor(U * 6 - 1e-9), 0, 5).astype(int); f = np.clip(U * 6, 0, 6) - k
            def canto(j): a = torce + j * TAU / 6; return np.cos(a) * faces[j % 6], np.sin(a) * faces[j % 6], corte[j % 6]
            a, b = canto(k), canto(k + 1); cx, cy, co = (lerp(p, q, f) for p, q in zip(a, b))
            if inteiro: r = np.interp(V, [0, .12, .70, 1], [.72, 1, .86, 0]); z = np.interp(V, [0, .70, 1], [-.12, .74, 1]); px, py = (q * np.interp(V, [.7, 1], [0, 1]) for q in ponta)
            else: r = np.interp(V, [0, .2, .72, 1], [.72, 1, .95, 0]); z = np.interp(V, [0, .72, 1], [-.3, .85, .40]) + np.interp(V, [0, .5, .72, 1], [0, 0, 1, .1]) * co * .9; px = py = 0
            return np.array(o) + x * ((cx * r + px) * raio)[..., None] + y * ((cy * r + py) * raio)[..., None] + d * (z * h)[..., None]
        def pele(U, V, i=i):
            p = ponto(U, V); f = np.abs((U * 6) % 1 - .5) * 2; veio = nuvem(p * cor(22, 22, 9), 130 + i, 4); aresta = passo(.86, 1., f)
            if inteiro:
                face = _sorte(np.floor(U * 6 - 1e-9) + 0 * V, V * 0 + i, V * 0, 9); c = mistura(cor(.55, .17, .02), cor(.95, .50, .12), np.clip(.15 + .55 * V + veio * .6 + .35 * face, 0, 1)); c = mistura(c, cor(1., .80, .45), aresta * .8); c = mistura(c, cor(.42, .14, .02), passo(.1, .5, -veio) * .6)
                return c, .16 + .2 * np.clip(veio + .3, 0, 1), np.clip((.62 - .42 * V + .35 * veio) * (.55 + .75 * face) + .30 * aresta, .04, 1)
            c = mistura(cor(.16, .085, .045), cor(.36, .20, .09), np.clip(.4 + veio, 0, 1)); c = mistura(c, cor(.55, .36, .18), aresta * .6)
            return mistura(c, cor(.10, .05, .03), passo(.70, .80, V) * .5), .50 + .2 * veio, np.zeros_like(V)
        x0, x1 = (lerp(ret[0], ret[2], (i + k) / n) for k in (0, 1))
        u = np.repeat(np.arange(7) / 6., 2)[1:-1]; u = u + np.tile([1e-6, -1e-6], 6)   # cantos repetidos: faces planas
        vs = np.array([0, .12, .42, .70, 1]) if inteiro else np.array([0, .2, .72, 1])
        saida.append(Peca(f"cristal{i}", "Ambar_Disponivel" if inteiro else "Ambar_Esgotado", (x0, ret[1], x1, ret[3]), u, vs, lambda u, v: (u, v), ponto, lambda U, V: .0016 * nuvem(ponto(U, V) * 30, 7, 2), pele, False, face_plana))
    return saida

def montar():
    """Retângulos do atlas em 1/16 do lado."""
    pecas, forma, comp = base((0, 10, 16, 13.5))
    pecas += pescoco((10, 9, 16, 10))
    pecas += agua((0, 13.5, 16, 14.1), forma, comp)
    L = lambda n, c, b, l, f, h, o, rx, rz, sem, st, an: valva(n, "Concha", c, b, l, f, h, np.array(o), rx, rz, sem, st, an)
    # tampa em três lâminas, aberta para a frente
    pecas += L("tampa1", (0, 0, 6, 6), (0, 6, 2, 8), 1.50, 1.06, .20, (0, .18, .64), -.27, .0, 1.7, 112, 10)
    pecas += L("tampa2", (6, 0, 11, 5), (9, 5, 10, 6), 1.16, .82, .17, (.03, .25, .745), -.24, .12, 5.2, 88, 8)
    pecas += L("tampa3", (11, 0, 15, 4), (10, 5, 11, 6), .76, .56, .13, (-.02, .31, .855), -.20, -.15, 9.4, 64, 7)
    # abas dos lados, mais baixas
    pecas += L("esq1", (2, 6, 6, 10), (0, 8, 2, 10), .86, .70, .12, (-.56, -.02, .36), -.06, .55, 4.1, 76, 8)
    pecas += L("esq2", (10, 6, 13, 9), (7, 5, 8, 6), .56, .46, .10, (-.60, .05, .455), -.02, .75, 12.7, 52, 6)
    pecas += L("dir1", (6, 6, 10, 10), (6, 5, 7, 6), .80, .66, .11, (.60, .05, .31), -.05, -.62, 7.9, 76, 8)
    pecas += L("dir2", (13, 6, 16, 9), (8, 5, 9, 6), .50, .42, .09, (.63, .12, .395), -.02, -.85, 15.1, 52, 6)
    pecas += alga("alga_e", (0, 14.1, 8, 15), (-.69, .04, .63), np.pi * 1.10, [3, 5, 8, 13, 22, 24, 31, 33]) + alga("alga_d", (8, 14.1, 16, 15), (.69, .10, .62), -np.pi * .10, [4, 7, 9, 12, 25, 27, 30])
    pecas += ambar((0, 15, 10, 16), True) + ambar((10, 15, 16, 16), False)
    return pecas

# ---------------------------------------------------------------- texturas
def pintar(pecas):
    M = TAM // 2; base_, normal = np.zeros((TAM, TAM, 3)), np.zeros((M, M, 3)) + [.5, .5, 1.]; asp, luz, ocl = np.ones((M, M)), np.zeros((M, M)), np.ones((M, M)); pontos = []
    for p in pecas:
        for lado in (TAM, M):
            x0, y0, x1, y1 = (int(round(c * lado / 16)) for c in p.ret)
            X, Y = np.meshgrid(np.arange(x0, x1) + .5, np.arange(y0, y1) + .5); m = MARGEM * lado
            U, V = (X - x0 - m) / (x1 - x0 - 2 * m), (Y - y0 - m) / (y1 - y0 - 2 * m)
            c, a, l = p.pele(U, V)
            if lado == TAM: base_[y0:y1, x0:x1] = c; continue
            asp[y0:y1, x0:x1], luz[y0:y1, x0:x1] = a, l
            t, b, n, _ = p.quadro(U, V); alto = p.quadro(U, V, True)[2]
            # o mesmo texel, visto de perto: inclinação do relevo no espaço da malha
            nt = unit(np.stack([(alto * t).sum(-1), (alto * b).sum(-1), np.maximum((alto * n).sum(-1), .25)], -1)); normal[y0:y1, x0:x1] = nt * .5 + .5
            pontos.append((slice(y0, y1), slice(x0, x1), p.ponto(U, V), n, p.grupo))
    return base_, normal, asp, luz, ocl, pontos
MARGEM = 4 / 1024     # borda de cada retângulo, para o filtro não trazer o vizinho

def oclusao(pecas, pontos, ocl, temp):
    exe = temp / "traca"; subprocess.run(["g++", "-O3", "-march=native", "-std=c++20", "-pthread", str(AQUI / "traca.cpp"), "-o", str(exe)], check=True)
    for grupos in (("Concha", "Ambar_Disponivel"), ("Ambar_Esgotado",)):
        cena = [p for p in pecas if p.grupo in ("Concha",) + grupos]
        tri = np.concatenate([p.p.reshape(-1, 3)[p.t] for p in cena]).astype("<f4"); tri.tofile(temp / "tri")
        quem = [q for q in pontos if q[4] in grupos]
        d = np.concatenate([np.concatenate([q[2], q[3]], -1).reshape(-1, 6) for q in quem]).astype("<f4"); d.tofile(temp / "pts")
        subprocess.run([str(exe), "ocl", str(temp / "tri"), str(temp / "pts"), str(temp / "ocl")], check=True)
        r = np.fromfile(temp / "ocl", "<f4"); i = 0
        for q in quem: n = q[2].shape[0] * q[2].shape[1]; ocl[q[0], q[1]] = r[i:i + n].reshape(q[2].shape[:2]); i += n
    return ocl

# ---------------------------------------------------------------- glTF
def imagem(a, tipo):
    f = io.BytesIO(); im = Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype("u1"))
    im.save(f, tipo, **({"quality": 90, "subsampling": 0} if tipo == "JPEG" else {"optimize": True})); return f.getvalue()
def srgb(c): c = np.clip(c, 0, 1); return np.where(c <= .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055)

ENCAIXES = {  # nós vazios, para a apresentação. Posição em metros, Z para cima
    "SOCKET_Brilho": (0, -.30, .50), "SOCKET_Interacao": (0, -.95, 0), "SOCKET_Coletor": (.55, -.85, 0), "SOCKET_Rotulo": (0, 0, 1.25)}

def exportar(pecas, mapas, destino):
    base_, normal, asp, luz, ocl = mapas; bloco = bytearray(); vistas, acess = [], []
    def por(dados, alvo=None):
        while len(bloco) % 4: bloco.append(0)
        v = {"buffer": 0, "byteOffset": len(bloco), "byteLength": len(dados)}; bloco.extend(dados)
        if alvo: v["target"] = alvo
        vistas.append(v); return len(vistas) - 1
    def acesso(a, tipo, alvo, limites=False):
        o = {"bufferView": por(a.tobytes(), alvo), "componentType": 5126 if a.dtype == "<f4" else 5125, "count": len(a), "type": tipo}
        if a.dtype != "<f4": o["count"] = a.size
        if limites: o["min"], o["max"] = a.min(0).tolist(), a.max(0).tolist()
        acess.append(o); return len(acess) - 1
    yup = lambda a: np.stack([a[..., 0], a[..., 2], -a[..., 1]], -1)
    malhas, resumo = [], {}
    for g, mat in (("Concha", 0), ("Ambar_Disponivel", 1), ("Ambar_Esgotado", 0)):
        P, N, T, UV, I, n = [], [], [], [], [], 0
        for p in (q for q in pecas if q.grupo == g):
            t, b, nn, lado = p.quadro(p.uv[..., 0], p.uv[..., 1]); pos = p.p.reshape(-1, 3)
            r = np.array(p.ret) / 16; m = MARGEM
            uv = np.stack([lerp(r[0] + m, r[2] - m, p.uv[..., 0]), lerp(r[1] + m, r[3] - m, p.uv[..., 1])], -1)
            usados, novo = np.unique(p.t, return_inverse=True)
            P.append(pos[usados]); N.append(nn.reshape(-1, 3)[usados]); UV.append(uv.reshape(-1, 2)[usados])
            T.append(np.concatenate([yup(t), lado], -1).reshape(-1, 4)[usados]); I.append(novo.reshape(-1) + n); n += len(usados)
        P, N, T, UV, I = (np.concatenate(x) for x in (P, N, T, UV, I)); resumo[g] = (len(I) // 3, n)
        f4 = lambda a: np.ascontiguousarray(a).astype("<f4")
        malhas.append({"name": g, "primitives": [{"attributes": {"POSITION": acesso(f4(yup(P)), "VEC3", 34962, True), "NORMAL": acesso(f4(yup(N)), "VEC3", 34962), "TANGENT": acesso(f4(T), "VEC4", 34962), "TEXCOORD_0": acesso(f4(UV), "VEC2", 34962)},
                                                  "indices": acesso(I.astype("<u4"), "SCALAR", 34963), "material": mat}]})
    orm = np.stack([ocl, asp, np.zeros_like(asp)], -1); brilho = luz[..., None] * cor(1., .30, .025)
    cava = np.kron(ocl, np.ones((2, 2)))[..., None]      # um pouco da oclusão vai pintada na cor, no estilo da arte
    imgs = [("cor", imagem(srgb(base_ * (.62 + .38 * cava)), "JPEG"), "image/jpeg"), ("superficie", imagem(orm, "JPEG"), "image/jpeg"), ("relevo", imagem(normal, "PNG"), "image/png"), ("brilho", imagem(srgb(brilho), "JPEG"), "image/jpeg")]
    images = [{"name": n, "bufferView": por(d), "mimeType": m} for n, d, m in imgs]
    pbr = {"baseColorTexture": {"index": 0}, "metallicRoughnessTexture": {"index": 1}, "metallicFactor": 0.}
    comum = {"pbrMetallicRoughness": pbr, "normalTexture": {"index": 2}, "occlusionTexture": {"index": 1}}
    nos = [{"name": m["name"], "mesh": i} for i, m in enumerate(malhas)] + [{"name": k, "translation": yup(cor(*v)).tolist()} for k, v in ENCAIXES.items()]
    while len(bloco) % 4: bloco.append(0)
    doc = {"asset": {"version": "2.0", "generator": "prototipos/arte/concha/gerar.py", "copyright": "Modelo original do projeto Cais de Ambar. Prova, arte provisoria."},
           "scene": 0, "scenes": [{"nodes": [0]}], "nodes": [{"name": "ConchaDoCais", "children": list(range(1, len(nos) + 1))}] + nos, "meshes": malhas,
           "materials": [{"name": "M_Concha", **comum}, {"name": "M_Ambar", **comum, "emissiveTexture": {"index": 3}, "emissiveFactor": [1, 1, 1]}],
           "textures": [{"source": i, "sampler": 0} for i in range(4)], "samplers": [{"magFilter": 9729, "minFilter": 9987, "wrapS": 33071, "wrapT": 33071}], "images": images,
           "accessors": acess, "bufferViews": vistas, "buffers": [{"byteLength": len(bloco)}]}
    j = json.dumps(doc, separators=(",", ":")).encode(); j += b" " * (-len(j) % 4)
    destino.write_bytes(struct.pack("<4sII", b"glTF", 2, 12 + 8 + len(j) + 8 + len(bloco)) + struct.pack("<I4s", len(j), b"JSON") + j + struct.pack("<I4s", len(bloco), b"BIN\0") + bloco)
    return resumo

def main():
    destino = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else AQUI); destino.mkdir(parents=True, exist_ok=True)
    pecas = montar(); *mapas, pontos = pintar(pecas)
    with tempfile.TemporaryDirectory() as t: mapas[4] = oclusao(pecas, pontos, mapas[4], pathlib.Path(t))
    r = exportar(pecas, mapas, destino / "concha-do-cais.glb")
    for g, (t, v) in r.items(): print(f"{g}: {t} triângulos, {v} vértices")
    print(f"arquivo: {(destino / 'concha-do-cais.glb').stat().st_size / 1e6:.1f} MB")
if __name__ == "__main__": main()
