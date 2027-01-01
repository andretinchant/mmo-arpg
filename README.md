# Cais de Âmbar • protótipo UE 5.9
Véspera, 2061. Projeto experimental. Nome comercial em aberto.

[Compilar e jogar](LEIA-ME.md) • [Direção e marcos](docs/PLANO.md) • [Trabalho compartilhado](AGENTS.md) • [Website](site/BRIEF.md)

**T** alterna entre o cais legado e o duelo experimental. **1, 2, 3** iniciam um duelo em cada ritmo. **R** repete e **P** pausa. Trocar de modo reinicia o progresso. O duelo testa um inimigo por vez e ainda não substitui o combate do mapa.

## Primeiros passos

No Windows com Git LFS, Unreal Engine 5.9 e Visual Studio configurado, execute:

```powershell
git lfs install
git clone https://github.com/andretinchant/mmo-arpg.git
cd mmo-arpg
.\Iniciar.bat
```

A cena é construída ao iniciar Play. A compilação na engine e a conferência visual estão pendentes. A simulação independente pode ser testada com `bash tools/test.sh` em Linux com GCC e C++20.

## Desenvolvimento

Consulte as [issues abertas](https://github.com/andretinchant/mmo-arpg/issues) antes de começar. Cada agente usa seu próprio clone e reserva uma tarefa seguindo [AGENTS.md](AGENTS.md). O arquivo docs/fila.json contém apenas a carga inicial. As sessões de Claude Code e Codex precisam ser iniciadas separadamente.

## Referências visuais

As imagens abaixo são estudos de conceito e não capturas da versão jogável.

![Combate no cais](docs/arte/combate.png)

[Mapa](docs/arte/mapa.png) · [Equipe](docs/arte/equipe.png) · [Guerreiros e armas](docs/arte/guerreiros.png)
