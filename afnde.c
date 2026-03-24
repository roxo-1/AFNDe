#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINHAS 100
#define TAM_LINHAS 256
#define MAX_ALFABETO 50
#define TAM_ALFABETO 50 
#define MAX_ESTADOS 50
#define TAM_ESTADOS 50 
#define MAX_TRANSICOES 200
#define TAM_TRANSICOES 100

typedef struct {
    char texto[MAX_LINHAS][TAM_LINHAS];
    int qtd;
} ListaDeLinhas;

typedef struct {
    char alfabeto[MAX_ALFABETO][TAM_ALFABETO];
    int qtd_alfabeto;
    char estados[MAX_ESTADOS][TAM_ESTADOS];
    int qtd_estados;
    char estado_inicial[TAM_ESTADOS];
    char estados_finais[MAX_ESTADOS][TAM_ESTADOS];
    int qtd_finais;
    char transicoes[MAX_TRANSICOES][TAM_TRANSICOES];
    int qtd_transicoes;
} afnde;

typedef afnde afnd;

void carregarArquivo(const char *Nomearquivo, ListaDeLinhas *lista) {
    FILE *arquivo = fopen(Nomearquivo, "r");
    lista->qtd = 0;
    if (arquivo == NULL) return;
    char linha[TAM_LINHAS];
    while (fgets(linha, TAM_LINHAS, arquivo) != NULL) {
        if (linha[0] == '#' || linha[0] == '\n' || linha[0] == '\r') continue;
        if (lista->qtd >= MAX_LINHAS) break;
        strcpy(lista->texto[lista->qtd], linha);
        lista->qtd++;
    }
    fclose(arquivo);
}

void processarAfnde(ListaDeLinhas *lista, afnde *afnde) {
    afnde->qtd_alfabeto = 0;
    afnde->qtd_estados = 0;
    afnde->qtd_finais = 0;
    afnde->qtd_transicoes = 0;
    for (int i = 0; i < lista->qtd; i++) {
        char buffer[TAM_LINHAS];
        strcpy(buffer, lista->texto[i]);
        char *token = strtok(buffer, " \t\r\n");
        if (token == NULL) continue;
        if (strcmp(token, "A") == 0) {
            while ((token = strtok(NULL, " \t\r\n"))) strcpy(afnde->alfabeto[afnde->qtd_alfabeto++], token);
        } else if (strcmp(token, "Q") == 0) {
            while ((token = strtok(NULL, " \t\r\n"))) strcpy(afnde->estados[afnde->qtd_estados++], token);
        } else if (strcmp(token, "q") == 0) {
            token = strtok(NULL, " \t\r\n");
            if (token) strcpy(afnde->estado_inicial, token);
        } else if (strcmp(token, "F") == 0) {
            while ((token = strtok(NULL, " \t\r\n"))) strcpy(afnde->estados_finais[afnde->qtd_finais++], token);
        } else if (strcmp(token, "T") == 0) {
            char *origem = strtok(NULL, " \t\r\n");
            char *simbolo = strtok(NULL, " \t\r\n");
            char *destino = strtok(NULL, " \t\r\n");
            if (origem && simbolo && destino) sprintf(afnde->transicoes[afnde->qtd_transicoes++], "%s %s %s", origem, simbolo, destino);
        }
    }
}

int estadoNoConjunto(char conjunto[MAX_ESTADOS][TAM_ESTADOS], int qtd, char *estado) {
    for (int i = 0; i < qtd; i++) {
        if (strcmp(conjunto[i], estado) == 0) return 1;
    }
    return 0;
}

void obterFechoEpsilon(afnde *n, char *estado, char res[MAX_ESTADOS][TAM_ESTADOS], int *qtd) {
    char pilha[MAX_ESTADOS][TAM_ESTADOS];
    int topo = -1;
    strcpy(res[(*qtd)++], estado);
    strcpy(pilha[++topo], estado);
    while (topo >= 0) {
        char atual[TAM_ESTADOS];
        strcpy(atual, pilha[topo--]);
        for (int i = 0; i < n->qtd_transicoes; i++) {
            char o[TAM_ESTADOS], s[TAM_ALFABETO], d[TAM_ESTADOS];
            sscanf(n->transicoes[i], "%s %s %s", o, s, d);
            if (strcmp(o, atual) == 0 && strcmp(s, "e") == 0) {
                if (!estadoNoConjunto(res, *qtd, d)) {
                    strcpy(res[(*qtd)++], d);
                    strcpy(pilha[++topo], d);
                }
            }
        }
    }
}

void converterAFNDeparaAFNDe(afnde *old, afnd *new_at) {
    new_at->qtd_alfabeto = old->qtd_alfabeto;
    for (int i = 0; i < old->qtd_alfabeto; i++) strcpy(new_at->alfabeto[i], old->alfabeto[i]);
    new_at->qtd_estados = old->qtd_estados;
    for (int i = 0; i < old->qtd_estados; i++) strcpy(new_at->estados[i], old->estados[i]);
    strcpy(new_at->estado_inicial, old->estado_inicial);
    new_at->qtd_transicoes = 0;
    new_at->qtd_finais = 0;

    for (int i = 0; i < old->qtd_estados; i++) {
        char fecho[MAX_ESTADOS][TAM_ESTADOS];
        int qf = 0;
        obterFechoEpsilon(old, old->estados[i], fecho, &qf);
        for (int j = 0; j < qf; j++) {
            if (estadoNoConjunto(old->estados_finais, old->qtd_finais, fecho[j])) {
                if (!estadoNoConjunto(new_at->estados_finais, new_at->qtd_finais, old->estados[i])) {
                    strcpy(new_at->estados_finais[new_at->qtd_finais++], old->estados[i]);
                }
                break;
            }
        }
    }

    for (int i = 0; i < old->qtd_estados; i++) {
        for (int j = 0; j < old->qtd_alfabeto; j++) {
            char fecho_i[MAX_ESTADOS][TAM_ESTADOS];
            int q_fi = 0;
            obterFechoEpsilon(old, old->estados[i], fecho_i, &q_fi);
            char destinos_vistos[MAX_ESTADOS][TAM_ESTADOS];
            int q_dv = 0;
            for (int k = 0; k < q_fi; k++) {
                for (int t = 0; t < old->qtd_transicoes; t++) {
                    char o[TAM_ESTADOS], s[TAM_ALFABETO], d[TAM_ESTADOS];
                    sscanf(old->transicoes[t], "%s %s %s", o, s, d);
                    if (strcmp(o, fecho_i[k]) == 0 && strcmp(s, old->alfabeto[j]) == 0) {
                        char fecho_d[MAX_ESTADOS][TAM_ESTADOS];
                        int q_fd = 0;
                        obterFechoEpsilon(old, d, fecho_d, &q_fd);
                        for (int m = 0; m < q_fd; m++) {
                            if (!estadoNoConjunto(destinos_vistos, q_dv, fecho_d[m])) {
                                strcpy(destinos_vistos[q_dv++], fecho_d[m]);
                                sprintf(new_at->transicoes[new_at->qtd_transicoes++], "%s %s %s", old->estados[i], old->alfabeto[j], fecho_d[m]);
                            }
                        }
                    }
                }
            }
        }
    }
}

void saida(afnd *n, const char *fileSaida) {
    FILE *f = fopen(fileSaida, "w");
    if (f == NULL) return;
    fprintf(f, "# Automato Finito Nao Deterministico equivalente sem epsilon\n\n");
    fprintf(f, "# Alfabeto\n");
    fprintf(f, "A");
    for (int i = 0; i < n->qtd_alfabeto; i++) fprintf(f, " %s", n->alfabeto[i]);
    fprintf(f, "\n\n# Estados\n");
    fprintf(f, "Q");
    for (int i = 0; i < n->qtd_estados; i++) fprintf(f, " %s", n->estados[i]);
    fprintf(f, "\n\n# Estado inicial\n");
    fprintf(f, "q %s\n", n->estado_inicial);
    fprintf(f, "\n# Estados finais\n");
    fprintf(f, "F");
    for (int i = 0; i < n->qtd_finais; i++) fprintf(f, " %s", n->estados_finais[i]);
    fprintf(f, "\n\n# Transicoes\n\n");
    for (int i = 0; i < n->qtd_transicoes; i++) fprintf(f, "T %s\n", n->transicoes[i]);
    fclose(f);
}

int main() {
    ListaDeLinhas entrada;
    afnde m_afnde;
    afnd m_afnd;
    carregarArquivo("e1.txt", &entrada);
    processarAfnde(&entrada, &m_afnde);
    converterAFNDeparaAFNDe(&m_afnde, &m_afnd);
    saida(&m_afnd, "saida.txt");
    return 0;
}