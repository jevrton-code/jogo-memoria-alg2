/*
 * JOGO DA MEMÓRIA - Trabalho Prático de Algoritmos II (UTFPR - Dois Vizinhos)
 *
 * Organização do código:
 *   1. Valores fixos do jogo e registros (structs)
 *   2. Utilidades de tela e de entrada segura do teclado
 *   3. Alocação e liberação das matrizes dinâmicas
 *   4. Criação de um novo jogo (distribuição e embaralhamento das cartas)
 *   5. Salvar e carregar o jogo (arquivo binário)
 *   6. Exibição do tabuleiro
 *   7. Lógica da partida (turnos, pontuação e fim de jogo)
 *   8. Menus e função main
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

// 1. VALORES FIXOS DO JOGO E REGISTROS
char arquivoSave[] = "jogo_da_memoria.bin";
int assinaturaSave = 1296387407;
int versaoSave = 1;

int pontosPorAcerto = 10;
int pontosPorErro = 2;
int vidasIniciais = 10;

int cartaOculta = 0;
int cartaVirada = 1;
int cartaEncontrada = 2;

int fimVoltarMenu = 0;
int fimSair = 1;
int fimJogarNovamente = 2;

typedef struct {
    int totalCartas;
    int linhas;
    int colunas;
    int modoVidas;
} Configuracao;

typedef struct {
    Configuracao config;
    int **cartas;
    int **estado;
    int pontos;
    int vidas;
    int paresEncontrados;
    int vinculadoAoSave;
} Jogo;

// 2. UTILIDADES DE TELA E ENTRADA SEGURA
void limparTela() {
    system("cls");
}

int lerLinha(char buffer[], int tamanho) {
    fflush(stdout);
    if (fgets(buffer, tamanho, stdin) == NULL) {
        printf("\nEntrada encerrada. Saindo do jogo.\n");
        exit(0);
    }

    for (int i = 0; buffer[i] != '\0'; i++) {
        if (buffer[i] == '\n') {
            buffer[i] = '\0';
            return 1;
        }
    }

    int c = getchar();
    while (c != '\n' && c != EOF) {
        c = getchar();
    }
    return 0;
}

int ehEspaco(char c) {
    return c == ' ' || c == '\t' || c == '\r';
}

int ehDigito(char c) {
    return c >= '0' && c <= '9';
}

int extrairNumeros(char texto[], int valores[], int maximo) {
    int quantidade = 0;
    int i = 0;

    while (1) {
        while (ehEspaco(texto[i])) i++;          // pula espaços
        if (texto[i] == '\0') return quantidade; // acabou o texto
        if (!ehDigito(texto[i])) return -1;      // não é número
        if (quantidade == maximo) return -1;     // números demais

        int valor = 0;
        int digitos = 0;
        while (ehDigito(texto[i])) {
            digitos++;
            if (digitos > 6) return -1;
            valor = valor * 10 + (texto[i] - '0');
            i++;
        }
        valores[quantidade] = valor;
        quantidade++;
    }
}


int lerInteiro(char mensagem[], int minimo, int maximo) {
    char buffer[64];
    int valor;

    while (1) {
        printf("%s", mensagem);
        if (lerLinha(buffer, (int)sizeof(buffer)) &&
            extrairNumeros(buffer, &valor, 1) == 1 &&
            valor >= minimo && valor <= maximo) {
            return valor;
        }
        printf("Entrada invalida. Digite um numero entre %d e %d.\n", minimo, maximo);
    }
}

void pausar(void) {
    char buffer[64];
    printf("\nPressione ENTER para continuar...");
    lerLinha(buffer, (int)sizeof(buffer));
}

// 3. MATRIZES DINÂMICAS
void liberarMatriz(int **matriz, int linhas) {
    if (matriz == NULL) return;
    for (int i = 0; i < linhas; i++) {
        free(matriz[i]);
    }
    free(matriz);
}

int **alocarMatriz(int linhas, int colunas) {
    int **matriz = calloc((size_t)linhas, sizeof(int *));
    if (matriz == NULL) return NULL;

    for (int i = 0; i < linhas; i++) {
        matriz[i] = calloc((size_t)colunas, sizeof(int));
        if (matriz[i] == NULL) {
            liberarMatriz(matriz, linhas); // linhas não alocadas são NULL
            return NULL;
        }
    }
    return matriz;
}

void liberarJogo(Jogo *jogo) {
    liberarMatriz(jogo->cartas, jogo->config.linhas);
    liberarMatriz(jogo->estado, jogo->config.linhas);
    jogo->cartas = NULL;
    jogo->estado = NULL;
}

int alocarJogo(Jogo *jogo) {
    jogo->cartas = alocarMatriz(jogo->config.linhas, jogo->config.colunas);
    jogo->estado = alocarMatriz(jogo->config.linhas, jogo->config.colunas);
    if (jogo->cartas == NULL || jogo->estado == NULL) {
        liberarJogo(jogo);
        return 0;
    }
    return 1;
}

void zerarJogo(Jogo *jogo) {
    Jogo vazio = {0};
    *jogo = vazio;
}

// 4. NOVO JOGO
int definirLayout(Configuracao *config) {
    switch (config->totalCartas) {
        case 18: config->linhas = 3; config->colunas = 6;  return 1;
        case 20: config->linhas = 4; config->colunas = 5;  return 1;
        case 22: config->linhas = 2; config->colunas = 11; return 1;
        default: return 0;
    }
}

Configuracao lerConfiguracao(void) {
    Configuracao config = {0};

    limparTela();
    printf("Quantidade de cartas do jogo:\n");
    printf("  1 - 18 cartas (3 x 6)\n");
    printf("  2 - 20 cartas (4 x 5)\n");
    printf("  3 - 22 cartas (2 x 11)\n\n");
    int opcao = lerInteiro("Escolha uma opcao: ", 1, 3);
    config.totalCartas = 16 + (2 * opcao); /* 1 -> 18, 2 -> 20, 3 -> 22 */
    definirLayout(&config);

    printf("\nAtivar modo vidas? Voce comeca com %d vidas, perde uma a cada\n", vidasIniciais);
    printf("erro e o jogo termina se elas acabarem.\n");
    printf("  1 - Sim\n");
    printf("  2 - Nao\n\n");
    config.modoVidas = (lerInteiro("Escolha uma opcao: ", 1, 2) == 1);

    return config;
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
int criarNovoJogo(Jogo *jogo, Configuracao config) {
    zerarJogo(jogo);
    jogo->config = config;
    if (config.modoVidas) jogo->vidas = vidasIniciais;

    /* calloc zera as matrizes, então todas as cartas começam ocultas (0). */
    if (!alocarJogo(jogo)) return 0;

    int total = config.totalCartas;
    int colunas = config.colunas;

    for (int i = 0; i < total; i++) {
        jogo->cartas[i / colunas][i % colunas] = i / 2 + 1;
    }

    for (int i = total - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int *a = &jogo->cartas[i / colunas][i % colunas];
        int *b = &jogo->cartas[j / colunas][j % colunas];
        int temp = *a;
        *a = *b;
        *b = temp;
    }
    return 1;
}

int jogoTerminou(Jogo *jogo) {
    int venceu = jogo->paresEncontrados == jogo->config.totalCartas / 2;
    int perdeu = jogo->config.modoVidas && jogo->vidas <= 0;
    return venceu || perdeu;
}

// 5. SALVAR E CARREGAR (ARQUIVO BINÁRIO)
int existeJogoSalvo(void) {
    FILE *arquivo = fopen(arquivoSave, "rb");
    if (arquivo == NULL) return 0;
    fclose(arquivo);
    return 1;
}

int salvarJogo(Jogo *jogo) {
    FILE *arquivo = fopen(arquivoSave, "wb");
    if (arquivo == NULL) return 0;

    size_t colunas = (size_t)jogo->config.colunas;

    int ok = fwrite(&assinaturaSave, sizeof(int), 1, arquivo) == 1 &&
             fwrite(&versaoSave, sizeof(int), 1, arquivo) == 1 &&
             fwrite(&jogo->config, sizeof(Configuracao), 1, arquivo) == 1 &&
             fwrite(&jogo->pontos, sizeof(int), 1, arquivo) == 1 &&
             fwrite(&jogo->vidas, sizeof(int), 1, arquivo) == 1;

    for (int i = 0; ok && i < jogo->config.linhas; i++) {
        ok = fwrite(jogo->cartas[i], sizeof(int), colunas, arquivo) == colunas;
    }
    for (int i = 0; ok && i < jogo->config.linhas; i++) {
        ok = fwrite(jogo->estado[i], sizeof(int), colunas, arquivo) == colunas;
    }

    if (fclose(arquivo) != 0) ok = 0;
    if (!ok) {
        remove(arquivoSave); // não deixa um arquivo pela metade
        return 0;
    }

    jogo->vinculadoAoSave = 1;
    return 1;
}

int validarJogoCarregado(Jogo *jogo) {
    Configuracao *config = &jogo->config;
    int pares = config->totalCartas / 2;
    int totalEncontradas = 0;

    if (config->modoVidas != 0 && config->modoVidas != 1) return 0;
    if (config->modoVidas && (jogo->vidas < 1 || jogo->vidas > vidasIniciais)) return 0;

    for (int i = 0; i < config->linhas; i++) {
        for (int j = 0; j < config->colunas; j++) {
            int valor = jogo->cartas[i][j];
            int estado = jogo->estado[i][j];

            if (valor < 1 || valor > pares) return 0;
            if (estado != cartaOculta && estado != cartaEncontrada) return 0;
            if (estado == cartaEncontrada) totalEncontradas++;
        }
    }

    for (int valor = 1; valor <= pares; valor++) {
        int ocorrencias = 0;
        int encontradas = 0;
        for (int i = 0; i < config->linhas; i++) {
            for (int j = 0; j < config->colunas; j++) {
                if (jogo->cartas[i][j] == valor) {
                    ocorrencias++;
                    if (jogo->estado[i][j] == cartaEncontrada) encontradas++;
                }
            }
        }
        if (ocorrencias != 2) return 0;
        if (encontradas != 0 && encontradas != 2) return 0;
    }

    jogo->paresEncontrados = totalEncontradas / 2;
    return !jogoTerminou(jogo); // um jogo já terminado não deveria estar salvo
}

int carregarJogo(Jogo *jogo) {
    zerarJogo(jogo);

    FILE *arquivo = fopen(arquivoSave, "rb");
    if (arquivo == NULL) return 0;

    int assinatura = 0;
    int versao = 0;
    int ok = fread(&assinatura, sizeof(int), 1, arquivo) == 1 &&
             fread(&versao, sizeof(int), 1, arquivo) == 1 &&
             assinatura == assinaturaSave &&
             versao == versaoSave &&
             fread(&jogo->config, sizeof(Configuracao), 1, arquivo) == 1 &&
             fread(&jogo->pontos, sizeof(int), 1, arquivo) == 1 &&
             fread(&jogo->vidas, sizeof(int), 1, arquivo) == 1;

    if (ok) {
        Configuracao esperada = {0};
        esperada.totalCartas = jogo->config.totalCartas;
        ok = definirLayout(&esperada) &&
             esperada.linhas == jogo->config.linhas &&
             esperada.colunas == jogo->config.colunas;
    }
    if (!ok) {
        jogo->config.linhas = 0;
    } else {
        ok = alocarJogo(jogo);
    }

    size_t colunas = (size_t)jogo->config.colunas;
    for (int i = 0; ok && i < jogo->config.linhas; i++) {
        ok = fread(jogo->cartas[i], sizeof(int), colunas, arquivo) == colunas;
    }
    for (int i = 0; ok && i < jogo->config.linhas; i++) {
        ok = fread(jogo->estado[i], sizeof(int), colunas, arquivo) == colunas;
    }
    if (ok) ok = (fgetc(arquivo) == EOF); // não pode sobrar nada no arquivo

    fclose(arquivo);

    if (ok) ok = validarJogoCarregado(jogo);
    if (!ok) {
        liberarJogo(jogo);
        return 0;
    }

    jogo->vinculadoAoSave = 1;
    return 1;
}

// 6. EXIBIÇÃO DO TABULEIRO
void imprimirSeparador(int colunas) {
    printf("     +");
    for (int j = 0; j < colunas; j++) printf("----+");
    printf("\n");
}

void exibirTabuleiro(Jogo *jogo) {
    Configuracao *config = &jogo->config;

    printf("\n  Pontos: %d", jogo->pontos);
    if (config->modoVidas) printf("   |   Vidas: %d", jogo->vidas);
    printf("   |   Pares: %d/%d\n\n", jogo->paresEncontrados, config->totalCartas / 2);

    printf("      ");
    for (int j = 0; j < config->colunas; j++) printf(" %2d  ", j + 1);
    printf("\n");
    imprimirSeparador(config->colunas);

    for (int i = 0; i < config->linhas; i++) {
        printf("  %2d |", i + 1);
        for (int j = 0; j < config->colunas; j++) {
            int estado = jogo->estado[i][j];
            if (estado == cartaVirada) {
                printf(" %2d |", jogo->cartas[i][j]);
            } else if (estado == cartaEncontrada) {
                printf("    |");
            } else {
                printf(" ?? |");
            }
        }
        printf("\n");
        imprimirSeparador(config->colunas);
    }
}

// 7. LÓGICA DA PARTIDA
int escolherCarta(Jogo *jogo, char qual[], int *linha, int *coluna) {
    char buffer[64];
    int valores[2];

    while (1) {
        printf("\n%s carta - digite linha e coluna (ex.: 2 3) ou 0 para cancelar: ", qual);
        int quantidade = -1;
        if (lerLinha(buffer, (int)sizeof(buffer))) {
            quantidade = extrairNumeros(buffer, valores, 2);
        }

        if (quantidade == 1 && valores[0] == 0) return 0;

        if (quantidade == 2) {
            int l = valores[0] - 1;
            int c = valores[1] - 1;
            if (l < 0 || l >= jogo->config.linhas || c < 0 || c >= jogo->config.colunas) {
                printf("Posicao fora do tabuleiro (linhas 1-%d, colunas 1-%d).\n",
                       jogo->config.linhas, jogo->config.colunas);
            } else if (jogo->estado[l][c] != cartaOculta) {
                printf("Essa carta ja esta virada ou ja foi encontrada. Escolha outra.\n");
            } else {
                *linha = l;
                *coluna = c;
                return 1;
            }
        } else {
            printf("Entrada invalida. Digite dois numeros: a linha e a coluna.\n");
        }
    }
}

void jogarTurno(Jogo *jogo) {
    int l1, c1, l2, c2;

    limparTela();
    exibirTabuleiro(jogo);
    if (!escolherCarta(jogo, "Primeira", &l1, &c1)) return;
    jogo->estado[l1][c1] = cartaVirada;

    limparTela();
    exibirTabuleiro(jogo);
    if (!escolherCarta(jogo, "Segunda", &l2, &c2)) {
        jogo->estado[l1][c1] = cartaOculta; /* cancelou: desvira a primeira */
        return;
    }
    jogo->estado[l2][c2] = cartaVirada;

    int acertou = jogo->cartas[l1][c1] == jogo->cartas[l2][c2];
    if (acertou) {
        jogo->pontos += pontosPorAcerto;
        jogo->paresEncontrados++;
    } else {
        jogo->pontos -= pontosPorErro;
        if (jogo->config.modoVidas) jogo->vidas--;
    }

    /* Mostra as duas cartas viradas antes de remover/esconder. */
    limparTela();
    exibirTabuleiro(jogo);
    if (acertou) {
        printf("\nAcertou! +%d pontos.\n", pontosPorAcerto);
    } else {
        printf("\nErrou! -%d pontos.", pontosPorErro);
        if (jogo->config.modoVidas) printf(" -1 vida.");
        printf("\n");
    }
    pausar();

    int novoEstado = acertou ? cartaEncontrada : cartaOculta;
    jogo->estado[l1][c1] = novoEstado;
    jogo->estado[l2][c2] = novoEstado;
}

void informarSalvamento(int sucesso) {
    if (sucesso) {
        printf("\nJogo salvo com sucesso.\n");
    } else {
        printf("\nErro: nao foi possivel salvar o jogo em \"%s\".\n", arquivoSave);
    }
}

void perguntarSalvar(Jogo *jogo) {
    printf("\nDeseja salvar o jogo antes de sair?\n");
    printf("  1 - Sim\n");
    printf("  2 - Nao\n\n");
    if (lerInteiro("Escolha uma opcao: ", 1, 2) == 1) {
        informarSalvamento(salvarJogo(jogo));
        pausar();
    }
}

int telaFinal(Jogo *jogo) {
    if (jogo->vinculadoAoSave) {
        remove(arquivoSave);
        jogo->vinculadoAoSave = 0;
    }

    limparTela();
    exibirTabuleiro(jogo);
    if (jogo->paresEncontrados == jogo->config.totalCartas / 2) {
        printf("\nParabens! Voce encontrou todos os pares!\n");
    } else {
        printf("\nSuas vidas acabaram. Fim de jogo!\n");
    }
    printf("Pontuacao final: %d\n\n", jogo->pontos);

    printf("  1 - Jogar novamente\n");
    printf("  2 - Voltar ao menu inicial\n");
    printf("  0 - Sair\n\n");

    int opcao = lerInteiro("Escolha uma opcao: ", 0, 2);
    if (opcao == 1) return fimJogarNovamente;
    if (opcao == 2) return fimVoltarMenu;
    return fimSair;
}

int jogarPartida(Jogo *jogo) {
    while (1) {
        if (jogoTerminou(jogo)) return telaFinal(jogo);

        limparTela();
        exibirTabuleiro(jogo);
        printf("\n  1 - Virar um par de cartas\n");
        printf("  2 - Salvar jogo\n");
        printf("  3 - Voltar ao menu inicial\n");
        printf("  0 - Sair do jogo\n\n");

        switch (lerInteiro("Escolha uma opcao: ", 0, 3)) {
            case 1:
                jogarTurno(jogo);
                break;
            case 2:
                informarSalvamento(salvarJogo(jogo));
                pausar();
                break;
            case 3:
                perguntarSalvar(jogo);
                return fimVoltarMenu;
            default:
                perguntarSalvar(jogo);
                return fimSair;
        }
    }
}

// 8. MENUS E MAIN
int menuPrincipal(void) {
    int temSave = existeJogoSalvo();

    limparTela();
    printf("                                                 oo          \n");
    printf("\n");
    printf("88d8b.d8b. .d8888b. 88d8b.d8b. .d8888b. 88d888b. dP .d8888b. \n");
    printf("88'`88'`88 88ooood8 88'`88'`88 88'  `88 88'  `88 88 88'  `88 \n");
    printf("88  88  88 88.  ... 88  88  88 88.  .88 88       88 88.  .88 \n");
    printf("dP  dP  dP `88888P' dP  dP  dP `88888P' dP       dP `88888P8 \n");
    printf("\n");
    printf("  1 - Novo jogo\n");
    if (temSave) printf("  2 - Carregar jogo\n");
    printf("  0 - Sair\n\n");

    int maximo = 1;
    if (temSave) maximo = 2;
    return lerInteiro("Escolha uma opcao: ", 0, maximo);
}

int main(void) {
    srand((unsigned)time(NULL)); /* inicializa o sorteio uma única vez */

    while (1) {
        int opcao = menuPrincipal();
        if (opcao == 0) break;

        Jogo jogo;
        if (opcao == 1) {
            if (!criarNovoJogo(&jogo, lerConfiguracao())) {
                printf("\nErro: memoria insuficiente para criar o jogo.\n");
                pausar();
                continue;
            }
        } else if (!carregarJogo(&jogo)) {
            printf("\nO jogo salvo esta corrompido ou e invalido e foi descartado.\n");
            remove(arquivoSave);
            pausar();
            continue;
        }

        int resultado = jogarPartida(&jogo);
        while (resultado == fimJogarNovamente) {
            /* Jogar novamente reaproveita a mesma configuração. */
            Configuracao config = jogo.config;
            liberarJogo(&jogo);
            if (!criarNovoJogo(&jogo, config)) {
                printf("\nErro: memoria insuficiente para criar o jogo.\n");
                pausar();
                resultado = fimVoltarMenu;
            } else {
                resultado = jogarPartida(&jogo);
            }
        }
        liberarJogo(&jogo);

        if (resultado == fimSair) break;
    }

    printf("\nAte a proxima!\n");
    return 0;
}
