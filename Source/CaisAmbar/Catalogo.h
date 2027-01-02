#pragma once
// Gerado por catalogo/gerar.mjs. Não edite: mude a ficha em catalogo/fichas e gere de novo.
// As mesmas fichas do banco de dados do site, com a mesma versão. Testes/catalogo.cpp mede cada número nas regras de Porto.h.
#include <array>
#include <string_view>

namespace Catalogo {
struct Ficha {std::string_view id,tipo,nomePt,nomeEn,textoPt,textoEn;};
struct Numero {std::string_view ficha,chave;double menor,maior;}; // menor e maior só diferem quando a ficha traz um intervalo
inline constexpr std::string_view Versao="1.040917bb";
inline constexpr std::array<Ficha,15> Fichas{{
 {"cais-de-ambar","incursao","Cais de Âmbar","Amber Docks","Um cais de três alturas, em Véspera. Recupere o indutor na passarela, volte ao fronte e feche a eclusa no ponto mais alto.","A dock on three levels, in Véspera. Recover the inductor on the walkway, return to the front line and close the lock at the highest point."},
 {"engenheira","profissao","Engenheira","Engineer","Luta de perto com um martelo e leva um drone que lança redes. Depois de achar o indutor, puxa quem estiver preso.","Fights up close with a hammer and brings a drone that throws nets. Once she finds the inductor, she pulls in anything caught."},
 {"ataque-de-queda","habilidade","Ataque de queda","Drop attack","Salte da passarela, no ponto do indutor, e caia sobre o cais. A queda atinge quem estiver embaixo e serve de atalho.","Jump from the walkway, at the inductor’s spot, and land on the docks. The fall hits whoever is below and works as a shortcut."},
 {"esquiva","habilidade","Esquiva","Dodge","Um impulso curto na direção em que você anda. Por um instante, nenhum golpe acerta.","A short burst in the direction you are moving. For a moment, no strike can land."},
 {"martelo","habilidade","Martelo","Hammer","O golpe básico. Acerta quem estiver à sua frente e interrompe o ataque de um guerreiro polvo. O guardião não é interrompido.","The basic strike. It hits whatever is in front of you and interrupts an octopus warrior’s attack. The guardian is not interrupted."},
 {"puxao-magnetico","habilidade","Puxão magnético","Magnetic pull","Traz até você todos os inimigos presos na rede e causa dano em cada um. Precisa do indutor.","Drags every netted enemy to you and damages each one. Requires the inductor."},
 {"rede-do-drone","habilidade","Rede do drone","Drone net","O drone prende o inimigo mais próximo. Ele para de andar, mas ainda pode atacar quem chegar perto.","The drone catches the nearest enemy. It stops walking, but can still attack anyone who comes close."},
 {"indutor","item","Indutor","Inductor","Módulo magnético guardado na passarela. Recupera a vida, religa o elevador oeste e libera o puxão magnético e o ataque de queda.","A magnetic module kept on the walkway. It restores health, powers the west lift again and unlocks the magnetic pull and the drop attack."},
 {"guardiao-da-eclusa","criatura","Guardião da eclusa","Lock guardian","Defende o ponto mais alto do cais. Bate mais forte, em uma área maior, e continua o golpe mesmo quando é atingido.","Defends the highest point of the docks. It strikes harder, over a wider area, and finishes its blow even when hit."},
 {"guerreiro-polvo","criatura","Guerreiro polvo","Octopus warrior","Marca no chão o ponto em que vai bater e não muda mais a mira. Saia do círculo ou acerte antes para interromper.","Marks the spot it will strike and does not change its aim. Leave the circle, or hit first to interrupt it."},
 {"cais","lugar","Cais","Docks","O nível da água, onde a incursão começa. Os dois elevadores saem daqui.","Water level, where the incursion begins. Both lifts leave from here."},
 {"eclusa","lugar","Eclusa","Lock","O ponto mais alto. Derrote o guardião e feche a eclusa para encerrar a incursão.","The highest point. Defeat the guardian and close the lock to end the incursion."},
 {"elevador-leste","lugar","Elevador leste","East lift","Liga o cais à passarela. Funciona desde o começo, nos dois sentidos.","Connects the docks to the walkway. It works from the start, both ways."},
 {"elevador-oeste","lugar","Elevador oeste","West lift","Liga o cais à eclusa. Fica sem energia até você pegar o indutor.","Connects the docks to the lock. It has no power until you pick up the inductor."},
 {"passarela","lugar","Passarela","Walkway","Passa por cima do cais. É aqui que está o indutor.","Runs above the docks. The inductor is here."},
}};
inline constexpr std::array<Numero,40> Numeros{{
 {"cais-de-ambar","inimigos",7,7},
 {"engenheira","vida",100,100},
 {"engenheira","velocidade",5.7,5.7},
 {"ataque-de-queda","dano",90,90},
 {"ataque-de-queda","area",5,5},
 {"ataque-de-queda","distancia",6,6},
 {"esquiva","distancia",3,3},
 {"esquiva","protecao",0.32,0.32},
 {"esquiva","recarga",1.1,1.1},
 {"martelo","dano",25,25},
 {"martelo","alcance",2.7,2.7},
 {"martelo","alcance-guardiao",3.3,3.3},
 {"martelo","intervalo",0.38,0.38},
 {"puxao-magnetico","dano",55,55},
 {"puxao-magnetico","alcance",9,9},
 {"puxao-magnetico","recarga",3,3},
 {"rede-do-drone","alcance",9,9},
 {"rede-do-drone","duracao",3,3},
 {"rede-do-drone","recarga",4,4},
 {"indutor","cura",100,100},
 {"guardiao-da-eclusa","vida",300,300},
 {"guardiao-da-eclusa","dano",24,24},
 {"guardiao-da-eclusa","aviso",0.86,0.86},
 {"guardiao-da-eclusa","area",2.8,2.8},
 {"guardiao-da-eclusa","percepcao",17,17},
 {"guardiao-da-eclusa","velocidade",3.1,3.1},
 {"guerreiro-polvo","vida",60,80},
 {"guerreiro-polvo","dano",12,12},
 {"guerreiro-polvo","aviso",0.65,0.65},
 {"guerreiro-polvo","area",1.55,1.55},
 {"guerreiro-polvo","percepcao",8,8},
 {"guerreiro-polvo","velocidade",2.35,2.35},
 {"cais","altura",0,0},
 {"cais","inimigos",4,4},
 {"eclusa","altura",12,12},
 {"eclusa","inimigos",1,1},
 {"elevador-leste","viagem",1.35,1.35},
 {"elevador-oeste","viagem",1.7,1.7},
 {"passarela","altura",6,6},
 {"passarela","inimigos",2,2},
}};
constexpr const Ficha* ficha(std::string_view id){
 for(const auto& f:Fichas)if(f.id==id)return &f;
 return nullptr;
}
constexpr const Numero* numero(std::string_view id,std::string_view chave){
 for(const auto& n:Numeros)if(n.ficha==id&&n.chave==chave)return &n;
 return nullptr;
}
}
