# UE-01 — Validação Windows (01/01/2027)

**Agente:** Jarvis. **Referência testada:** `5cf97d802b10a16e8b168573ae76dc06ff67cd39`, branch exclusiva `work/issue-1`, clone limpo separado. Sem alterações no projeto existente, na engine ou no código de combate.

## Ambiente

- Windows x64, Unreal Engine **5.9.0** (`++UE5+Release-5.9`, CL 61469031).
- Visual Studio 2022 Build Tools **17.14.38010.16**; UBT selecionou MSVC **14.44.35230** (v143, diretório da toolchain 14.44.35207), Windows SDK **10.0.22621.0** e .NET SDK embarcado 10.0.
- UnrealEditor.exe, Build.bat e UnrealBuildTool.dll encontrados localmente. Sem instalar componentes adicionais.
- Log do lançamento indica D3D12, feature level SM5.

## Comandos para reproduzir

Abra PowerShell no clone limpo do projeto. Ajuste apenas o caminho da raiz da instalação da engine quando diferente do exemplo:

```powershell
$UE = 'C:\Epic\UE_5.9'
$Project = (Resolve-Path '.\CaisAmbar.uproject').Path
& "$UE\Engine\Build\BatchFiles\Build.bat" CaisAmbarEditor Win64 Development "-Project=$Project" -WaitMutex
# Entrada oficial, inclusive quando a engine está instalada fora de Program Files:
& .\Iniciar.bat $UE
```

O inicializador repete a compilação incremental e abre o protótipo pelo UnrealEditor.exe em modo `-game -windowed -ResX=1440 -ResY=810 -log`. O mapa é gerado pelo código. Alternativamente, abra o .uproject no editor e use Play (Alt+P); essa alternativa não foi validada nesta sessão.

## Resultado real

**Build limpo — aprovado.** O UBT executou oito ações, compilando o PCH, código gerado e Cais.cpp; linkou `UnrealEditor-CaisAmbar.dll`, gerou PDB e target. Exit code 0. Nenhum erro de compilação, portanto nenhuma correção necessária.

Trecho de log sem caminhos pessoais:

```text
Building CaisAmbarEditor...
Using Visual Studio 14.44.35230 toolchain (...) and Windows 10.0.22621.0 SDK (...).
Using Unreal Build Accelerator local executor to run 8 action(s)
[1/8] Compile Resource [x64] Default.rc2
[2/8] Compile [x64] SharedPCH.UnrealEd.Project.ValApi.ValExpApi.Cpp20.InclOrderUnreal5_6.cpp
[3/8] Compile [x64] PerModuleInline.gen.cpp
[4/8] Compile [x64] Module.CaisAmbar.gen.cpp
[5/8] Compile [x64] Cais.cpp
[6/8] Link [x64] UnrealEditor-CaisAmbar.lib
[7/8] Link [x64] UnrealEditor-CaisAmbar.dll
[8/8] WriteMetadata CaisAmbarEditor.target [NoUba]
Total time in Unreal Build Accelerator local executor: 32.30 seconds
Result: Succeeded
```

Avisos não bloqueantes: plugin da engine Fab não declara ToolsetRegistry; ordem de includes retrocompatível Unreal5_6. Não alterei a ordem porque o alvo compila. A hipótese anterior sobre FMath::CeilToInt não se confirmou nesta toolchain.

**Lançamento pelo Iniciar.bat — aprovado.** Nova compilação incremental: `Target is up to date`, 0 ações, `Result: Succeeded`. Processo do UnrealEditor real, janela `CaisAmbar (64-bit Development PCD3D_SM5)`, mapa carregado e encerramento normal registrados:

```text
LogInit: Display: Game Engine Initialized.
LogLoad: LoadMap: /Engine/Maps/Entry?Name=Player
LogLoad: Game class is 'CaisMode'
LogWorld: Bringing World /Engine/Maps/Entry.Entry up for play (max tick rate 0) ...
LogGlobalStatus: UEngine::LoadMap Load map complete /Engine/Maps/Entry
LogExit: Preparing to exit.
LogExit: Game engine shut down
LogExit: Exiting.
Log file closed
```

Não foram encontradas linhas `Fatal error` ou `LogWindows: Error`. O encerramento registrado foi normal; quem o iniciou não foi identificado. Não foi possível obter captura visual pela ferramenta de controle da janela (timeout), nem verificar as teclas sem disputar o foco com outro jogo em uso. Não foi reaberto automaticamente.

A suíte GCC/C++20 não foi executada nesta máquina Windows (GCC não localizado nos caminhos usuais; não instalar ferramenta para essa documentação). O [CI de simulação da revisão base](https://github.com/andretinchant/mmo-arpg/actions/runs/53209679217) passou. A suíte sintética não comprova a apresentação Unreal.

## Teste manual de André

Às 19h37 BRT, André relatou ter jogado o primeiro trecho, derrotado os polvos comuns e depois derrotado o chefe polvo. Isso confirma o percurso legado jogado pelo usuário até o chefe, como relato manual (sem captura ou métricas de combate). Não confirma fechamento da eclusa, HUD específico, modo T ou troca de ritmos. O playtest de duelo da #3 continua pendente.

## Aceite ainda pendente

- [x] Build limpo Win64 Development Editor no Windows com UE 5.9.
- [x] Inicializar a partir do Iniciar.bat, carregar Entry em CaisMode e registrar encerramento normal.
- [x] Relato manual de André: percurso legado até derrotar o chefe.
- [ ] André ou agente local: confirmar HUD específico; pressionar **T** (duelo), **1**, **2**, **3** (ritmos, individualmente), **R** (reinício), **T** (retorno ao cais) e **Alt+F4** (fechar). Após cada tecla conferir o HUD e a cena; não deduzir sucesso só pelo log.
- [ ] Anexar captura só da janela do jogo, sem dados pessoais, e anotar qualquer falha de controle/visualização.
- [ ] Revisão e aprovação antes de merge. Não marcar #1 concluída antes do aceite visual.

A prova é exclusivamente do protótipo local: não valida multiplayer, rede, servidor, conexão, sensação de jogo, desempenho, animação, mapa final ou lançamento Steam. Este documento é evidência parcial; nenhuma mudança de produção a reverter.
