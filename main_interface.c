/*
 * Compilacao (Linux, exemplo):
 *   gcc main_interface.c -o main_interface $(pkg-config --cflags --libs \
 *       allegro-5 allegro_main-5 allegro_font-5 allegro_ttf-5 \
 *       allegro_image-5 allegro_primitives-5 allegro_audio-5 allegro_acodec-5)
 *
 * Compilacao (Windows, MinGW gcc + Allegro em C:\Users\Usuario\allegro5):
 *   gcc main_interface.c -o main_interface.exe -I"C:\Users\Usuario\allegro5\include" -L"C:\Users\Usuario\allegro5\lib" -lallegro_acodec -lallegro_audio -lallegro_primitives -lallegro_image -lallegro_ttf -lallegro_font -lallegro_main -lallegro
 *
 *   (as DLLs de C:\Users\Usuario\allegro5\bin precisam estar no PATH
 *    ou na mesma pasta do .exe)
 */

#include <stdio.h>
#include <stdbool.h>

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_ttf.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_acodec.h>

#define TELA_MENU_INICIAL 0
#define TELA_ESCOLHER_QTD_DE_CARTAS 1
#define TELA_JOGANDO_ESCOLHA_1 2 // Aguardando clique na 1ª carta
#define TELA_JOGANDO_ESCOLHA_2 3 // Aguardando clique na 2ª carta
#define TELA_MOSTRANDO_PAR 4     // Pausa visual (ex: 1.0 segundo) antes de virar/esconder
#define TELA_FIM_DE_JOGO 5

/* structs */
typedef struct
{
    ALLEGRO_TIMER *timer;
    ALLEGRO_EVENT_QUEUE *fila;
    ALLEGRO_FONT *fonte;
    ALLEGRO_FONT *fonte_menor;
} GameState;

typedef struct
{
    int totalCartas;
    int linhas;
    int colunas;
} Configuracao;

typedef struct
{
    Configuracao config;
    int **cartas;
    int **estado;
    int pontos;
    int paresEncontrados;
    int vinculadoAoSave;

} Jogo;

// variaveis globais
/* ---------- Configuracoes ---------- */
float LARGURA_TELA = 800;
float ALTURA_TELA = 600;
float FPS = 60;

int mouseStateAnterior = 0;

char arquivoSave[] = "jogo_da_memoria.bin";
int assinaturaSave = 1296387407;
int versaoSave = 2;

int pontosPorAcerto = 10;
int pontosPorErro = 2;

int cartaOculta = 0;
int cartaVirada = 1;
int cartaEncontrada = 2;

int fimVoltarMenu = 0;
int fimSair = 1;
int fimJogarNovamente = 2;

int tela = TELA_MENU_INICIAL;
Jogo jogo = {0};
bool rodando = true;
ALLEGRO_BITMAP *cartas[22];

// 3. MATRIZES DINÂMICAS
void liberarMatriz(int **matriz, int linhas)
{
    if (matriz == NULL)
        return;
    for (int i = 0; i < linhas; i++)
    {
        free(matriz[i]);
    }
    free(matriz);
}

int **alocarMatriz(int linhas, int colunas)
{
    int **matriz = calloc((size_t)linhas, sizeof(int *));
    if (matriz == NULL)
        return NULL;

    for (int i = 0; i < linhas; i++)
    {
        matriz[i] = calloc((size_t)colunas, sizeof(int));
        if (matriz[i] == NULL)
        {
            liberarMatriz(matriz, linhas); // linhas não alocadas são NULL
            return NULL;
        }
    }
    return matriz;
}

void liberarJogo(Jogo *jogo)
{
    liberarMatriz(jogo->cartas, jogo->config.linhas);
    liberarMatriz(jogo->estado, jogo->config.linhas);
    jogo->cartas = NULL;
    jogo->estado = NULL;
}

int alocarJogo(Jogo *jogo)
{
    jogo->cartas = alocarMatriz(jogo->config.linhas, jogo->config.colunas);
    jogo->estado = alocarMatriz(jogo->config.linhas, jogo->config.colunas);
    if (jogo->cartas == NULL || jogo->estado == NULL)
    {
        liberarJogo(jogo);
        return 0;
    }
    return 1;
}

void zerarJogo(Jogo *jogo)
{
    Jogo vazio = {0};
    *jogo = vazio;
}

// 4. NOVO JOGO
int definirLayout(Configuracao *config)
{
    switch (config->totalCartas)
    {
    case 18:
        config->linhas = 3;
        config->colunas = 6;
        return 1;
    case 20:
        config->linhas = 4;
        config->colunas = 5;
        return 1;
    case 22:
        config->linhas = 2;
        config->colunas = 11;
        return 1;
    default:
        return 0;
    }
}

/*
 * Cria um novo jogo: pontuação zerada, todas as cartas ocultas e
 * os pares distribuídos aleatoriamente na matriz.
 *
 * Embaralhamento (Fisher-Yates): primeiro as cartas são colocadas em
 * ordem (1,1,2,2,3,3,...) e depois cada posição troca de lugar com uma
 * posição sorteada. Assim cada valor aparece exatamente duas vezes.
 * A posição "i" do tabuleiro corresponde a linha i / colunas e
 * coluna i % colunas.
 */
int criarNovoJogo(Jogo *jogo, Configuracao config)
{
    zerarJogo(jogo);
    jogo->config = config;

    /* calloc zera as matrizes, então todas as cartas começam ocultas (0). */
    if (!alocarJogo(jogo))
        return 0;

    int total = config.totalCartas;
    int colunas = config.colunas;

    for (int i = 0; i < total; i++)
    {
        jogo->cartas[i / colunas][i % colunas] = i / 2 + 1;
    }

    for (int i = total - 1; i > 0; i--)
    {
        int j = rand() % (i + 1);
        int *a = &jogo->cartas[i / colunas][i % colunas];
        int *b = &jogo->cartas[j / colunas][j % colunas];
        int temp = *a;
        *a = *b;
        *b = temp;
    }
    return 1;
}

int jogoTerminou(Jogo *jogo)
{
    return jogo->paresEncontrados == jogo->config.totalCartas / 2;
}

// 5. SALVAR E CARREGAR (ARQUIVO BINÁRIO)
int existeJogoSalvo(void)
{
    FILE *arquivo = fopen(arquivoSave, "rb");
    if (arquivo == NULL)
        return 0;
    fclose(arquivo);
    return 1;
}

int salvarJogo(Jogo *jogo)
{
    FILE *arquivo = fopen(arquivoSave, "wb");
    if (arquivo == NULL)
        return 0;

    size_t colunas = (size_t)jogo->config.colunas;

    int ok = fwrite(&assinaturaSave, sizeof(int), 1, arquivo) == 1 &&
             fwrite(&versaoSave, sizeof(int), 1, arquivo) == 1 &&
             fwrite(&jogo->config, sizeof(Configuracao), 1, arquivo) == 1 &&
             fwrite(&jogo->pontos, sizeof(int), 1, arquivo) == 1;

    for (int i = 0; ok && i < jogo->config.linhas; i++)
    {
        ok = fwrite(jogo->cartas[i], sizeof(int), colunas, arquivo) == colunas;
    }
    for (int i = 0; ok && i < jogo->config.linhas; i++)
    {
        ok = fwrite(jogo->estado[i], sizeof(int), colunas, arquivo) == colunas;
    }

    if (fclose(arquivo) != 0)
        ok = 0;
    if (!ok)
    {
        remove(arquivoSave); // não deixa um arquivo pela metade
        return 0;
    }

    jogo->vinculadoAoSave = 1;
    return 1;
}

int validarJogoCarregado(Jogo *jogo)
{
    Configuracao *config = &jogo->config;
    int pares = config->totalCartas / 2;
    int totalEncontradas = 0;

    for (int i = 0; i < config->linhas; i++)
    {
        for (int j = 0; j < config->colunas; j++)
        {
            int valor = jogo->cartas[i][j];
            int estado = jogo->estado[i][j];

            if (valor < 1 || valor > pares)
                return 0;
            if (estado != cartaOculta && estado != cartaEncontrada)
                return 0;
            if (estado == cartaEncontrada)
                totalEncontradas++;
        }
    }

    for (int valor = 1; valor <= pares; valor++)
    {
        int ocorrencias = 0;
        int encontradas = 0;
        for (int i = 0; i < config->linhas; i++)
        {
            for (int j = 0; j < config->colunas; j++)
            {
                if (jogo->cartas[i][j] == valor)
                {
                    ocorrencias++;
                    if (jogo->estado[i][j] == cartaEncontrada)
                        encontradas++;
                }
            }
        }
        if (ocorrencias != 2)
            return 0;
        if (encontradas != 0 && encontradas != 2)
            return 0;
    }

    jogo->paresEncontrados = totalEncontradas / 2;
    return !jogoTerminou(jogo); // um jogo já terminado não deveria estar salvo
}

int carregarJogo(Jogo *jogo)
{
    zerarJogo(jogo);

    FILE *arquivo = fopen(arquivoSave, "rb");
    if (arquivo == NULL)
        return 0;

    int assinatura = 0;
    int versao = 0;
    int ok = fread(&assinatura, sizeof(int), 1, arquivo) == 1 &&
             fread(&versao, sizeof(int), 1, arquivo) == 1 &&
             assinatura == assinaturaSave &&
             versao == versaoSave &&
             fread(&jogo->config, sizeof(Configuracao), 1, arquivo) == 1 &&
             fread(&jogo->pontos, sizeof(int), 1, arquivo) == 1;

    if (ok)
    {
        Configuracao esperada = {0};
        esperada.totalCartas = jogo->config.totalCartas;
        ok = definirLayout(&esperada) &&
             esperada.linhas == jogo->config.linhas &&
             esperada.colunas == jogo->config.colunas;
    }
    if (!ok)
    {
        jogo->config.linhas = 0;
    }
    else
    {
        ok = alocarJogo(jogo);
    }

    size_t colunas = (size_t)jogo->config.colunas;
    for (int i = 0; ok && i < jogo->config.linhas; i++)
    {
        ok = fread(jogo->cartas[i], sizeof(int), colunas, arquivo) == colunas;
    }
    for (int i = 0; ok && i < jogo->config.linhas; i++)
    {
        ok = fread(jogo->estado[i], sizeof(int), colunas, arquivo) == colunas;
    }
    if (ok)
        ok = (fgetc(arquivo) == EOF); // não pode sobrar nada no arquivo

    fclose(arquivo);

    if (ok)
        ok = validarJogoCarregado(jogo);
    if (!ok)
    {
        liberarJogo(jogo);
        return 0;
    }

    jogo->vinculadoAoSave = 1;
    return 1;
}

/* ---------- Funcao auxiliar de verificacao ---------- */
static bool inicializar(bool ok, const char *descricao)
{
    if (!ok)
    {
        fprintf(stderr, "Erro ao inicializar: %s\n", descricao);
        return false;
    }
    return true;
}

void desenharBotao(ALLEGRO_FONT *fonte, float x, float y, float w, float h, const char *texto)
{
    al_draw_filled_rounded_rectangle(x, y, x + w, y + h, 10, 10, al_map_rgb(82, 0, 112));
    al_draw_rounded_rectangle(x, y, x + w, y + h, 10, 10, al_map_rgb(160, 60, 200), 2);
    al_draw_text(fonte, al_map_rgb(255, 255, 255),
                 x + w / 2.0f, y + 10,
                 ALLEGRO_ALIGN_CENTRE, texto);
}

bool clicouNoBotao(ALLEGRO_MOUSE_STATE mouse, float x1, float y1, float x2, float y2)
{
    return mouseStateAnterior == 1 && mouse.buttons == 0 && mouse.x >= x1 && mouse.x <= x2 && mouse.y >= y1 && mouse.y <= y2;
}

void logicaTelaInicial(GameState *gameState)
{
    ALLEGRO_MOUSE_STATE mouse;
    al_get_mouse_state(&mouse);

    al_draw_text(gameState->fonte, al_map_rgb(255, 255, 255),
                 LARGURA_TELA / 2, 100,
                 ALLEGRO_ALIGN_CENTRE, "Jogo da Memoria - Allegro 5");

    int largura_botao = 200;
    int altura_botao = 50;

    int x1 = LARGURA_TELA / 2 - largura_botao / 2;
    int x2 = x1 + largura_botao;

    int y = 200;

    desenharBotao(gameState->fonte_menor, x1, y, largura_botao, altura_botao, "Novo Jogo");
    if (clicouNoBotao(mouse, x1, y, x2, y + altura_botao))
    {
        tela = TELA_ESCOLHER_QTD_DE_CARTAS;
        return;
    }

    y += altura_botao + 10;

    if (existeJogoSalvo())
    {
        desenharBotao(gameState->fonte_menor, x1, y, largura_botao, altura_botao, "Carregar Jogo");
        if (clicouNoBotao(mouse, x1, y, x2, y + altura_botao))
        {
            carregarJogo(&jogo);
            tela = TELA_JOGANDO_ESCOLHA_1;
            return;
        }
    }

    y += altura_botao + 10;

    desenharBotao(gameState->fonte_menor, x1, y, largura_botao, altura_botao, "Sair");
    if (clicouNoBotao(mouse, x1, y, x2, y + altura_botao))
    {
        rodando = 0;
        return;
    }
}

void qtd_Cartas(GameState *gameState)
{
    ALLEGRO_MOUSE_STATE mouse;
    al_get_mouse_state(&mouse);

    al_draw_text(gameState->fonte, al_map_rgb(255, 255, 255),
                 LARGURA_TELA / 2, 100,
                 ALLEGRO_ALIGN_CENTRE, "Escolha a Quantidade de Cartas");

    int largura_botao = 200;
    int altura_botao = 50;

    int x1 = LARGURA_TELA / 2 - largura_botao / 2;
    int x2 = x1 + largura_botao;

    int y = 200;
    desenharBotao(gameState->fonte_menor, x1, y, largura_botao, altura_botao, "18 cartas");
    if (clicouNoBotao(mouse, x1, y, x2, y + altura_botao))
    {
        Configuracao conf;
        conf.totalCartas = 18;
        definirLayout(&conf);
        criarNovoJogo(&jogo, conf);
        tela = TELA_JOGANDO_ESCOLHA_1;
        return;
    }

    y += altura_botao + 10;

    desenharBotao(gameState->fonte_menor, x1, y, largura_botao, altura_botao, "20 cartas");
    if (clicouNoBotao(mouse, x1, y, x2, y + altura_botao))
    {
        Configuracao conf;
        conf.totalCartas = 20;
        definirLayout(&conf);
        criarNovoJogo(&jogo, conf);
        tela = TELA_JOGANDO_ESCOLHA_1;
        return;
    }

    y += altura_botao + 10;

    desenharBotao(gameState->fonte_menor, x1, y, largura_botao, altura_botao, "22 cartas");
    if (clicouNoBotao(mouse, x1, y, x2, y + altura_botao))
    {
        Configuracao conf;
        conf.totalCartas = 22;
        definirLayout(&conf);
        criarNovoJogo(&jogo, conf);
        tela = TELA_JOGANDO_ESCOLHA_1;
        return;
    }

    y += altura_botao + 10;

    desenharBotao(gameState->fonte_menor, x1, y, largura_botao, altura_botao, "Sair");
    if (clicouNoBotao(mouse, x1, y, x2, y + altura_botao))
    {
        rodando = 0;
        return;
    }
}

void tela_Jogo(GameState *gameState)
{
    ALLEGRO_MOUSE_STATE mouse;
    al_get_mouse_state(&mouse);

    int altura_carta = 112;
    int largura_carta = 65;
    int x = 0, y = 0;

    int largura_total = (jogo.config.colunas * (largura_carta + 5)) - 5;
    x = LARGURA_TELA / 2 - largura_total / 2;

    int altura_total = (jogo.config.linhas * (altura_carta + 5)) - 5;
    y = ALTURA_TELA / 2 - altura_total / 2;

    for (int i = 0; i < jogo.config.linhas; i++)
    {
        for (int j = 0; j < jogo.config.colunas; j++)
        {

            int estado = jogo.estado[i][j];
            if (estado == cartaVirada)
            {
                int numero = jogo.cartas[i][j];
                al_draw_scaled_bitmap(cartas[numero], 0, 0, 1664, 2880, x, y, largura_carta, altura_carta, 0);
            }
            else if (estado != cartaEncontrada)
            {
                al_draw_filled_rounded_rectangle(x, y, x + largura_carta, y + altura_carta, 10, 10, al_map_rgb(82, 0, 112));
                if (clicouNoBotao(mouse, x, y, x + largura_carta, y + altura_carta))
                {
                    jogo.estado[i][j] = cartaVirada;
                }
            }

            x += largura_carta + 5;
        }
        x = LARGURA_TELA / 2 - largura_total / 2;

        y += altura_carta + 5;
    }
}

void gameloop(GameState *gameState)

{
    bool redesenhar = true;
    ALLEGRO_EVENT evento;

    al_start_timer(gameState->timer);

    while (rodando)
    {
        al_wait_for_event(gameState->fila, &evento);

        switch (evento.type)
        {
        case ALLEGRO_EVENT_TIMER:
            /* TODO: atualizar a logica do jogo aqui */
            redesenhar = true;
            break;

        case ALLEGRO_EVENT_KEY_DOWN:
            if (evento.keyboard.keycode == ALLEGRO_KEY_ESCAPE)
                rodando = false;
            /* TODO: tratar demais teclas aqui */
            break;

        case ALLEGRO_EVENT_MOUSE_BUTTON_DOWN:
            /* TODO: tratar cliques (evento.mouse.x, evento.mouse.y) */
            break;

        case ALLEGRO_EVENT_DISPLAY_CLOSE:
            rodando = false;
            break;
        }

        /* ---------- Desenho ---------- */
        if (redesenhar && al_is_event_queue_empty(gameState->fila))
        {
            redesenhar = false;

            al_clear_to_color(al_map_rgb(0, 0, 0));

            // desenha a tela inicial, e processa os botoes selecionados
            switch (tela)
            {
            case TELA_MENU_INICIAL:
                logicaTelaInicial(gameState);
                break;

            case TELA_ESCOLHER_QTD_DE_CARTAS:
                qtd_Cartas(gameState);
                break;

            case TELA_JOGANDO_ESCOLHA_1:
                tela_Jogo(gameState);
                break;

            default:
                break;
            }

            al_flip_display();

            ALLEGRO_MOUSE_STATE mouse;
            al_get_mouse_state(&mouse);
            mouseStateAnterior = mouse.buttons;
        }
    }
}

int main(void)
{

    if (!inicializar(al_init(), "allegro"))
        return 1;
    if (!inicializar(al_install_keyboard(), "teclado"))
        return 1;
    if (!inicializar(al_install_mouse(), "mouse"))
        return 1;
    if (!inicializar(al_init_font_addon(), "addon de fontes"))
        return 1;
    if (!inicializar(al_init_ttf_addon(), "addon ttf"))
        return 1;
    if (!inicializar(al_init_image_addon(), "addon de imagens"))
        return 1;
    if (!inicializar(al_init_primitives_addon(), "addon de primitivas"))
        return 1;
    if (!inicializar(al_install_audio(), "audio"))
        return 1;
    if (!inicializar(al_init_acodec_addon(), "codecs de audio"))
        return 1;
    if (!inicializar(al_reserve_samples(16), "reserva de samples"))
        return 1;

    ALLEGRO_DISPLAY *display = al_create_display(LARGURA_TELA, ALTURA_TELA);
    if (!inicializar(display != NULL, "display"))
        return 1;
    al_set_window_title(display, "Jogo da Memoria");

    ALLEGRO_TIMER *timer = al_create_timer(1.0 / FPS);
    if (!inicializar(timer != NULL, "timer"))
    {
        al_destroy_display(display);
        return 1;
    }

    ALLEGRO_EVENT_QUEUE *fila = al_create_event_queue();
    if (!inicializar(fila != NULL, "fila de eventos"))
    {
        al_destroy_timer(timer);
        al_destroy_display(display);
        return 1;
    }

    ALLEGRO_FONT *fonte = al_load_ttf_font("bloodcrow.ttf", 40, 0);
    //    ALLEGRO_FONT *fonte = al_create_builtin_font();
    if (!inicializar(fonte != NULL, "fonte"))
    {
        al_destroy_event_queue(fila);
        al_destroy_timer(timer);
        al_destroy_display(display);
        return 1;
    }

    ALLEGRO_FONT *fonte_menor = al_load_ttf_font("bloodcrow.ttf", 21, 0);
    if (!inicializar(fonte_menor != NULL, "fonte"))
    {
        al_destroy_event_queue(fila);
        al_destroy_timer(timer);
        al_destroy_display(display);
        return 1;
    }

    cartas[0] = al_load_bitmap("Tarot Cats/0. The Fool.png");
    cartas[1] = al_load_bitmap("Tarot Cats/1. The Magician.png");
    cartas[2] = al_load_bitmap("Tarot Cats/2. The Priestess.png");
    cartas[3] = al_load_bitmap("Tarot Cats/3. The Empress.png");
    cartas[4] = al_load_bitmap("Tarot Cats/4. The Emperor.png");
    cartas[5] = al_load_bitmap("Tarot Cats/5. The Hierophant.png");
    cartas[6] = al_load_bitmap("Tarot Cats/6. The Lovers.png");
    cartas[7] = al_load_bitmap("Tarot Cats/7. The Chariot.png");
    cartas[8] = al_load_bitmap("Tarot Cats/8. Justice.png");
    cartas[9] = al_load_bitmap("Tarot Cats/9. The Hermit.png");
    cartas[10] = al_load_bitmap("Tarot Cats/10. Wheel of Fortune.png");
    cartas[11] = al_load_bitmap("Tarot Cats/11. Strength.png");
    cartas[12] = al_load_bitmap("Tarot Cats/12. The Hanged Man.png");
    cartas[13] = al_load_bitmap("Tarot Cats/13. Death.png");
    cartas[14] = al_load_bitmap("Tarot Cats/14. Temperance.png");
    cartas[15] = al_load_bitmap("Tarot Cats/15. The Devil.png");
    cartas[16] = al_load_bitmap("Tarot Cats/16. The Star.png");
    cartas[17] = al_load_bitmap("Tarot Cats/17. The Tower.png");
    cartas[18] = al_load_bitmap("Tarot Cats/18. The Moon.png");
    cartas[19] = al_load_bitmap("Tarot Cats/19. The Sun.png");
    cartas[20] = al_load_bitmap("Tarot Cats/20. Judgement.png");
    cartas[21] = al_load_bitmap("Tarot Cats/21. The World.png");

    al_register_event_source(fila, al_get_display_event_source(display));
    al_register_event_source(fila, al_get_timer_event_source(timer));
    al_register_event_source(fila, al_get_keyboard_event_source());
    al_register_event_source(fila, al_get_mouse_event_source());

    /* ---------- Loop principal ---------- */
    GameState gameState = {timer, fila, fonte, fonte_menor};
    gameloop(&gameState);

    /* ---------- Liberacao dos recursos ---------- */
    al_destroy_font(fonte);
    al_destroy_event_queue(fila);
    al_destroy_timer(timer);
    al_destroy_display(display);
    for (int i = 0; i < 22; i++)
    {
        al_destroy_bitmap(cartas[i]);
    }
    al_uninstall_audio();

    return 0;
}
