// =================================================================================
// Inclusão de Bibliotecas Essenciais
// =================================================================================

// Inclui a biblioteca de Entrada e Saída Padrão (Standard Input/Output).
// É necessária para usar a função `printf()` para exibir mensagens no console.
#include <stdio.h>

// Inclui a biblioteca Padrão (Standard Library).
// É necessária para usar as funções `rand()` (gerar número aleatório) e `srand()` (inicializar o gerador de aleatórios).
#include <stdlib.h>

// Inclui a biblioteca de manipulação de Tempo.
// É necessária para usar a função `time()`, que nos ajuda a criar uma semente aleatória para `srand()`.
#include <time.h>

// Inclui a biblioteca específica da API do Windows, necessária para threads e semáforos.
#include <windows.h>

// =================================================================================
// Definição de Constantes Globais
// =================================================================================

// Define uma constante para o tamanho do buffer.
#define TAMANHO_BUFFER 5

// Define uma constante para o número total de itens que a simulação deve produzir e consumir.
#define NUM_ITEMS 10

// =================================================================================
// Declaração de Variáveis Globais (Simulando a Memória Compartilhada)
// =================================================================================

int buffer[TAMANHO_BUFFER]; // O armazém compartilhado.
int entrada = 0;           // Índice onde o produtor insere.
int saida = 0;             // Índice onde o consumidor retira.

// Primitivas de Sincronização da API do Windows
HANDLE mutex;         // Garante que apenas uma thread acesse o buffer por vez.
HANDLE semaforoVazio; // Conta os espaços vazios no buffer. O produtor espera por ele.
HANDLE semaforoCheio; // Conta os espaços preenchidos no buffer. O consumidor espera por ele.


// =================================================================================
// Função do Produtor (Adaptada para Threads do Windows)
// =================================================================================
DWORD WINAPI produtor(LPVOID lpParam) {
    int i;
    for (i = 0; i < NUM_ITEMS; i++) {
        // Espera por um espaço vazio. Se não houver (contador do semáforo = 0), a thread bloqueia aqui.
        WaitForSingleObject(semaforoVazio, INFINITE);

        // Espera pelo mutex para garantir acesso exclusivo ao buffer.
        WaitForSingleObject(mutex, INFINITE);

        // --- Início da Seção Crítica ---
        int item = rand() % 100 + 1;
        buffer[entrada] = item;
        printf("Produtor: Item %d produzido e inserido na posicao %d.\n", item, entrada);
        entrada = (entrada + 1) % TAMANHO_BUFFER;
        // --- Fim da Seção Crítica ---

        // Libera o mutex para que outra thread possa usá-lo.
        ReleaseMutex(mutex);

        // Sinaliza que um espaço foi preenchido, incrementando o semáforo 'cheio'.
        // Isso pode acordar uma thread consumidora que esteja esperando.
        ReleaseSemaphore(semaforoCheio, 1, NULL);

        Sleep(500); // Pausa para simular o tempo de produção.
    }
    return 0;
}


// =================================================================================
// Função do Consumidor (Adaptada para Threads do Windows)
// =================================================================================
DWORD WINAPI consumidor(LPVOID lpParam) {
    int i;
    for (i = 0; i < NUM_ITEMS; i++) {
        // Espera por um item para consumir. Se não houver (contador do semáforo = 0), a thread bloqueia.
        WaitForSingleObject(semaforoCheio, INFINITE);

        // Espera pelo mutex para garantir acesso exclusivo ao buffer.
        WaitForSingleObject(mutex, INFINITE);

        // --- Início da Seção Crítica ---
        int item = buffer[saida];
        printf("Consumidor: Item %d consumido da posicao %d.\n", item, saida);
        saida = (saida + 1) % TAMANHO_BUFFER;
        // --- Fim da Seção Crítica ---

        // Libera o mutex.
        ReleaseMutex(mutex);

        // Sinaliza que um espaço ficou vazio, incrementando o semáforo 'vazio'.
        // Isso pode acordar uma thread produtora que esteja esperando.
        ReleaseSemaphore(semaforoVazio, 1, NULL);

        Sleep(1000); // Pausa para simular o tempo de consumo.
    }
    return 0;
}


// =================================================================================
// Função Principal (main) - Agora como um orquestrador de Threads
// =================================================================================
int main() {
    // Handles (identificadores) para as threads
    HANDLE hProdutor, hConsumidor;

    srand(time(NULL));

    printf("Iniciando simulacao Produtor-Consumidor em C (versao com API do Windows)...\n");
    printf("Tamanho do Buffer: %d\n", TAMANHO_BUFFER);
    printf("Itens a produzir/consumir: %d\n\n", NUM_ITEMS);

    // Inicializa as primitivas de sincronização
    mutex = CreateMutex(NULL, FALSE, NULL);
    // semaforoVazio começa com o valor máximo (TAMANHO_BUFFER), pois o buffer está todo vazio.
    semaforoVazio = CreateSemaphore(NULL, TAMANHO_BUFFER, TAMANHO_BUFFER, NULL);
    // semaforoCheio começa com 0, pois não há itens no buffer.
    semaforoCheio = CreateSemaphore(NULL, 0, TAMANHO_BUFFER, NULL);

    // Cria as duas threads, que começarão a executar imediatamente.
    hProdutor = CreateThread(NULL, 0, produtor, NULL, 0, NULL);
    hConsumidor = CreateThread(NULL, 0, consumidor, NULL, 0, NULL);

    // Aguarda o término da execução de ambas as threads.
    WaitForSingleObject(hProdutor, INFINITE);
    WaitForSingleObject(hConsumidor, INFINITE);

    // Fecha os handles para liberar os recursos do sistema operacional.
    CloseHandle(hProdutor);
    CloseHandle(hConsumidor);
    CloseHandle(mutex);
    CloseHandle(semaforoVazio);
    CloseHandle(semaforoCheio);

    printf("Simulacao finalizada.\n");

    return 0;
}