# Blocolândia PSP Edition

Jogo de blocos 3D homebrew para PSP, feito em C com o PSPSDK.

## Recursos
- Percurso de obstáculos com moedas, lava e checkpoint
- Construção com blocos, com salvamento
- Espada, lançador de bolas e NPCs
- Sons gerados pelo próprio jogo
- Leitura de mapas `.rbxl` (XML e binário)

## O que você precisa
- Um PSP com custom firmware, ou o emulador PPSSPP
- O arquivo `EBOOT.PBP` (baixe em *Releases* ou compile)

## Instalação
1. No cartão de memória, crie a pasta `PSP/GAME/Blocolandia`.
   No PPSSPP, essa estrutura fica dentro de `memstick`.
2. Copie o `EBOOT.PBP` para essa pasta.
3. Abra o jogo em **Jogo > Memory Stick**.

## Como adicionar mapas
1. Crie a pasta `maps` ao lado do `EBOOT.PBP`.
2. Copie seus arquivos `.rbxl` para ela.
3. Escolha o mapa no menu e aperte **X**.

```
PSP/GAME/Blocolandia/
├── EBOOT.PBP
└── maps/
    └── meu_mapa.rbxl
```

O menu lista até 24 mapas.

## Controles
| Botão | Ação |
|---|---|
| Analógico | Andar |
| Direcional esquerda / direita | Girar a câmera |
| X | Pular |
| R / L | Atacar / trocar de arma |
| Quadrado / Círculo | Colocar / remover bloco |
| Triângulo | Mudar a cor |
| Direcional cima / baixo | Altura do bloco |
| Start | Salvar construção |
| Select | Voltar ao início da fase |
| Start + Select | Menu |

## Como compilar
1. Instale o [pspdev](https://github.com/pspdev/pspdev).
2. Na pasta com `main.c`, `bin.h` e `Makefile`, rode:

```sh
make
```

O `EBOOT.PBP` será gerado na mesma pasta.

## Limitações
- Scripts, texturas e sons dos mapas não são suportados
- Mapas grandes podem demorar para abrir e ocultar detalhes distantes
- Não há tela dividida nem multiplayer

## Status
Em desenvolvimento. O projeto compila, mas ainda não foi testado
no PPSSPP nem em um PSP real.

Projeto independente, sem vínculo com a Roblox Corporation ou a Sony.
Os mapas não estão incluídos.
