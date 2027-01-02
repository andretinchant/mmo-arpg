"""Confere concha-do-cais.glb sem programa 3D. Uso: python3 conferir.py [arquivo.glb]"""
import pathlib, sys
import numpy as np
from ver import AQUI, abrir
falhas = 0
def confere(nome, ok, detalhe=""):
    global falhas; falhas += not ok; print(("ok    " if ok else "FALHA ") + nome + ("" if ok else f"  {detalhe}"))
arquivo = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else AQUI / "concha-do-cais.glb"
doc, acesso, imagem = abrir(arquivo)
malhas = {n["name"]: doc["meshes"][n["mesh"]]["primitives"] for n in doc["nodes"] if "mesh" in n}
confere("três malhas com nome: a concha e os dois estados do âmbar", set(malhas) == {"Concha", "Ambar_Disponivel", "Ambar_Esgotado"}, malhas.keys())
encaixes = {n["name"]: n["translation"] for n in doc["nodes"] if "translation" in n}
confere("quatro encaixes de apresentação", set(encaixes) == {"SOCKET_Brilho", "SOCKET_Interacao", "SOCKET_Coletor", "SOCKET_Rotulo"}, encaixes)
total = {}
for nome, prims in malhas.items():
    confere(f"{nome}: uma só parte, um só material", len(prims) == 1); a = prims[0]["attributes"]
    P, N, T, UV = (acesso(a[k]) for k in ("POSITION", "NORMAL", "TANGENT", "TEXCOORD_0")); I = acesso(prims[0]["indices"])
    t = I.reshape(-1, 3); total[nome] = len(t); um = lambda v: np.abs(np.linalg.norm(v, axis=1) - 1).max() < 1e-3
    confere(f"{nome}: números finitos e índices válidos", all(np.isfinite(x).all() for x in (P, N, T, UV)) and I.max() < len(P) and len(np.unique(I)) == len(P))
    confere(f"{nome}: normais e tangentes unitárias e em ângulo reto", um(N) and um(T[:, :3]) and np.abs((N * T[:, :3]).sum(1)).max() < 1e-2 and set(np.unique(T[:, 3])) <= {-1., 1.})
    confere(f"{nome}: coordenadas dentro da textura", UV.min() >= 0 and UV.max() <= 1, (UV.min(), UV.max()))
    f = np.cross(P[t[:, 1]] - P[t[:, 0]], P[t[:, 2]] - P[t[:, 0]]); area = np.linalg.norm(f, axis=1)
    confere(f"{nome}: nenhum triângulo sem área", area.min() > 1e-9, area.min())
    virados = ((f * N[t].sum(1)).sum(1) < 0); confere(f"{nome}: faces viradas para o lado da normal", area[virados].sum() / area.sum() < .005, virados.mean())
    d = doc["accessors"][a["POSITION"]]; confere(f"{nome}: limites declarados conferem", np.allclose(d["min"], P.min(0)) and np.allclose(d["max"], P.max(0)))
    if nome == "Concha":
        # A parte virada para o céu tem que estar fechada: a base já foi exportada do avesso uma vez.
        baixo = P[t].mean(1)[:, 1] < .20; confere("Concha: a base olha para fora", f[baixo, 1].sum() > 0, f[baixo, 1].sum())
        confere("escala: entre 1,4 e 2,2 m de largura e até 1,2 m de altura", 1.4 < np.ptp(P[:, 0]) < 2.2 and P[:, 1].max() < 1.2, np.ptp(P, axis=0))
        confere("pivô no chão e no centro", -.05 < P[:, 1].min() <= 0 and np.abs((P.max(0) + P.min(0))[[0, 2]] / 2).max() < .15, (P.min(0), P.max(0)))
confere("orçamento: até 25 mil triângulos por estado", total["Concha"] + max(total["Ambar_Disponivel"], total["Ambar_Esgotado"]) <= 25000, total)
confere("só o âmbar disponível tem luz própria", [doc["materials"][malhas[n][0]["material"]].get("emissiveFactor") is not None for n in ("Concha", "Ambar_Disponivel", "Ambar_Esgotado")] == [False, True, False])
for i, lado in enumerate((2048, 1024, 1024, 1024)):
    im = imagem(i); confere(f"textura {doc['images'][i]['name']}: {lado} px e com conteúdo", im.shape[:2] == (lado, lado) and im.std() > .01)
confere("nada fora do arquivo", "uri" not in str(doc["buffers"]) + str(doc["images"])); confere("até 5 MB", arquivo.stat().st_size < 5e6)
print(f"\n{falhas} falha(s)" if falhas else f"\nTudo certo. Triângulos: {total}"); sys.exit(falhas > 0)
