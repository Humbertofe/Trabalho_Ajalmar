#include <errno.h>
#ifdef _WIN32
#include <windows.h>
#define strcasecmp _stricmp
#else
#include <strings.h>
#include <fcntl.h>
#include <unistd.h>
#include <locale.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "pessoa.h"
#include "tipo_pet.h"
#include "pet.h"
#include "fila.h"

static int publicar(const char *tmp, const char *destino) {
#ifdef _WIN32
    return MoveFileExA(tmp, destino, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    return rename(tmp, destino) == 0;
#endif
}

/* O processo conserva o bloqueio ate sair; o SO fecha o handle/descritor. */
static int bloquear_base(void) {
#ifdef _WIN32
    return CreateFileA("cadastros.lock", GENERIC_READ | GENERIC_WRITE, 0, NULL,
                       OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL) != INVALID_HANDLE_VALUE;
#else
    int fd = open("cadastros.lock", O_RDWR | O_CREAT, 0600);
    struct flock lock = {0};
    lock.l_type = F_WRLCK;
    lock.l_whence = SEEK_SET;
    if (fd < 0) return 0;
    if (fcntl(fd, F_SETLK, &lock) == 0) return 1;
    close(fd);
    return 0;
#endif
}

int carregar_script_arquivo(struct Fila_Comandos *f, const char *caminho) {
    FILE *file = fopen(caminho, "r");
    if (!file) {
        printf("[ERRO] Nao foi possivel abrir o arquivo '%s'.\n", caminho);
        return 0;
    }
    char linha[515];
    int primeira = 1;
    size_t count = 0;
    int estado;
    while ((estado = ler_linha(file, linha, sizeof linha)) == 1) {
        char *texto = linha;
        if (primeira && strncmp(texto, "\xEF\xBB\xBF", 3) == 0) texto += 3;
        primeira = 0;
        if (strlen(texto) >= 512) { estado = -1; break; }
        if (*texto) { enfileirar(f, texto); count++; }
    }
    int ok = estado == 0;
    if (fclose(file) != 0) ok = 0;
    if (ok) printf("[OK] %zu linhas carregadas.\n", count);
    return ok;
}

int ler_script_usuario(struct Fila_Comandos *f) {
    char linha[512];
    puts("Digite os comandos e finalize com FIM.");
    while (1) {
        printf("SQL> ");
        int estado = ler_linha(stdin, linha, sizeof linha);
        if (estado != 1) return 0;
        if (strcasecmp(linha, "FIM") == 0) return 1;
        if (*linha) enfileirar(f, linha);
    }
}

int main(void) {
#ifndef _WIN32
    setlocale(LC_CTYPE, "");
#endif
    char linha[512];
    char opcao, extra;
    printf("==================================================\n");
    printf("   SISTEMA DE GERENCIAMENTO DE PETS (ED - IFCE)   \n");
    printf("==================================================\n");
    printf("1 - Ler script de um arquivo (.txt / .sql)\n");
    printf("2 - Digitar comandos manualmente no terminal\n");
    printf("Escolha uma opcao: ");
    if (ler_linha(stdin, linha, sizeof linha) != 1 ||
        sscanf(linha, " %c %c", &opcao, &extra) != 1 ||
        (opcao != '1' && opcao != '2')) {
        puts("[ERRO] Opcao invalida. Execute o programa novamente e escolha 1 ou 2.");
        return EXIT_FAILURE;
    }

    if (!bloquear_base()) { fputs("Base em uso ou inacessivel.\n", stderr); return EXIT_FAILURE; }
    const char *nomes[][3] = {
        {"pessoas.bin","tipos_pet.bin","pets.bin"},
        {"pessoas.A.bin","tipos_pet.A.bin","pets.A.bin"},
        {"pessoas.B.bin","tipos_pet.B.bin","pets.B.bin"}
    };
    int atual = 0, ok = 0;
    FILE *manifesto = fopen("cadastros.ativo", "rb");
    if (manifesto) {
        int c = fgetc(manifesto);
        int valido = (c == 'A' || c == 'B') && fgetc(manifesto) == EOF && !ferror(manifesto);
        if (fclose(manifesto) != 0 || !valido) return EXIT_FAILURE;
        atual = c == 'A' ? 1 : 2;
    } else if (errno != ENOENT) return EXIT_FAILURE;
    struct No_Pessoa *lista_pessoas = NULL;
    struct No_Tipo_Pet *lista_tipos = NULL;
    struct No_Pet *lista_pets = NULL;
    struct Fila_Comandos *fila_geral = criar_fila();
    struct Fila_Comandos *fila_pessoas = criar_fila();
    struct Fila_Comandos *fila_tipos = criar_fila();
    struct Fila_Comandos *fila_pets = criar_fila();

    if (!carregar_pessoas(nomes[atual][0], &lista_pessoas, !atual) ||
        !carregar_tipos_pet(nomes[atual][1], &lista_tipos, !atual) ||
        !carregar_pets(nomes[atual][2], &lista_pets, !atual)) goto terminar;
    for (struct No_Pet *p = lista_pets; p; p = p->prox)
        if (!buscar_pessoa(lista_pessoas, p->info.codigo_pes) ||
            !buscar_tipo_pet(lista_tipos, p->info.codigo_tipo_pet)) goto terminar;
    if (opcao == '1') {
        char caminho[512];
        puts("Informe o caminho do script:");
        if (ler_linha(stdin, caminho, sizeof caminho) != 1 ||
            !carregar_script_arquivo(fila_geral, caminho)) goto terminar;
    } else if (!ler_script_usuario(fila_geral)) goto terminar;

    printf("\n--- VALIDANDO E DISTRIBUINDO COMANDOS ---\n");
    processar_script(fila_geral, fila_pessoas, fila_tipos, fila_pets);

    printf("\n--- EXECUTANDO OPERACOES NAS LISTAS ---\n");
    executar_fila_operacoes(fila_tipos, 1, &lista_pessoas, &lista_tipos, &lista_pets);
    executar_fila_operacoes(fila_pessoas, 2, &lista_pessoas, &lista_tipos, &lista_pets);
    executar_fila_operacoes(fila_pets, 3, &lista_pessoas, &lista_tipos, &lista_pets);

    int proxima = atual == 1 ? 2 : 1;
    if (!salvar_pessoas(nomes[proxima][0], lista_pessoas) ||
        !salvar_tipos_pet(nomes[proxima][1], lista_tipos) ||
        !salvar_pets(nomes[proxima][2], lista_pets)) goto terminar;
    manifesto = fopen("cadastros.tmp", "wb");
    if (!manifesto) goto terminar;
    ok = fputc(proxima == 1 ? 'A' : 'B', manifesto) != EOF;
    if (fclose(manifesto) != 0) ok = 0;
    if (ok) ok = publicar("cadastros.tmp", "cadastros.ativo");
terminar:
    liberar_pessoas(lista_pessoas);
    liberar_tipos_pet(lista_tipos);
    liberar_pets(lista_pets);
    liberar_fila(fila_geral);
    liberar_fila(fila_pessoas);
    liberar_fila(fila_tipos);
    liberar_fila(fila_pets);

    if (!ok) fputs("[ERRO] Falha de entrada, integridade ou persistencia.\n", stderr);
    else puts("Cadastros salvos.");
    return ok ? EXIT_SUCCESS : EXIT_FAILURE;
}
