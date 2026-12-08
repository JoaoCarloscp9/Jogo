#include <raylib.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "pilha.h"

#define LARGURA_TELA 1280
#define ALTURA_TELA 680
#define RAIO_INIMIGO 20
#define CAPACIDADE_INICIAL 50
#define TAMANHO_CELULA 30
#define LARGURA_FRAME 200
#define ALTURA_FRAME 200
#define ESCALA_JOGADOR 5.0f
#define DURACAO_MAGIA 0.5f

typedef enum {
    DIREITA,
    BAIXO,
    ESQUERDA_BAIXO,
    DIREITA_CIMA,
    ESQUERDA_CIMA,
    CIMA,
    ESQUERDA,
    DIREITA_BAIXO
} Direcao;

typedef enum 
{
    VIVO,
    MORTO
} Estado;

typedef enum
{
    VIDA,
    ALCANCE,
    DANO
} Melhoria;

typedef struct posicao 
{
    float x;
    float y;
} posicao;

typedef struct jogador
{
    char nome[15];
    int vida;
    int vida_max;
    posicao pos;
    float vel;
    float raio;
    int dano;
    float raio_ataque;
    int nivel;
    Estado estado;
} jogador;

typedef struct inimigo
{
    float x;
    float y;
    float vel;
    int vida;
    int vida_max;
    int dano;
    float raio;
    Estado estado;
    int id;
} inimigo;

typedef struct registro
{
    char nome[15];
    int nivel;
    int inimigos_mortos;
    float tempo;
    int pontuacao;
} registro;

typedef struct cabecalho_save
{
    jogador j;
    int quantidade;
    int experiencia;
    int experiencia_max;
    int inimigos_mortos;
    float tempo_total;
    Pilha mochila;  
} cabecalho_save;

int **criarMatriz(int linhas, int colunas) {
    int **matriz = (int **)malloc(linhas * sizeof(int *));
    if (matriz == NULL) return NULL;

    for (int i = 0; i < linhas; i++) {
        matriz[i] = (int *)malloc(colunas * sizeof(int));
        for (int j = 0; j < colunas; j++) {
            matriz[i][j] = 0;
        }
    }
    return matriz;
}

void liberarMatriz(int **matriz, int linhas) {
    for (int i = 0; i < linhas; i++) {
        free(matriz[i]);
    }
    free(matriz);
}

void manterNaTela (float *pos_x, float *pos_y){
  if (*pos_x >= LARGURA_TELA - 25){
    *pos_x = LARGURA_TELA - 25;
  }
  else if (*pos_x <=0 + 25){
    *pos_x = 0 + 25;
  }
  if (*pos_y >= ALTURA_TELA - 25){
    *pos_y = ALTURA_TELA - 25;
  }
  else if (*pos_y <=0 + 25){
    *pos_y = 0 + 25;
  }
}

void criarInimigo (inimigo *inimigos, int capacidade, float x, float y, float vel, int dano, float raio, int *pquantidade, float vida) {
    static int proximo_id = 0;

    if (*pquantidade >= capacidade){
        return;
    }

    float x1, y1;
    int lado = GetRandomValue(0, 3); // 0=cima, 1=baixo, 2=esquerda, 3=direita

    switch (lado)
    {
        case 0: // topo
            x1 = GetRandomValue(0, (int)x);
            y1 = 0;
            break;
        case 1: // baixo
            x1 = GetRandomValue(0, (int)x);
            y1 = y;
            break;
        case 2: // esquerda
            x1 = 0;
            y1 = GetRandomValue(0, (int)y);
            break;
        default: // direita
            x1 = x;
            y1 = GetRandomValue(0, (int)y);
            break;
    }
    inimigos[*pquantidade].x = x1;
    inimigos[*pquantidade].y = y1;
    inimigos[*pquantidade].vel = vel;
    inimigos[*pquantidade].dano = dano;
    inimigos[*pquantidade].raio = raio;
    inimigos[*pquantidade].vida_max = vida;
    inimigos[*pquantidade].vida = vida;
    inimigos[*pquantidade].estado = VIVO;
    inimigos[*pquantidade].id = proximo_id;
    proximo_id++;
    *pquantidade += 1;
}

void apagarInimigo (inimigo **pinimigos, int *pcapacidade, int *pquantidade) {
    for (int i = 0; i < *pquantidade; i++) {
        if ((*pinimigos)[i].estado == MORTO) {
            (*pinimigos)[i] = (*pinimigos)[*pquantidade - 1];
            (*pquantidade)--;
            i--;
        }
    }
}

void reiniciarJogo (jogador *jogador1, inimigo **pinimigos, int *pcapacidade, int *pquantidade, float *tempo, float *tempo_ultimo_dano) {
    jogador1->pos.x = 400;
    jogador1->pos.y = 300;
    jogador1->estado = VIVO;
    jogador1->vida_max = 50;
    jogador1->vida = jogador1->vida_max;
    jogador1->nivel = 0;
    jogador1->dano = 5;
    jogador1->raio_ataque = 180;

    *pquantidade = 0;
    *tempo = 0;
    *tempo_ultimo_dano = 0;

    //Se a quatidade cresceu durante a partida, ela volta ao estado inicial quando reinicia.//    
    if (*pcapacidade > CAPACIDADE_INICIAL){
        inimigo *novo = realloc (*pinimigos, CAPACIDADE_INICIAL * sizeof (inimigo));
        
        if (novo != NULL){
            *pinimigos = novo;
            *pcapacidade = CAPACIDADE_INICIAL;
        }
    }

    criarInimigo(*pinimigos, *pcapacidade, GetScreenWidth(), GetScreenHeight(), 2, 5, 20, pquantidade, 15);
}

void salvarRegistro (const registro *r) {
    FILE *arq = fopen("registro.txt", "a");
    if (arq == NULL) {
        printf("Erro ao abrir o arquivo.");
        return;
    }

    fprintf(arq, "%d %d %.1f %s\n", r->nivel, r->inimigos_mortos, r->tempo, r->nome);
    fclose(arq);
}

registro *carregarRegistro (int *qtd) {
    *qtd = 0;
    FILE *arq = fopen("registro.txt", "r");
    if (arq == NULL) return NULL;

    int cap = 16;
    registro *vetor = malloc (cap * sizeof(registro));
    if (vetor == NULL) {
        fclose(arq);
        return NULL; 
    }

    registro r;
    while (fscanf(arq, "%d %d %f %14[^\n]", &r.nivel, &r.inimigos_mortos, &r.tempo, r.nome) == 4) {
        r.pontuacao = r.inimigos_mortos * 10 + r.nivel * 50 + (int)r.tempo;
        if (*qtd == cap) {
            cap *= 2;
            registro *novo = realloc(vetor, cap * sizeof(registro));
            if (novo == NULL) break;
            vetor = novo;
        }
        vetor[(*qtd)++] = r;
    }
    fclose(arq);
    return vetor;
}

void ordenarRegistro (registro *r, int n) {
    for (int i = 1; i < n; i++) {
        registro chave = r[i];
        int j = i - 1;
        while(j >= 0 && r[j].pontuacao < chave.pontuacao) {
            r[j+1] = r[j];
            j--;
        }
        r[j+1] = chave;
    }
}

bool salvarJogo (const cabecalho_save *cab, const inimigo *inimigos) {
    FILE *arq = fopen("save.bin", "wb");
    if (arq == NULL) return false;
    bool ok = fwrite (cab, sizeof(cabecalho_save), 1, arq) == 1 && fwrite (inimigos, sizeof (inimigo), cab->quantidade, arq) == (size_t)cab->quantidade;
    fclose (arq);
    return ok;
}

bool carregarJogo (cabecalho_save *cab, inimigo *inimigos, int capacidade) {
    FILE *arq = fopen("save.bin", "rb");
    if (arq == NULL) return false;
    bool ok = fread(cab, sizeof(cabecalho_save), 1, arq) == 1 && cab->quantidade >= 0 && cab->quantidade <= capacidade && fread(inimigos, sizeof(inimigo), cab->quantidade, arq) == (size_t)cab->quantidade;
    fclose (arq);
    return ok;
}

void subirNivel (jogador *jogador1, Melhoria caracteristica) {
    switch (caracteristica) {
        case VIDA:
            jogador1->vida_max += 10;
            jogador1->vida += 10;
            break;
        case ALCANCE:
            jogador1->raio_ataque += 10;
            break;
        case DANO:
            jogador1->dano += 3;
            break;
        default: return;
    }
    jogador1->nivel += 1;
}

Direcao direcaoDoJogador (int dx, int dy) {
    static const Direcao tabela[3][3] = {
        {ESQUERDA_CIMA, CIMA, DIREITA_CIMA},
        {ESQUERDA, BAIXO, DIREITA},
        {ESQUERDA_BAIXO, BAIXO, DIREITA_BAIXO}
    };
    return tabela[dy+1][dx+1];
}

Rectangle spriteDoJogador (Direcao d) {
    return (Rectangle) {d * LARGURA_FRAME, 0, LARGURA_FRAME, ALTURA_FRAME};
}

void perseguir (inimigo *inimigos, float x, float y, int *pquantidade) {
    for (int i = 0; i < *pquantidade; i++) {
            float dx = x - inimigos[i].x;
            float dy = y - inimigos[i].y;
            float distancia = sqrtf(dx * dx + dy * dy);

            if (distancia > 0)
            {
                inimigos[i].x += (dx / distancia) * inimigos[i].vel;
                inimigos[i].y += (dy / distancia) * inimigos[i].vel;
            }
    }
}

void separarInimigos(inimigo *inimigos, int quantidade) {
    for (int i = 0; i < quantidade; i++) {
        for (int j = i + 1; j < quantidade; j++) {
            float dx = inimigos[j].x - inimigos[i].x;
            float dy = inimigos[j].y - inimigos[i].y;
            float distancia = sqrtf(dx * dx + dy * dy);
            float distancia_minima = RAIO_INIMIGO * 2;

            if (distancia > 0 && distancia < distancia_minima)
            {
                float sobreposicao = distancia_minima - distancia;
                float empurra_x = (dx / distancia) * (sobreposicao / 2);
                float empurra_y = (dy / distancia) * (sobreposicao / 2);

                inimigos[i].x -= empurra_x;
                inimigos[i].y -= empurra_y;
                inimigos[j].x += empurra_x;
                inimigos[j].y += empurra_y;
            }
        }
    }
}

int inimigoMaisProximo(int *pquantidade, float x, float y, inimigo *inimigos) {
    int maisProximo = -1;
    float menorDistancia = 0.0f;

    for (int i = 0; i < *pquantidade; i++) {

        float dx =  inimigos[i].x - x;
        float dy = inimigos[i].y - y;
        float distancia = sqrtf(dx * dx + dy * dy);

        if (maisProximo == -1 || distancia < menorDistancia) {
            maisProximo = i;
            menorDistancia = distancia;
        }
    }
    return maisProximo;
}

int main(void)
{

    jogador jogador1;
    jogador1.pos.x = 400;
    jogador1.pos.y = 300;
    jogador1.vel = 2.75;
    jogador1.vida_max = 50;
    jogador1.vida = jogador1.vida_max;
    jogador1.raio = 25;
    jogador1.dano = 5;
    jogador1.raio_ataque = 180;
    jogador1.estado = VIVO;
    jogador1.nivel = 0;

    Direcao direcao = BAIXO;

    int experiencia = 0;
    int experiencia_max = 5;
    Pilha mochila;
    pilhaIniciar(&mochila);
    
    int capacidade = CAPACIDADE_INICIAL;

    int efeito_magia_alvo_id = -1;

    //Vetor dinâmico dos inimigos.//
    inimigo *inimigos = malloc (capacidade * sizeof (inimigo));
    if (inimigos == NULL) {
        printf("Erro ao alocar memoria para os inimigos.\n");
        return 1;
    }

    int inimigos_mortos = 0;
    int quantidade = 0;
    int *pquantidade = &quantidade;
    float tempo = 0;
    float tempo_total = 0;
    float tempo_ultimo_dano = 0;
    float tempo_ataque = 0;
    bool gravado = false;
    bool pausaMelhoria = false;

    registro *ranking = NULL;
    int qtd_ranking = 0;
    
    float tempo_magia = -DURACAO_MAGIA;
    float efeito_magia_x = 0;
    float efeito_magia_y = 0;

    do {
        printf("Informe seu nome para que o jogo possa comecar:");
        fgets(jogador1.nome, sizeof(jogador1.nome), stdin);
        jogador1.nome[strcspn(jogador1.nome, "\n")] = '\0';
    } while (strlen (jogador1.nome)== 0);

    InitWindow(LARGURA_TELA, ALTURA_TELA, "Jogo Bom");
    SetTargetFPS(60);

    Texture2D grama = LoadTexture("sprites/grama.png");
    Texture2D cogumelo = LoadTexture("sprites/Cogumelo.png");
    Texture2D mago = LoadTexture("sprites/Mago.png");
    Texture2D magia = LoadTexture("sprites/Magia.png");

    int colunas = LARGURA_TELA / TAMANHO_CELULA;
    int linhas = ALTURA_TELA / TAMANHO_CELULA;
    int **mapa = criarMatriz (linhas, colunas);
    if (mapa == NULL) {
        printf("Erro de alocação");
        return 1;
    }

    criarInimigo(inimigos, capacidade, LARGURA_TELA, ALTURA_TELA, 2, 10, 20, pquantidade, 15);

    while (!WindowShouldClose())
    {
        // Movimentação do Jogador. //
        if (jogador1.estado == VIVO && !pausaMelhoria) {
            tempo_total += GetFrameTime();
            // Salvar jogo.
            if (IsKeyPressed(KEY_F5)) {
                cabecalho_save cab = {jogador1, quantidade, experiencia, experiencia_max, inimigos_mortos, tempo_total, mochila};
                salvarJogo(&cab, inimigos);
            }

            // Carregar jogo.
            if (IsKeyPressed(KEY_F9)) {
                cabecalho_save cab;
                if (carregarJogo(&cab, inimigos, capacidade)) {
                    jogador1 = cab.j;
                    quantidade = cab.quantidade;
                    experiencia = cab.experiencia;
                    experiencia_max = cab.experiencia_max;
                    inimigos_mortos = cab.inimigos_mortos;
                    tempo_total = cab.tempo_total;
                    mochila = cab.mochila;
                }
            }

            if (IsKeyPressed(KEY_Q)) {
                TipoItem item;
                if (pilhaDesempilhar(&mochila, &item)) {
                    if (item == ITEM_CURA) {
                        jogador1.vida += 20;
                        if (jogador1.vida > jogador1.vida_max) jogador1.vida = jogador1.vida_max;
                    } else {
                        experiencia += 2;
                        if (experiencia >= experiencia_max) pausaMelhoria = true;
                    }
                }
            }

            int dx = IsKeyDown(KEY_RIGHT) - IsKeyDown(KEY_LEFT);
            int dy = IsKeyDown(KEY_DOWN) - IsKeyDown(KEY_UP);

            if (dx != 0 || dy != 0) {
                direcao = direcaoDoJogador(dx, dy);
                jogador1.pos.x += dx * jogador1.vel;;
                jogador1.pos.y += dy * jogador1.vel;
            }

        // Atacar inimigos //       
        int alvo = inimigoMaisProximo(pquantidade, jogador1.pos.x, jogador1.pos.y, inimigos);
        if (GetTime() - tempo_ataque >= 1.0f) {
            if (IsKeyPressed(KEY_SPACE)) {
                if (alvo >= 0) {
                    float dx = jogador1.pos.x - inimigos[alvo].x;
                    float dy = jogador1.pos.y - inimigos[alvo].y;
                    float distancia = sqrtf(dx * dx + dy * dy);

                    if (distancia < jogador1.raio_ataque) {
                        inimigos[alvo].vida -= jogador1.dano;
                        tempo_ataque = GetTime();

                        efeito_magia_alvo_id = inimigos[alvo].id;
                        tempo_magia = GetTime();

                        if (inimigos[alvo].vida <= 0) {
                            if (GetRandomValue(0, 99) < 30) {
                                pilhaEmpilhar(&mochila, GetRandomValue(0, 1) ? ITEM_CURA : ITEM_EXP);
                            }
                            inimigos_mortos++;
                            experiencia += 1;
                            if (experiencia >= experiencia_max) {
                                pausaMelhoria = true;
                            }
                        }
                    }
                }
            }
        }

        // Impede que o jogador passe da tela. //
        manterNaTela(&jogador1.pos.x, &jogador1.pos.y);

        // Atribuir estado MORTO a um inimigo //
        for (int i = 0; i < quantidade; i++) {
            if (inimigos[i].vida <= 0) {
                inimigos[i].estado = MORTO;
            }
        }

        // Apaga um inimigo se ele estiver morto //
        apagarInimigo (&inimigos, &capacidade, pquantidade);

        // Nascimento de inimigos com o tempo. //
            tempo += GetFrameTime();
            if (tempo > 2.0f && quantidade < capacidade)
            {
                tempo = 0;
                criarInimigo(inimigos, capacidade, LARGURA_TELA, ALTURA_TELA , 2, 5, 20, pquantidade, 15);
            }

            perseguir(inimigos, jogador1.pos.x, jogador1.pos.y, pquantidade);
            separarInimigos(inimigos, quantidade);

            if (GetTime() - tempo_ultimo_dano >= 2.0f) {

                int dano_acumulado = 0;
                bool levou_dano = false;

                for (int i = 0; i < quantidade; i++) {    
                    float dx = jogador1.pos.x - inimigos[i].x;
                    float dy = jogador1.pos.y - inimigos[i].y;
                    float distancia = sqrtf(dx * dx + dy * dy);
                    if (distancia <= (jogador1.raio + inimigos[i].raio)) {
                        dano_acumulado += inimigos[i].dano;
                        levou_dano = true;
                    }
                }
                if (levou_dano) {
                    jogador1.vida -= dano_acumulado;
                    tempo_ultimo_dano = GetTime();

                    if (jogador1.vida <= 0) {
                        jogador1.vida = 0;
                        jogador1.estado = MORTO;
                    }
                }
            }
    } else if (jogador1.estado == VIVO && pausaMelhoria) {
            if (IsKeyPressed(KEY_ONE)) {
                subirNivel(&jogador1, VIDA);
                experiencia = 0;
                experiencia_max = experiencia_max * 1.5;
                pausaMelhoria = false;
        } else if (IsKeyPressed(KEY_TWO)) {
                subirNivel(&jogador1, DANO);
                experiencia = 0;
                experiencia_max = experiencia_max * 1.5;
                pausaMelhoria = false;
        } else if (IsKeyPressed(KEY_THREE)) {
                subirNivel(&jogador1, ALCANCE);
                experiencia = 0;
                experiencia_max = experiencia_max * 1.5;
                pausaMelhoria = false;
        }
        } else {
            if (!gravado) {
                registro r;
                snprintf(r.nome, sizeof(r.nome), "%s", jogador1.nome);
                r.nivel = jogador1.nivel;
                r.inimigos_mortos = inimigos_mortos;
                r.tempo = tempo_total;
                r.pontuacao = r.inimigos_mortos * 10 + r.nivel * 50 + (int)r.tempo;
                salvarRegistro(&r);

                free(ranking);
                ranking = carregarRegistro(&qtd_ranking);
                ordenarRegistro(ranking, qtd_ranking);
                gravado = true;
            }

            if (IsKeyPressed(KEY_ENTER)) {
                reiniciarJogo(&jogador1, &inimigos, &capacidade, pquantidade, &tempo, &tempo_ultimo_dano);
                inimigos_mortos = 0;
                tempo_total = 0;
                experiencia = 0;
                experiencia_max = 5;
                gravado = false;
                pilhaIniciar(&mochila);
            }
        }  

            BeginDrawing();
            ClearBackground(LIME);

            for (int i = 0; i < linhas; i++) {
                for (int j = 0; j < colunas; j++) {
                    DrawTexture(grama, j * TAMANHO_CELULA, i * TAMANHO_CELULA, WHITE);
                }
            }

            if (jogador1.estado == VIVO && !pausaMelhoria) {
                DrawText(jogador1.nome, 5, 10, 35, WHITE);
                DrawText(TextFormat ("%d|%d", jogador1.vida, jogador1.vida_max), 5, 50, 35, WHITE);
                DrawText(TextFormat ("Nivel:%d Exp:%d|%d",jogador1.nivel , experiencia, experiencia_max), 5, 90, 35, WHITE);
                DrawText("F5 para salvar | F9 para carregar", 5, ALTURA_TELA - 35, 35, WHITE);
                DrawCircle(jogador1.pos.x, jogador1.pos.y, jogador1.raio_ataque, Fade(SKYBLUE, 0.05f));
                DrawCircleLines(jogador1.pos.x, jogador1.pos.y, jogador1.raio_ataque, PURPLE);
                Rectangle origemJogador = spriteDoJogador(direcao);
                Rectangle destinoJogador = {
                    jogador1.pos.x,
                    jogador1.pos.y,
                    jogador1.raio * ESCALA_JOGADOR,
                    jogador1.raio * ESCALA_JOGADOR
                };
                Vector2 origemRotacaoJogador = { destinoJogador.width / 2, destinoJogador.height / 2 };

                DrawTexturePro(mago, origemJogador, destinoJogador, origemRotacaoJogador, 0.0f, WHITE);
                
                for (int i = 0; i < quantidade; i++)
                {
                    Rectangle origem = { 0, 0, (float)cogumelo.width, (float)cogumelo.height };
                    Rectangle destino = {
                        inimigos[i].x,
                        inimigos[i].y,
                        inimigos[i].raio * 2.5,
                        inimigos[i].raio * 2.5
                    };
                    Vector2 origemRotacao = { inimigos[i].raio, inimigos[i].raio }; // centraliza a textura na posição

                    DrawTexturePro(cogumelo, origem, destino, origemRotacao, 0.0f, WHITE);

                    //Mostra a vida dos inimigos//
                    DrawText(TextFormat("%d", inimigos[i].vida), inimigos[i].x + 10, inimigos[i].y + 15, 20, WHITE);
                }
                if (GetTime() - tempo_magia <= DURACAO_MAGIA) {
                    for (int i = 0; i < quantidade; i++) {
                        if (inimigos[i].id == efeito_magia_alvo_id) {
                            Rectangle origemMagia = { 0, 0, (float)magia.width, (float)magia.height };
                            Rectangle destinoMagia = {
                                inimigos[i].x + 7,
                                inimigos[i].y + 7,
                                inimigos[i].raio * 2.5f,
                                inimigos[i].raio * 2.5f
                            };
                            Vector2 origemRotacaoMagia = { destinoMagia.width / 2, destinoMagia.height / 2 };

                            DrawTexturePro(magia, origemMagia, destinoMagia, origemRotacaoMagia, 0.0f, WHITE);
                            break;
                        }
                    }
                }

                for (int i = 0; i < mochila.quantidade; i++) {
                    Color cor = (mochila.itens[i] == ITEM_CURA) ? RED : PURPLE;
                    DrawRectangle(LARGURA_TELA - 50, ALTURA_TELA - 50 - i * 40, 30, 30, cor);
                }
                DrawText("Q: usar item", LARGURA_TELA - 220, ALTURA_TELA - 35, 25, WHITE);
                
            } else if (jogador1.estado == VIVO && pausaMelhoria) {
                    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.6f));

                    const char *titulo = "ESCOLHA UMA MELHORIA";
                    int fontSizeTitulo = 40;
                    int larguraTitulo = MeasureText(titulo, fontSizeTitulo);
                    DrawText(titulo, GetScreenWidth()/2 - larguraTitulo/2, 200, fontSizeTitulo, WHITE);

                    DrawText("[1] Vida       +10 vida maxima", GetScreenWidth()/2 - 150, 280, 25, WHITE);
                    DrawText("[2] Dano       +3 dano",         GetScreenWidth()/2 - 150, 320, 25, WHITE);
                    DrawText("[3] Alcance    +10 raio de ataque", GetScreenWidth()/2 - 150, 360, 25, WHITE);
            } else {
                const char *msg = "CORROMPIDO";
                int fontSize = 60;
                int largura = MeasureText(msg, fontSize);
                DrawText(msg, GetScreenWidth()/2 - largura/2, GetScreenHeight()/2 - fontSize/2, fontSize, MAROON);

                const char *msg2 = "Aperte ENTER para reiniciar";
                int fontSize2 = 25;
                int largura2 = MeasureText(msg2, fontSize2);
                DrawText(msg2, GetScreenWidth()/2 - largura2/2, GetScreenHeight()/2 + fontSize, fontSize2, WHITE);
                DrawText(TextFormat("Nível:%d", jogador1.nivel), (GetScreenWidth()/2) - largura/10, (GetScreenHeight()/2) + fontSize2, fontSize2, WHITE);
                DrawText("TOP 5", 20, 20, 20, GOLD);
                for (int i = 0; i < qtd_ranking && i < 5; i++) {
                    DrawText(TextFormat("%d. %s  Pts:%d  Nv:%d  Mortos:%d  %.0fs", i + 1, ranking[i].nome, ranking[i].pontuacao, ranking[i].nivel, ranking[i].inimigos_mortos, ranking[i].tempo), 20, 60 + i * 30, 22, WHITE);
                }
                DrawCircle(jogador1.pos.x, jogador1.pos.y, jogador1.raio, GRAY);
            }   
            EndDrawing();      

    }    
    free(inimigos);
    free(ranking);
    liberarMatriz(mapa, linhas);
    UnloadTexture(grama);
    UnloadTexture(cogumelo);
    UnloadTexture(mago);
    UnloadTexture(magia);

    CloseWindow();

    return 0;
}