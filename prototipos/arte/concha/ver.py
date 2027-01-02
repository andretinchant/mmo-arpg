"""Lê concha-do-cais.glb como qualquer programa leria, confere e desenha. Uso: python3 ver.py arquivo.glb saida.jpg [jogo|perto|estudio|atras] [disponivel|esgotado] [LxA] [amostras]"""
import io, json, pathlib, struct, subprocess, sys, tempfile
import numpy as np
from PIL import Image
AQUI = pathlib.Path(__file__).resolve().parent
linear = lambda c: np.where(c <= .04045, c / 12.92, ((c + .055) / 1.055) ** 2.4)

def abrir(caminho):
    b = pathlib.Path(caminho).read_bytes(); magia, versao, total = struct.unpack_from("<4sII", b); assert (magia, versao, total) == (b"glTF", 2, len(b)), "cabeçalho"
    n, t = struct.unpack_from("<I4s", b, 12); assert t == b"JSON"; doc = json.loads(b[20:20 + n]); m, t = struct.unpack_from("<I4s", b, 20 + n); assert t == b"BIN\0"; dados = b[28 + n:28 + n + m]
    def acesso(i):
        a = doc["accessors"][i]; v = doc["bufferViews"][a["bufferView"]]; tipo = {5126: "<f4", 5125: "<u4"}[a["componentType"]]; k = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[a["type"]]
        r = np.frombuffer(dados, tipo, a["count"] * k, v["byteOffset"]); return r.reshape(-1, k) if k > 1 else r
    def imagem(i):
        v = doc["bufferViews"][doc["images"][i]["bufferView"]]; return np.asarray(Image.open(io.BytesIO(dados[v["byteOffset"]:v["byteOffset"] + v["byteLength"]])).convert("RGB"), float) / 255
    return doc, acesso, imagem

def desenhar(caminho, vista="jogo", estado="disponivel", tam=(1400, 900), amostras=160):
    doc, acesso, imagem = abrir(caminho); fora = "Ambar_Esgotado" if estado == "disponivel" else "Ambar_Disponivel"
    zup = lambda a: np.stack([a[:, 0], -a[:, 2], a[:, 1]], -1); cantos, mats = [], []
    for no in doc["nodes"]:
        if "mesh" not in no or no["name"] == fora: continue
        for pr in doc["meshes"][no["mesh"]]["primitives"]:
            a = pr["attributes"]; t = acesso(a["TANGENT"]); j = np.concatenate([zup(acesso(a["POSITION"])), zup(acesso(a["NORMAL"])), zup(t[:, :3]), t[:, 3:], acesso(a["TEXCOORD_0"])], 1)
            i = acesso(pr["indices"]); cantos.append(j[i]); mats += [pr["material"]] * (len(i) // 3)
    cantos = np.concatenate(cantos).astype("<f4"); est = 1. if vista == "estudio" else 0.
    graus = np.radians(56)     # a câmera do protótipo: 56 graus para baixo, abertura de 36
    alvo = {"jogo": (0, 0, .42), "perto": (0, -.05, .42), "estudio": (0, 0, .42), "atras": (0, .1, .42)}[vista]; d = {"jogo": 37.5, "perto": 3.1, "estudio": 4.4, "atras": 4.4}[vista]
    ang = {"jogo": graus, "perto": np.radians(30), "estudio": np.radians(34), "atras": np.radians(38)}[vista]; az = {"jogo": 0, "perto": -.42, "estudio": -.5, "atras": np.pi - .5}[vista]
    olho = np.array(alvo) + d * np.array([np.sin(az) * np.cos(ang), -np.cos(az) * np.cos(ang), np.sin(ang)])
    cena = np.array([*olho, *alvo, 36., 1., 1.7, est, -.45, -.50, .95, 0], "<f4")
    with tempfile.TemporaryDirectory() as t:
        t = pathlib.Path(t); exe = t / "traca"; subprocess.run(["g++", "-O3", "-march=native", "-ffast-math", "-std=c++20", "-pthread", str(AQUI / "traca.cpp"), "-o", str(exe)], check=True)
        with open(t / "cena", "wb") as f:
            f.write(cena.tobytes()); f.write(struct.pack("<i", len(mats))); f.write(cantos.tobytes()); f.write(np.array(mats, "<i4").tobytes())
            for i in range(4):
                im = imagem(i); im = linear(im) if i in (0, 3) else im; f.write(struct.pack("<ii", im.shape[1], im.shape[0])); f.write(im.astype("<f4").tobytes())
        subprocess.run([str(exe), "ver", str(t / "cena"), str(t / "img"), str(tam[0]), str(tam[1]), str(amostras)], check=True); im = np.fromfile(t / "img", "<f4").reshape(tam[1], tam[0], 3).astype(float)
    im = im * 1.15; im = im * (2.51 * im + .03) / (im * (2.43 * im + .59) + .14)          # curva de filme
    return Image.fromarray((np.clip(im, 0, 1) ** (1 / 2.2) * 255 + .5).astype("u1"))

if __name__ == "__main__":
    a = sys.argv[1:] + [None] * 6
    desenhar(a[0], a[2] or "jogo", a[3] or "disponivel", tuple(map(int, (a[4] or "1400x900").split("x"))), int(a[5] or 160)).save(a[1], quality=93)
