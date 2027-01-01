"""Fila compartilhada. Requer Python 3.10+, git e gh autenticado."""
import json, subprocess, sys, re
from pathlib import Path
root=Path(__file__).resolve().parent.parent
def run(*args):
    return subprocess.check_output(args, cwd=root, text=True, encoding="utf8").strip()
def gh(*args):
    return run("gh",*args)
def repo():
    return gh("repo","view","--json","nameWithOwner","--jq",".nameWithOwner")
def seed():
    dest=repo()
    print("Destino",dest)
    if input("Confirme digitando dono/repo: ").strip()!=dest:
        raise SystemExit("Cancelado")
    titlelist=json.loads(gh("issue","list","-R",dest,"--state","all","--limit","1000","--json","title"))
    known={t["title"].split("]")[0] for t in titlelist}
    for item in json.loads((root/"docs/fila.json").read_text(encoding="utf8")):
        key="["+item["id"]
        if key in known:
            continue
        body="Responsabilidade sugerida: "+item["agente"]+"\n\nDepende de: "+item["depende"]+"\n\n"+item["objetivo"]+"\n\n## Aceite\n"+"\n".join("- [ ] "+a for a in item["aceite"])+"\n\nLeia AGENTS.md antes de reservar. Use a branch work/issue-N."
        print(gh("issue","create","-R",dest,"--title",key+"] "+item["titulo"],"--body",body))
        known.add(key)
def claim(num,agent):
    if not re.fullmatch("[1-9][0-9]*",num) or agent not in ("codex","claude","andre"):
        raise SystemExit("Use reservar NUMERO codex|claude|andre")
    dest=repo()
    if gh("issue","view",num,"-R",dest,"--json","state","--jq",".state")!="OPEN":
        raise SystemExit("Issue encerrada")
    if run("git","status","--porcelain"):
        raise SystemExit("Use um checkout limpo")
    branch="work/issue-"+num
    sha=gh("api","repos/"+dest+"/git/ref/heads/main","--jq",".object.sha")
    # POST refs é uma criação exclusiva. Nunca atualizar uma ref já existente.
    gh("api","--method","POST","repos/"+dest+"/git/refs","-f","ref=refs/heads/"+branch,"-f","sha="+sha)
    print("Reserva criada:",branch)
    gh("issue","comment",num,"-R",dest,"--body",f"Reservada por {agent} em {branch}. Base {sha[:9]}.")
    run("git","fetch","origin",branch)
    run("git","switch","-c",branch,"--track","origin/"+branch)
if __name__=="__main__":
    if sys.argv[1:]==["iniciar"]: seed()
    elif len(sys.argv)==4 and sys.argv[1]=="reservar": claim(*sys.argv[2:])
    else: print("python tools/fila.py iniciar | reservar NUMERO codex|claude|andre")
