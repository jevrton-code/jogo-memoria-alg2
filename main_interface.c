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

/* ---------- Configuracoes ---------- */
float LARGURA_TELA = 800;
float ALTURA_TELA = 600;
float FPS = 60;

/* ---------- Funcao auxiliar de verificacao ---------- */
static bool inicializar(bool ok, const char *descricao)
{
    if (!ok) {
        fprintf(stderr, "Erro ao inicializar: %s\n", descricao);
        return false;
    }
    return true;
}

typedef struct {
    ALLEGRO_TIMER *timer;
    ALLEGRO_EVENT_QUEUE *fila;
    ALLEGRO_FONT *fonte;
} GameState;

void gameloop(GameState *gameState) {
    bool rodando = true;
    bool redesenhar = true;
    ALLEGRO_EVENT evento;

    al_start_timer(gameState->timer);

    while (rodando) {
        al_wait_for_event(gameState->fila, &evento);

        switch (evento.type) {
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
        if (redesenhar && al_is_event_queue_empty(gameState->fila)) {
            redesenhar = false;

            al_clear_to_color(al_map_rgb(0, 0, 0));

            /* TODO: desenhar o jogo aqui */
            al_draw_text(gameState->fonte, al_map_rgb(255, 255, 255),
                         LARGURA_TELA / 2, ALTURA_TELA / 2,
                         ALLEGRO_ALIGN_CENTRE, "Jogo da Memoria - Allegro 5");

            al_flip_display();
        }
    }
}

int main(void)
{
    if (!inicializar(al_init(), "allegro")) return 1;
    if (!inicializar(al_install_keyboard(), "teclado")) return 1;
    if (!inicializar(al_install_mouse(), "mouse")) return 1;
    if (!inicializar(al_init_font_addon(), "addon de fontes")) return 1;
    if (!inicializar(al_init_ttf_addon(), "addon ttf")) return 1;
    if (!inicializar(al_init_image_addon(), "addon de imagens")) return 1;
    if (!inicializar(al_init_primitives_addon(), "addon de primitivas")) return 1;
    if (!inicializar(al_install_audio(), "audio")) return 1;
    if (!inicializar(al_init_acodec_addon(), "codecs de audio")) return 1;
    if (!inicializar(al_reserve_samples(16), "reserva de samples")) return 1;

    ALLEGRO_DISPLAY *display = al_create_display(LARGURA_TELA, ALTURA_TELA);
    if (!inicializar(display != NULL, "display")) return 1;
    al_set_window_title(display, "Jogo da Memoria");

    ALLEGRO_TIMER *timer = al_create_timer(1.0 / FPS);
    if (!inicializar(timer != NULL, "timer")) {
        al_destroy_display(display);
        return 1;
    }

    ALLEGRO_EVENT_QUEUE *fila = al_create_event_queue();
    if (!inicializar(fila != NULL, "fila de eventos")) {
        al_destroy_timer(timer);
        al_destroy_display(display);
        return 1;
    }

    ALLEGRO_FONT *fonte = al_create_builtin_font();
    if (!inicializar(fonte != NULL, "fonte")) {
        al_destroy_event_queue(fila);
        al_destroy_timer(timer);
        al_destroy_display(display);
        return 1;
    }

    al_register_event_source(fila, al_get_display_event_source(display));
    al_register_event_source(fila, al_get_timer_event_source(timer));
    al_register_event_source(fila, al_get_keyboard_event_source());
    al_register_event_source(fila, al_get_mouse_event_source());

    /* ---------- Loop principal ---------- */
    GameState gameState = {timer, fila, fonte};
    gameloop(&gameState);

    /* ---------- Liberacao dos recursos ---------- */
    al_destroy_font(fonte);
    al_destroy_event_queue(fila);
    al_destroy_timer(timer);
    al_destroy_display(display);
    al_uninstall_audio();

    return 0;
}
