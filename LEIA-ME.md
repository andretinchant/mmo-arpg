# Véspera • Cais de Âmbar
Estudo de combate e exploração vertical para um jogador. A engenheira vai além da linha de contenção para fechar a eclusa. A origem dos habitantes permanece desconhecida.

## Windows 64 bits
1. Clone o projeto em uma pasta local, por exemplo C:\Jogos\CaisAmbar. Feche outras instâncias do editor antes da primeira compilação.
2. Use Unreal Engine 5.9 (Launcher) e Visual Studio 2022 com Desenvolvimento de jogos com C++, MSVC v143 e Windows SDK. Consulte [a configuração da Epic](https://dev.epicgames.com/documentation/en-us/unreal-engine/setting-up-visual-studio-development-environment-for-cplusplus-projects-in-unreal-engine?application_version=5.9).
3. Execute Iniciar.bat na mesma pasta de CaisAmbar.uproject. Ele chama o Build.bat da Epic e inicia UnrealEditor.exe com -game. Se solicitado, informe a raiz da instalação, por exemplo D:\Epic\UE_5.9, sem aspas. A primeira compilação e a preparação dos shaders podem demorar.
4. Alternativa para desenvolvimento: clique com o botão direito no .uproject, escolha Generate Visual Studio project files, abra a solução, compile CaisAmbarEditor em Development Editor / Win64. Abra o .uproject e use Play (Alt+P). Se necessário clique dentro da janela para capturar o teclado.

O mapa Entry da engine fica vazio até Play. O modo ACaisMode instancia ACaisPawn e ACaisHUD. O cais é montado por código em BeginPlay. Não há um .umap personalizado ou assets externos. Para ajustar o layout, edite decks em Source/CaisAmbar/Porto.h e a decoração em BuildPort em Cais.cpp. As dimensões da simulação estão em metros. O eixo leste corresponde ao Y da Unreal e norte ao X.

## Comandos
- WASD ou setas para andar. O norte fica no topo da tela.
- Segure J ou botão esquerdo para bater com o martelo e mirar no adversário mais próximo em alcance. Use Espaço para esquivar na direção atual.
- Q ordena ao drone que prenda o alvo mais próximo no mesmo piso em até 9 m. Após recuperar o indutor, use F durante os 3 segundos da rede para puxar e causar dano.
- E interage quando surge a indicação. M abre os três mapas e suspende a ação. P pausa. R reinicia do início, inclusive em caso de derrota. Alt+F4 fecha o jogo em janela.
- O losango e a seta âmbar indicam o próximo trecho. Os círculos vermelhos marcam a área que será atingida. Afaste-se antes do golpe do guardião.

## Percurso de validação
1. Tente usar o elevador oeste no fronte. Falta energia. Atravesse o cais para a direita sob a passarela. No pátio dos contêineres, vire para cima. Use E na plataforma leste.
2. A +6 m, ande ao norte, cruze para oeste e desça na tela pela passarela. Recupere o indutor com E. A vida é restaurada. Pressione E novamente para atingir o piso inferior com dano em área ou volte ao elevador leste.
3. Volte à esquerda e suba no elevador do fronte até +12 m. Use Q e F em sequência, ataque e saia dos círculos. Após derrotar o guardião, use E no arco ao norte.

## Escopo e testes
Prova de percurso em blocos 3D, com câmera inclinada, materiais básicos e ocultação de pisos. A malha de navegação é lógica, com limites retangulares e transições controladas. Os adereços são decorativos. Não há salto livre, física de corpos rígidos, salvamento, áudio, animação esquelética ou arte final. As sentinelas do fronte são cenário. A passarela e os elevadores substituem a ponte levadiça do primeiro desenho para testar sobreposição vertical.

Testes/rota.cpp e Testes/tempo.cpp executam a mesma simulação que o Pawn. Para repetir em um terminal com GCC, na raiz do projeto, compile cada arquivo separadamente com g++ -std=c++20 Testes/rota.cpp -o rota e g++ -std=c++20 Testes/tempo.cpp -o tempo e rode os executáveis. Os testes simulam comandos, não medem desempenho gráfico. O módulo Unreal, o inicializador Windows e a apresentação visual ainda precisam de validação local. Não inclui binários.

## Atualização 5.9
Use VS 2022 17.14 ou posterior com a toolchain da UE 5.9. T inicia o teste de duelo e abandona a rota atual. Use 1, 2 e 3 na fileira superior para mudar de ritmo. Durante a preparação, saia do alvo da estocada ou recue da varredura. Volte e aplique um golpe. Q prende o inimigo, F fica reservado ao percurso do cais. O mapa M é do cais. O placar mostra o resultado ao terminar. Testes/duelo.cpp compara imobilidade com reposicionamento. A versão 5.9 é o alvo de compilação, ainda sem validação dentro da engine.
