/*
 * MEU IDOSO BEM
 * Sistema em C para acompanhar o cuidado de idosos.
 *
 * Perfis:
 *   - Responsavel: gerencia idosos, cuidadores e tarefas, ve os indicadores.
 *   - Cuidador: ve as tarefas dos idosos vinculados e registra a execucao.
 *
 * Todos os dados ficam gravados no arquivo meu_idoso_bem.txt.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <time.h>

#ifdef _WIN32
#include <conio.h> // usado para esconder a senha com asteriscos no Windows
#endif

#define MAXIMO_USUARIOS 50
#define MAXIMO_IDOSOS 50
#define MAXIMO_TAREFAS 100
#define ARQUIVO "meu_idoso_bem.txt"
#define ARQUIVO_TEMPORARIO "meu_idoso_bem.tmp"
#define MAXIMO_TENTATIVAS_LOGIN 3

#define TIPO_RESPONSAVEL 1
#define TIPO_CUIDADOR 2

// ---------- Estruturas ----------
typedef struct {
    int codigo;
    char nome[50];
    char email[50];
    char senha[30];
    int tipo;               // 1 = responsavel, 2 = cuidador
    int codigoResponsavel;  // so para cuidador (0 quando for responsavel)
    char cpf[12];           // somente os 11 numeros
    char telefone[16];      // somente numeros (DDD + numero)
} Usuario;

typedef struct {
    int codigo;
    char nome[50];
    int idade;
    int codigoResponsavel;
    int codigoCuidador;     // 0 = ainda sem cuidador
    char cpf[12];           // opcional (vazio = nao informado)
    char telefone[16];      // opcional (vazio = nao informado)
} Idoso;

typedef struct {
    int codigo;
    int codigoIdoso;
    char descricao[50];
    char horario[10];       // formato HH:MM
    int periodicidade;      // 6 = 6x6, 12 = 12x12
    int feita;              // 0 = pendente, 1 = feita
    int diaSemana;          // dia em que foi feita (1 = Dom ... 7 = Sab), 0 = nao feita
} Tarefa;

// ---------- Vetores e contadores ----------
Usuario usuarios[MAXIMO_USUARIOS];
Idoso idosos[MAXIMO_IDOSOS];
Tarefa tarefas[MAXIMO_TAREFAS];
int quantidadeUsuarios = 0;
int quantidadeIdosos = 0;
int quantidadeTarefas = 0;

// Matriz - 7 dias x 4 periodos (madrugada, manha, tarde, noite)
int controleSemanal[7][4];

const char *nomesDias[7] = {"Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sab"};

// ---------- Visual ----------
void limparRestoDaLinha(void) {
    int caractere;
    do {
        caractere = getchar();
    } while (caractere != '\n' && caractere != EOF);
}

// Limpa o terminal para as informacoes antigas nao ficarem acumulando
void limparTela(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

// Espera o usuario ler as mensagens antes de a tela ser limpa
void pausar(void) {
    char linha[200];
    printf("\nPressione Enter para continuar...");
    if (fgets(linha, sizeof(linha), stdin) != NULL && strchr(linha, '\n') == NULL)
        limparRestoDaLinha();
}

// Cada titulo comeca uma tela nova
void titulo(const char *texto) {
    limparTela();
    printf("========================================\n");
    printf("  %s\n", texto);
    printf("========================================\n");
}

// ---------- Leitura segura do teclado ----------
int textoSoTemEspacos(const char *texto) {
    for (int indice = 0; texto[indice] != '\0'; indice++) {
        if (!isspace((unsigned char)texto[indice])) return 0;
    }
    return 1;
}

// Le um texto, nao deixa vazio, nao deixa passar do tamanho e nao aceita ';'
// (o ponto e virgula e usado para separar os campos no arquivo)
void lerTextoComRegra(const char *mensagem, char *destino, int tamanhoMaximo, int permiteVazio) {
    char linha[200];
    int textoValido = 0;

    while (textoValido == 0) {
        printf("%s", mensagem);
        if (fgets(linha, sizeof(linha), stdin) == NULL) {
            printf("\nEntrada encerrada. Saindo do sistema.\n");
            exit(0);
        }
        if (strchr(linha, '\n') == NULL) limparRestoDaLinha();
        linha[strcspn(linha, "\n")] = '\0';

        if (textoSoTemEspacos(linha) && permiteVazio) {
            destino[0] = '\0';
            textoValido = 1;
        } else if (textoSoTemEspacos(linha)) {
            printf("Este campo nao pode ficar vazio!\n");
        } else if (strchr(linha, ';') != NULL) {
            printf("Nao use o caractere ';' neste campo!\n");
        } else if ((int)strlen(linha) >= tamanhoMaximo) {
            printf("Texto muito grande! Use no maximo %d caracteres.\n", tamanhoMaximo - 1);
        } else {
            strcpy(destino, linha);
            textoValido = 1;
        }
    }
}

// Campo obrigatorio
void lerTexto(const char *mensagem, char *destino, int tamanhoMaximo) {
    lerTextoComRegra(mensagem, destino, tamanhoMaximo, 0);
}

// Campo opcional (apertar Enter deixa em branco)
void lerTextoOpcional(const char *mensagem, char *destino, int tamanhoMaximo) {
    lerTextoComRegra(mensagem, destino, tamanhoMaximo, 1);
}

// Le uma senha mostrando * no lugar das letras (no Windows).
// Em outros sistemas usa a leitura normal.
void lerTextoSenha(const char *mensagem, char *destino, int tamanhoMaximo) {
#ifdef _WIN32
    char senha[100];
    int senhaValida = 0;

    while (senhaValida == 0) {
        int tamanho = 0;
        int tecla;

        printf("%s", mensagem);
        while (1) {
            tecla = _getch();
            if (tecla == '\r' || tecla == '\n') break;
            if (tecla == 0 || tecla == 224) { // teclas especiais (setas, F1...)
                _getch();
                continue;
            }
            if (tecla == 8) { // backspace
                if (tamanho > 0) {
                    tamanho--;
                    printf("\b \b");
                }
            } else if (tecla >= 32 && tamanho < 99) {
                senha[tamanho] = (char)tecla;
                tamanho++;
                printf("*");
            }
        }
        senha[tamanho] = '\0';
        printf("\n");

        if (textoSoTemEspacos(senha)) {
            printf("Este campo nao pode ficar vazio!\n");
        } else if (strchr(senha, ';') != NULL) {
            printf("Nao use o caractere ';' neste campo!\n");
        } else if ((int)strlen(senha) >= tamanhoMaximo) {
            printf("Texto muito grande! Use no maximo %d caracteres.\n", tamanhoMaximo - 1);
        } else {
            strcpy(destino, senha);
            senhaValida = 1;
        }
    }
#else
    lerTexto(mensagem, destino, tamanhoMaximo);
#endif
}

// Le um numero inteiro sem travar caso o usuario digite letras
int lerInteiro(const char *mensagem) {
    char linha[100];
    int numero;
    char sobra;

    while (1) {
        printf("%s", mensagem);
        if (fgets(linha, sizeof(linha), stdin) == NULL) {
            printf("\nEntrada encerrada. Saindo do sistema.\n");
            exit(0);
        }
        if (strchr(linha, '\n') == NULL) limparRestoDaLinha();

        if (sscanf(linha, "%d %c", &numero, &sobra) == 1) return numero;
        printf("Digite apenas um numero inteiro!\n");
    }
}

int lerInteiroEntre(const char *mensagem, int minimo, int maximo) {
    int numero;
    while (1) {
        numero = lerInteiro(mensagem);
        if (numero >= minimo && numero <= maximo) return numero;
        printf("Valor invalido! Digite um numero entre %d e %d.\n", minimo, maximo);
    }
}

int confirmar(const char *pergunta) {
    printf("%s\n", pergunta);
    return lerInteiroEntre("1 - Sim | 0 - Nao: ", 0, 1);
}

// ---------- Validacoes ----------
void paraMinusculas(char *texto) {
    for (int indice = 0; texto[indice] != '\0'; indice++)
        texto[indice] = (char)tolower((unsigned char)texto[indice]);
}

int emailValido(const char *email) {
    const char *arroba = strchr(email, '@');
    if (arroba == NULL || arroba == email) return 0;     // sem @ ou @ no comeco
    if (strchr(email, ' ') != NULL) return 0;            // espaco no email
    if (strchr(arroba + 1, '@') != NULL) return 0;       // dois @
    if (strchr(arroba, '.') == NULL) return 0;           // sem ponto depois do @
    if (*(arroba + 1) == '.') return 0;                  // ponto logo depois do @
    if (email[strlen(email) - 1] == '.') return 0;       // termina com ponto
    return 1;
}

int horarioValido(const char *horario) {
    if (strlen(horario) != 5) return 0;
    if (horario[2] != ':') return 0;
    if (!isdigit((unsigned char)horario[0]) || !isdigit((unsigned char)horario[1])) return 0;
    if (!isdigit((unsigned char)horario[3]) || !isdigit((unsigned char)horario[4])) return 0;

    int hora = (horario[0] - '0') * 10 + (horario[1] - '0');
    int minuto = (horario[3] - '0') * 10 + (horario[4] - '0');
    if (hora > 23 || minuto > 59) return 0;
    return 1;
}

// Copia so os numeros de um texto (tira pontos, tracos, parenteses e espacos)
void apenasDigitos(const char *origem, char *destino) {
    int posicaoDestino = 0;
    for (int indice = 0; origem[indice] != '\0'; indice++) {
        if (isdigit((unsigned char)origem[indice])) {
            destino[posicaoDestino] = origem[indice];
            posicaoDestino++;
        }
    }
    destino[posicaoDestino] = '\0';
}

// Confere os 11 numeros e os 2 digitos verificadores do CPF
int cpfValido(const char *cpf) {
    if (strlen(cpf) != 11) return 0;

    int todosIguais = 1;
    for (int indice = 1; indice < 11; indice++)
        if (cpf[indice] != cpf[0]) todosIguais = 0;
    if (todosIguais) return 0; // 111.111.111-11 e parecidos nao valem

    for (int tamanho = 9; tamanho <= 10; tamanho++) {
        int soma = 0;
        for (int posicao = 0; posicao < tamanho; posicao++)
            soma += (cpf[posicao] - '0') * (tamanho + 1 - posicao);
        int digito = (soma * 10) % 11;
        if (digito == 10) digito = 0;
        if (digito != cpf[tamanho] - '0') return 0;
    }
    return 1;
}

// Telefone com DDD: 10 numeros (fixo) ou 11 numeros (celular, comeca com 9)
int telefoneValido(const char *telefone) {
    int tamanho = (int)strlen(telefone);
    if (tamanho != 10 && tamanho != 11) return 0;

    int ddd = (telefone[0] - '0') * 10 + (telefone[1] - '0');
    if (ddd < 11) return 0;
    if (tamanho == 11 && telefone[2] != '9') return 0;
    return 1;
}

// Deixa o CPF bonito para mostrar na tela (saida precisa ter 20 posicoes)
void formatarCpf(const char *cpf, char *saida) {
    if (strlen(cpf) != 11) {
        strcpy(saida, "nao informado");
        return;
    }
    sprintf(saida, "%.3s.%.3s.%.3s-%.2s", cpf, cpf + 3, cpf + 6, cpf + 9);
}

void formatarTelefone(const char *telefone, char *saida) {
    if (strlen(telefone) == 11)
        sprintf(saida, "(%.2s) %.5s-%.4s", telefone, telefone + 2, telefone + 7);
    else if (strlen(telefone) == 10)
        sprintf(saida, "(%.2s) %.4s-%.4s", telefone, telefone + 2, telefone + 6);
    else
        strcpy(saida, "nao informado");
}

// ---------- Buscas ----------
int buscarUsuarioPorCodigo(int codigo) {
    for (int indice = 0; indice < quantidadeUsuarios; indice++)
        if (usuarios[indice].codigo == codigo) return indice;
    return -1;
}

int buscarIdosoPorCodigo(int codigo) {
    for (int indice = 0; indice < quantidadeIdosos; indice++)
        if (idosos[indice].codigo == codigo) return indice;
    return -1;
}

int buscarTarefaPorCodigo(int codigo) {
    for (int indice = 0; indice < quantidadeTarefas; indice++)
        if (tarefas[indice].codigo == codigo) return indice;
    return -1;
}

// Retorna a posicao do idoso somente se ele for deste responsavel
int buscarIdosoDoResponsavel(int codigoIdoso, int codigoResponsavel) {
    int posicao = buscarIdosoPorCodigo(codigoIdoso);
    if (posicao == -1) return -1;
    if (idosos[posicao].codigoResponsavel != codigoResponsavel) return -1;
    return posicao;
}

// Retorna a posicao do cuidador somente se ele for deste responsavel
int buscarCuidadorDoResponsavel(int codigoCuidador, int codigoResponsavel) {
    int posicao = buscarUsuarioPorCodigo(codigoCuidador);
    if (posicao == -1) return -1;
    if (usuarios[posicao].tipo != TIPO_CUIDADOR) return -1;
    if (usuarios[posicao].codigoResponsavel != codigoResponsavel) return -1;
    return posicao;
}

int emailExiste(const char *email, int codigoIgnorado) {
    for (int indice = 0; indice < quantidadeUsuarios; indice++) {
        if (usuarios[indice].codigo == codigoIgnorado) continue;
        if (strcmp(usuarios[indice].email, email) == 0) return 1;
    }
    return 0;
}

int cpfExisteEmUsuarios(const char *cpf, int codigoIgnorado) {
    for (int indice = 0; indice < quantidadeUsuarios; indice++) {
        if (usuarios[indice].codigo == codigoIgnorado) continue;
        if (strcmp(usuarios[indice].cpf, cpf) == 0) return 1;
    }
    return 0;
}

int cpfExisteEmIdosos(const char *cpf, int codigoIgnorado) {
    for (int indice = 0; indice < quantidadeIdosos; indice++) {
        if (idosos[indice].codigo == codigoIgnorado) continue;
        if (strcmp(idosos[indice].cpf, cpf) == 0) return 1;
    }
    return 0;
}

// ---------- Codigos novos (maior codigo + 1, assim nunca repete apos excluir) ----------
int proximoCodigoUsuario(void) {
    int maior = 0;
    for (int indice = 0; indice < quantidadeUsuarios; indice++)
        if (usuarios[indice].codigo > maior) maior = usuarios[indice].codigo;
    return maior + 1;
}

int proximoCodigoIdoso(void) {
    int maior = 0;
    for (int indice = 0; indice < quantidadeIdosos; indice++)
        if (idosos[indice].codigo > maior) maior = idosos[indice].codigo;
    return maior + 1;
}

int proximoCodigoTarefa(void) {
    int maior = 0;
    for (int indice = 0; indice < quantidadeTarefas; indice++)
        if (tarefas[indice].codigo > maior) maior = tarefas[indice].codigo;
    return maior + 1;
}

// ---------- Arquivo ----------
// Campo vazio vira "-" no arquivo (assim a leitura nao se perde)
const char *textoParaArquivo(const char *texto) {
    if (texto[0] == '\0') return "-";
    return texto;
}

void salvarArquivo(void) {
    // grava primeiro num arquivo temporario; so troca o original se tudo der certo
    FILE *arquivo = fopen(ARQUIVO_TEMPORARIO, "w");
    if (arquivo == NULL) {
        printf("Erro ao abrir o arquivo para salvar!\n");
        return;
    }
    for (int indice = 0; indice < quantidadeUsuarios; indice++)
        fprintf(arquivo, "USUARIO;%d;%s;%s;%s;%d;%d;%s;%s\n", usuarios[indice].codigo,
                usuarios[indice].nome, usuarios[indice].email, usuarios[indice].senha,
                usuarios[indice].tipo, usuarios[indice].codigoResponsavel,
                textoParaArquivo(usuarios[indice].cpf), textoParaArquivo(usuarios[indice].telefone));
    for (int indice = 0; indice < quantidadeIdosos; indice++)
        fprintf(arquivo, "IDOSO;%d;%s;%d;%d;%d;%s;%s\n", idosos[indice].codigo, idosos[indice].nome,
                idosos[indice].idade, idosos[indice].codigoResponsavel,
                idosos[indice].codigoCuidador,
                textoParaArquivo(idosos[indice].cpf), textoParaArquivo(idosos[indice].telefone));
    for (int indice = 0; indice < quantidadeTarefas; indice++)
        fprintf(arquivo, "TAREFA;%d;%d;%s;%s;%d;%d;%d\n", tarefas[indice].codigo,
                tarefas[indice].codigoIdoso, tarefas[indice].descricao,
                tarefas[indice].horario, tarefas[indice].periodicidade,
                tarefas[indice].feita, tarefas[indice].diaSemana);
    fclose(arquivo);

    remove(ARQUIVO);
    if (rename(ARQUIVO_TEMPORARIO, ARQUIVO) != 0)
        printf("Erro ao atualizar o arquivo de dados!\n");
}

void carregarArquivo(void) {
    FILE *arquivo = fopen(ARQUIVO, "r");
    if (arquivo == NULL) return; // primeira vez: o arquivo ainda nao existe

    char linha[400];
    while (fgets(linha, sizeof(linha), arquivo) != NULL) {
        if (strncmp(linha, "USUARIO;", 8) == 0 && quantidadeUsuarios < MAXIMO_USUARIOS) {
            Usuario *usuario = &usuarios[quantidadeUsuarios];
            if (sscanf(linha, "USUARIO;%d;%49[^;];%49[^;];%29[^;];%d;%d;%11[^;];%15[^;\n]",
                       &usuario->codigo, usuario->nome, usuario->email, usuario->senha,
                       &usuario->tipo, &usuario->codigoResponsavel,
                       usuario->cpf, usuario->telefone) == 8) {
                if (strcmp(usuario->cpf, "-") == 0) usuario->cpf[0] = '\0';
                if (strcmp(usuario->telefone, "-") == 0) usuario->telefone[0] = '\0';
                quantidadeUsuarios++;
            }
        } else if (strncmp(linha, "IDOSO;", 6) == 0 && quantidadeIdosos < MAXIMO_IDOSOS) {
            Idoso *idoso = &idosos[quantidadeIdosos];
            if (sscanf(linha, "IDOSO;%d;%49[^;];%d;%d;%d;%11[^;];%15[^;\n]",
                       &idoso->codigo, idoso->nome, &idoso->idade,
                       &idoso->codigoResponsavel, &idoso->codigoCuidador,
                       idoso->cpf, idoso->telefone) == 7) {
                if (strcmp(idoso->cpf, "-") == 0) idoso->cpf[0] = '\0';
                if (strcmp(idoso->telefone, "-") == 0) idoso->telefone[0] = '\0';
                quantidadeIdosos++;
            }
        } else if (strncmp(linha, "TAREFA;", 7) == 0 && quantidadeTarefas < MAXIMO_TAREFAS) {
            Tarefa *tarefa = &tarefas[quantidadeTarefas];
            if (sscanf(linha, "TAREFA;%d;%d;%49[^;];%9[^;];%d;%d;%d",
                       &tarefa->codigo, &tarefa->codigoIdoso, tarefa->descricao,
                       tarefa->horario, &tarefa->periodicidade, &tarefa->feita,
                       &tarefa->diaSemana) == 7)
                quantidadeTarefas++;
        }
    }
    fclose(arquivo);
}

// ---------- Leitura de campos que se repetem ----------
void lerEmail(char *destino, int codigoIgnorado) {
    char email[50];
    int emailAceito = 0;

    while (emailAceito == 0) {
        lerTexto("Email: ", email, sizeof(email));
        paraMinusculas(email);
        if (!emailValido(email)) {
            printf("Email invalido! Exemplo: nome@dominio.com\n");
        } else if (emailExiste(email, codigoIgnorado)) {
            printf("Esse email ja esta cadastrado!\n");
        } else {
            char confirmacao[50];
            lerTexto("Digite o email novamente para confirmar: ", confirmacao, sizeof(confirmacao));
            paraMinusculas(confirmacao);
            if (strcmp(email, confirmacao) == 0) emailAceito = 1;
            else printf("Os emails nao sao iguais! Digite de novo.\n");
        }
    }
    strcpy(destino, email);
}

void lerCpfUsuario(char *destino, int codigoIgnorado) {
    char textoDigitado[20];
    char cpf[20];
    int cpfAceito = 0;

    while (cpfAceito == 0) {
        lerTexto("CPF (somente numeros ou 000.000.000-00): ", textoDigitado, sizeof(textoDigitado));
        apenasDigitos(textoDigitado, cpf);
        if (!cpfValido(cpf)) {
            printf("CPF invalido! Confira os numeros digitados.\n");
        } else if (cpfExisteEmUsuarios(cpf, codigoIgnorado)) {
            printf("Esse CPF ja esta cadastrado!\n");
        } else {
            cpfAceito = 1;
        }
    }
    strcpy(destino, cpf);
}

// CPF do idoso e opcional: Enter deixa em branco
void lerCpfIdoso(char *destino, int codigoIgnorado) {
    char textoDigitado[20];
    char cpf[20];
    int cpfAceito = 0;

    while (cpfAceito == 0) {
        lerTextoOpcional("CPF do idoso (opcional, Enter para pular): ", textoDigitado, sizeof(textoDigitado));
        if (textoDigitado[0] == '\0') {
            destino[0] = '\0';
            return;
        }
        apenasDigitos(textoDigitado, cpf);
        if (!cpfValido(cpf)) {
            printf("CPF invalido! Confira os numeros ou deixe em branco.\n");
        } else if (cpfExisteEmIdosos(cpf, codigoIgnorado)) {
            printf("Esse CPF ja esta cadastrado em outro idoso!\n");
        } else {
            cpfAceito = 1;
        }
    }
    strcpy(destino, cpf);
}

// obrigatorio = 1 (responsavel e cuidador) ou 0 (idoso)
void lerTelefone(char *destino, int obrigatorio) {
    char textoDigitado[20];
    char telefone[20];
    int telefoneAceito = 0;

    while (telefoneAceito == 0) {
        if (obrigatorio) {
            lerTexto("Telefone com DDD (ex: (11) 91234-5678): ", textoDigitado, sizeof(textoDigitado));
        } else {
            lerTextoOpcional("Telefone com DDD (opcional, Enter para pular): ", textoDigitado, sizeof(textoDigitado));
            if (textoDigitado[0] == '\0') {
                destino[0] = '\0';
                return;
            }
        }
        apenasDigitos(textoDigitado, telefone);
        if (telefoneValido(telefone)) telefoneAceito = 1;
        else printf("Telefone invalido! Use DDD + numero (10 ou 11 digitos).\n");
    }
    strcpy(destino, telefone);
}

void lerSenha(const char *mensagem, char *destino) {
    char senha[30];
    int senhaAceita = 0;

    while (senhaAceita == 0) {
        lerTextoSenha(mensagem, senha, sizeof(senha));
        if (strlen(senha) < 4) printf("A senha precisa ter pelo menos 4 caracteres!\n");
        else senhaAceita = 1;
    }
    strcpy(destino, senha);
}

void lerHorario(char *destino) {
    char horario[10];
    int horarioAceito = 0;

    while (horarioAceito == 0) {
        lerTexto("Horario (formato HH:MM, ex: 08:00): ", horario, sizeof(horario));
        if (horarioValido(horario)) horarioAceito = 1;
        else printf("Horario invalido! Use HH:MM, de 00:00 ate 23:59.\n");
    }
    strcpy(destino, horario);
}

int lerPeriodicidade(void) {
    printf("Periodicidade da tarefa:\n");
    printf("1 - 6x6  (a cada 6 horas)\n");
    printf("2 - 12x12 (a cada 12 horas)\n");
    int escolha = lerInteiroEntre("Escolha: ", 1, 2);
    if (escolha == 1) return 6;
    return 12;
}

const char *textoPeriodicidade(int periodicidade) {
    if (periodicidade == 6) return "6x6";
    return "12x12";
}

// Retorna o periodo: 0 madrugada, 1 manha, 2 tarde, 3 noite
int periodoDoHorario(const char *horario) {
    int hora = (horario[0] - '0') * 10 + (horario[1] - '0');
    if (hora < 6) return 0;
    if (hora < 12) return 1;
    if (hora < 18) return 2;
    return 3;
}

// ---------- Remocoes (usadas nas exclusoes) ----------
void removerTarefaDaPosicao(int posicao) {
    for (int indice = posicao; indice < quantidadeTarefas - 1; indice++)
        tarefas[indice] = tarefas[indice + 1];
    quantidadeTarefas--;
}

void removerIdosoDaPosicao(int posicao) {
    int codigoIdoso = idosos[posicao].codigo;

    // apaga as tarefas desse idoso (de tras para frente para nao pular nenhuma)
    for (int indice = quantidadeTarefas - 1; indice >= 0; indice--)
        if (tarefas[indice].codigoIdoso == codigoIdoso) removerTarefaDaPosicao(indice);

    for (int indice = posicao; indice < quantidadeIdosos - 1; indice++)
        idosos[indice] = idosos[indice + 1];
    quantidadeIdosos--;
}

void removerUsuarioDaPosicao(int posicao) {
    int codigoUsuario = usuarios[posicao].codigo;

    // desvincula o usuario de qualquer idoso
    for (int indice = 0; indice < quantidadeIdosos; indice++)
        if (idosos[indice].codigoCuidador == codigoUsuario) idosos[indice].codigoCuidador = 0;

    for (int indice = posicao; indice < quantidadeUsuarios - 1; indice++)
        usuarios[indice] = usuarios[indice + 1];
    quantidadeUsuarios--;
}

// ---------- Listagens ----------
// Mostra as tarefas de um idoso e retorna quantas foram mostradas
int listarTarefasDoIdoso(int codigoIdoso, int somentePendentes) {
    int quantidadeMostrada = 0;
    for (int indice = 0; indice < quantidadeTarefas; indice++) {
        if (tarefas[indice].codigoIdoso != codigoIdoso) continue;
        if (somentePendentes && tarefas[indice].feita == 1) continue;

        printf("  [ID %d] %s - %s | %s | ", tarefas[indice].codigo, tarefas[indice].horario,
               tarefas[indice].descricao, textoPeriodicidade(tarefas[indice].periodicidade));
        if (tarefas[indice].feita == 1)
            printf("(feita - %s)\n", nomesDias[tarefas[indice].diaSemana - 1]);
        else
            printf("(pendente)\n");
        quantidadeMostrada++;
    }
    return quantidadeMostrada;
}

int listarIdososDoResponsavel(int codigoResponsavel) {
    int quantidadeMostrada = 0;
    for (int indice = 0; indice < quantidadeIdosos; indice++) {
        if (idosos[indice].codigoResponsavel != codigoResponsavel) continue;

        printf("[ID %d] %s, %d anos | Cuidador: ", idosos[indice].codigo,
               idosos[indice].nome, idosos[indice].idade);
        int posicaoCuidador = buscarUsuarioPorCodigo(idosos[indice].codigoCuidador);
        if (posicaoCuidador == -1) printf("sem cuidador\n");
        else printf("%s\n", usuarios[posicaoCuidador].nome);
        quantidadeMostrada++;
    }
    return quantidadeMostrada;
}

int listarCuidadoresDoResponsavel(int codigoResponsavel) {
    int quantidadeMostrada = 0;
    for (int indice = 0; indice < quantidadeUsuarios; indice++) {
        if (usuarios[indice].tipo != TIPO_CUIDADOR) continue;
        if (usuarios[indice].codigoResponsavel != codigoResponsavel) continue;

        char telefoneTexto[20];
        formatarTelefone(usuarios[indice].telefone, telefoneTexto);
        printf("[ID %d] %s | %s | %s | Cuida de: ", usuarios[indice].codigo,
               usuarios[indice].nome, usuarios[indice].email, telefoneTexto);
        int cuidaDeAlguem = 0;
        for (int posicaoIdoso = 0; posicaoIdoso < quantidadeIdosos; posicaoIdoso++) {
            if (idosos[posicaoIdoso].codigoCuidador == usuarios[indice].codigo) {
                if (cuidaDeAlguem) printf(", ");
                printf("%s", idosos[posicaoIdoso].nome);
                cuidaDeAlguem = 1;
            }
        }
        if (!cuidaDeAlguem) printf("ninguem ainda");
        printf("\n");
        quantidadeMostrada++;
    }
    return quantidadeMostrada;
}

// Mostra as tarefas de todos os idosos do responsavel e retorna o total
int listarTodasTarefasDoResponsavel(int codigoResponsavel) {
    int total = 0;
    for (int indice = 0; indice < quantidadeIdosos; indice++) {
        if (idosos[indice].codigoResponsavel != codigoResponsavel) continue;

        printf("Idoso: %s\n", idosos[indice].nome);
        int quantidadeDoIdoso = listarTarefasDoIdoso(idosos[indice].codigo, 0);
        if (quantidadeDoIdoso == 0) printf("  Nenhuma tarefa cadastrada.\n");
        total += quantidadeDoIdoso;
    }
    return total;
}

// ---------- Cadastro do usuario (login, cadastro e Meu cadastro) ----------
int login(void) {
    char identificacao[50];
    char cpfDigitado[50];
    char senha[30];

    titulo("LOGIN");
    lerTexto("Email ou CPF: ", identificacao, sizeof(identificacao));
    lerTextoSenha("Senha: ", senha, sizeof(senha));

    int entrouComEmail = (strchr(identificacao, '@') != NULL);
    if (entrouComEmail) paraMinusculas(identificacao);
    else apenasDigitos(identificacao, cpfDigitado);

    for (int indice = 0; indice < quantidadeUsuarios; indice++) {
        int identificacaoConfere;
        if (entrouComEmail)
            identificacaoConfere = (strcmp(usuarios[indice].email, identificacao) == 0);
        else
            identificacaoConfere = (strcmp(usuarios[indice].cpf, cpfDigitado) == 0);

        if (identificacaoConfere && strcmp(usuarios[indice].senha, senha) == 0)
            return usuarios[indice].codigo;
    }
    printf("Email/CPF ou senha incorretos!\n");
    printf("Dica: voce pode entrar com o CPF no lugar do email.\n");
    printf("Para alterar email, senha ou telefone use a opcao 3 do menu inicial.\n");
    return 0;
}

void cadastrarResponsavel(void) {
    if (quantidadeUsuarios >= MAXIMO_USUARIOS) {
        printf("Limite de usuarios atingido!\n");
        return;
    }
    Usuario novoUsuario;
    titulo("CADASTRO DE RESPONSAVEL");
    lerCpfUsuario(novoUsuario.cpf, 0);
    lerTexto("Nome: ", novoUsuario.nome, sizeof(novoUsuario.nome));
    lerEmail(novoUsuario.email, 0);
    lerTelefone(novoUsuario.telefone, 1);
    lerSenha("Senha (minimo 4 caracteres): ", novoUsuario.senha);

    novoUsuario.codigo = proximoCodigoUsuario();
    novoUsuario.tipo = TIPO_RESPONSAVEL;
    novoUsuario.codigoResponsavel = 0;
    usuarios[quantidadeUsuarios] = novoUsuario;
    quantidadeUsuarios++;
    salvarArquivo();
    printf("Responsavel cadastrado! Ja pode fazer login.\n");
    printf("Voce pode entrar usando o email ou o CPF.\n");
    printf("(Se algum dado ficou errado, entre e use a opcao 'Meu cadastro'.)\n");
}

// Esconde parte do email para mostrar na tela. Exemplo: maria@x.com vira m***@x.com
void mascararEmail(const char *email, char *saida) {
    const char *arroba = strchr(email, '@');
    if (arroba == NULL) {
        strcpy(saida, "***");
        return;
    }
    saida[0] = email[0];
    saida[1] = '\0';
    strcat(saida, "***");
    strcat(saida, arroba);
}

// Acha o cadastro pelo CPF (identificador unico), mostra o email salvo e,
// depois de confirmar a identidade (senha ou 4 ultimos digitos do telefone),
// deixa alterar email, senha e telefone.
void alterarDadosDeAcesso(void) {
    char textoDigitado[20];
    char cpfDigitado[20];
    char emailMascarado[60];
    char senhaDigitada[30];

    titulo("ALTERAR DADOS DE ACESSO");
    lerTexto("Digite o seu CPF: ", textoDigitado, sizeof(textoDigitado));
    apenasDigitos(textoDigitado, cpfDigitado);

    int posicao = -1;
    for (int indice = 0; indice < quantidadeUsuarios; indice++) {
        if (strcmp(usuarios[indice].cpf, cpfDigitado) == 0) posicao = indice;
    }
    if (posicao == -1) {
        printf("Nenhum cadastro encontrado com esse CPF!\n");
        pausar();
        return;
    }

    mascararEmail(usuarios[posicao].email, emailMascarado);
    printf("Cadastro encontrado! Email: %s\n\n", emailMascarado);
    printf("Como deseja confirmar que e voce?\n");
    printf("1 - Com a minha senha\n");
    printf("2 - Esqueci a senha (ultimos 4 digitos do telefone cadastrado)\n");
    printf("0 - Voltar\n");
    int formaDeConfirmacao = lerInteiroEntre("Escolha: ", 0, 2);
    if (formaDeConfirmacao == 0) return;

    // o telefone fica salvo so com numeros; pega os 4 ultimos
    int tamanhoTelefone = (int)strlen(usuarios[posicao].telefone);
    const char *finalDoTelefone = usuarios[posicao].telefone;
    if (tamanhoTelefone >= 4) finalDoTelefone = usuarios[posicao].telefone + tamanhoTelefone - 4;

    int identidadeConfirmada = 0;
    for (int tentativa = 1; tentativa <= MAXIMO_TENTATIVAS_LOGIN && identidadeConfirmada == 0; tentativa++) {
        if (formaDeConfirmacao == 1) {
            lerTextoSenha("Senha: ", senhaDigitada, sizeof(senhaDigitada));
            if (strcmp(senhaDigitada, usuarios[posicao].senha) == 0) identidadeConfirmada = 1;
        } else {
            lerTexto("Ultimos 4 digitos do telefone: ", textoDigitado, sizeof(textoDigitado));
            apenasDigitos(textoDigitado, cpfDigitado); // reaproveita a variavel para guardar so os numeros
            if (tamanhoTelefone >= 4 && strcmp(cpfDigitado, finalDoTelefone) == 0) identidadeConfirmada = 1;
        }

        if (identidadeConfirmada == 0 && tentativa < MAXIMO_TENTATIVAS_LOGIN)
            printf("Dado incorreto! Tentativa %d de %d.\n", tentativa, MAXIMO_TENTATIVAS_LOGIN);
    }
    if (identidadeConfirmada == 0) {
        printf("Dado incorreto! Numero maximo de tentativas atingido.\n");
        pausar();
        return;
    }

    int opcao;
    do {
        titulo("ALTERAR DADOS DE ACESSO");
        printf("Ola, %s\n\n", usuarios[posicao].nome);
        printf("Email   : %s\n", usuarios[posicao].email);
        printf("Telefone: ");
        char telefoneTexto[20];
        formatarTelefone(usuarios[posicao].telefone, telefoneTexto);
        printf("%s\n\n", telefoneTexto);
        printf("1 - Alterar email\n");
        printf("2 - Alterar senha\n");
        printf("3 - Alterar telefone\n");
        printf("0 - Voltar\n");
        opcao = lerInteiro("Escolha: ");

        switch (opcao) {
            case 1:
                lerEmail(usuarios[posicao].email, usuarios[posicao].codigo);
                salvarArquivo();
                printf("Email alterado com sucesso!\n");
                break;
            case 2: {
                char novaSenha[30];
                char confirmacaoSenha[30];
                lerSenha("Nova senha (minimo 4 caracteres): ", novaSenha);
                lerTextoSenha("Repita a nova senha: ", confirmacaoSenha, sizeof(confirmacaoSenha));
                if (strcmp(novaSenha, confirmacaoSenha) != 0) {
                    printf("As senhas nao sao iguais! Senha nao alterada.\n");
                } else {
                    strcpy(usuarios[posicao].senha, novaSenha);
                    salvarArquivo();
                    printf("Senha alterada com sucesso!\n");
                }
                break;
            }
            case 3:
                lerTelefone(usuarios[posicao].telefone, 1);
                salvarArquivo();
                printf("Telefone alterado com sucesso!\n");
                break;
            case 0: break;
            default: printf("Opcao invalida!\n");
        }
        if (opcao != 0) pausar();
    } while (opcao != 0);
}

// Serve para responsavel e para cuidador
void meuCadastro(int codigoUsuario) {
    int opcao;
    do {
        int posicao = buscarUsuarioPorCodigo(codigoUsuario);
        char cpfTexto[20];
        char telefoneTexto[20];
        formatarCpf(usuarios[posicao].cpf, cpfTexto);
        formatarTelefone(usuarios[posicao].telefone, telefoneTexto);
        titulo("MEU CADASTRO");
        printf("Nome    : %s\n", usuarios[posicao].nome);
        printf("CPF     : %s\n", cpfTexto);
        printf("Email   : %s\n", usuarios[posicao].email);
        printf("Telefone: %s\n", telefoneTexto);
        printf("Tipo    : %s\n\n", usuarios[posicao].tipo == TIPO_RESPONSAVEL ? "Responsavel" : "Cuidador");
        printf("1 - Alterar nome\n");
        printf("2 - Alterar email\n");
        printf("3 - Alterar senha\n");
        printf("4 - Alterar CPF\n");
        printf("5 - Alterar telefone\n");
        printf("0 - Voltar\n");
        opcao = lerInteiro("Escolha: ");

        switch (opcao) {
            case 1:
                lerTexto("Novo nome: ", usuarios[posicao].nome, sizeof(usuarios[posicao].nome));
                salvarArquivo();
                printf("Nome alterado!\n");
                break;
            case 2:
                lerEmail(usuarios[posicao].email, usuarios[posicao].codigo);
                salvarArquivo();
                printf("Email alterado!\n");
                break;
            case 3: {
                char senhaAtual[30];
                lerTextoSenha("Senha atual: ", senhaAtual, sizeof(senhaAtual));
                if (strcmp(senhaAtual, usuarios[posicao].senha) != 0) {
                    printf("Senha atual incorreta!\n");
                } else {
                    lerSenha("Nova senha (minimo 4 caracteres): ", usuarios[posicao].senha);
                    salvarArquivo();
                    printf("Senha alterada!\n");
                }
                break;
            }
            case 4:
                lerCpfUsuario(usuarios[posicao].cpf, usuarios[posicao].codigo);
                salvarArquivo();
                printf("CPF alterado!\n");
                break;
            case 5:
                lerTelefone(usuarios[posicao].telefone, 1);
                salvarArquivo();
                printf("Telefone alterado!\n");
                break;
            case 0: break;
            default: printf("Opcao invalida!\n");
        }
        if (opcao != 0) pausar();
    } while (opcao != 0);
}

// ---------- Responsavel: gerenciar idosos ----------
void cadastrarIdoso(int codigoResponsavel) {
    if (quantidadeIdosos >= MAXIMO_IDOSOS) {
        printf("Limite de idosos atingido!\n");
        return;
    }
    Idoso novoIdoso;
    titulo("CADASTRAR IDOSO");
    lerTexto("Nome do idoso: ", novoIdoso.nome, sizeof(novoIdoso.nome));
    novoIdoso.idade = lerInteiroEntre("Idade (60 a 120): ", 60, 120);
    lerCpfIdoso(novoIdoso.cpf, 0);
    lerTelefone(novoIdoso.telefone, 0);

    novoIdoso.codigo = proximoCodigoIdoso();
    novoIdoso.codigoResponsavel = codigoResponsavel;
    novoIdoso.codigoCuidador = 0;
    idosos[quantidadeIdosos] = novoIdoso;
    quantidadeIdosos++;
    salvarArquivo();
    printf("Idoso cadastrado!\n");
}

void alterarIdoso(int codigoResponsavel) {
    titulo("ALTERAR IDOSO");
    if (listarIdososDoResponsavel(codigoResponsavel) == 0) {
        printf("Nenhum idoso cadastrado.\n");
        return;
    }
    int codigoIdoso = lerInteiro("ID do idoso (0 para cancelar): ");
    if (codigoIdoso == 0) return;

    int posicao = buscarIdosoDoResponsavel(codigoIdoso, codigoResponsavel);
    if (posicao == -1) {
        printf("Idoso nao encontrado!\n");
        return;
    }
    lerTexto("Novo nome: ", idosos[posicao].nome, sizeof(idosos[posicao].nome));
    idosos[posicao].idade = lerInteiroEntre("Nova idade (60 a 120): ", 60, 120);
    lerCpfIdoso(idosos[posicao].cpf, idosos[posicao].codigo);
    lerTelefone(idosos[posicao].telefone, 0);
    salvarArquivo();
    printf("Idoso alterado!\n");
}

void excluirIdoso(int codigoResponsavel) {
    titulo("EXCLUIR IDOSO");
    if (listarIdososDoResponsavel(codigoResponsavel) == 0) {
        printf("Nenhum idoso cadastrado.\n");
        return;
    }
    int codigoIdoso = lerInteiro("ID do idoso (0 para cancelar): ");
    if (codigoIdoso == 0) return;

    int posicao = buscarIdosoDoResponsavel(codigoIdoso, codigoResponsavel);
    if (posicao == -1) {
        printf("Idoso nao encontrado!\n");
        return;
    }
    if (confirmar("Isso tambem apaga todas as tarefas desse idoso. Confirmar?")) {
        removerIdosoDaPosicao(posicao);
        salvarArquivo();
        printf("Idoso excluido!\n");
    } else {
        printf("Exclusao cancelada.\n");
    }
}

void menuIdosos(int codigoResponsavel) {
    int opcao;
    do {
        titulo("GERENCIAR IDOSOS");
        printf("1 - Cadastrar idoso\n");
        printf("2 - Listar idosos\n");
        printf("3 - Alterar idoso\n");
        printf("4 - Excluir idoso\n");
        printf("0 - Voltar\n");
        opcao = lerInteiro("Escolha: ");

        switch (opcao) {
            case 1: cadastrarIdoso(codigoResponsavel); break;
            case 2:
                titulo("IDOSOS CADASTRADOS");
                if (listarIdososDoResponsavel(codigoResponsavel) == 0)
                    printf("Nenhum idoso cadastrado.\n");
                break;
            case 3: alterarIdoso(codigoResponsavel); break;
            case 4: excluirIdoso(codigoResponsavel); break;
            case 0: break;
            default: printf("Opcao invalida!\n");
        }
        if (opcao != 0) pausar();
    } while (opcao != 0);
}

// ---------- Responsavel: gerenciar cuidadores ----------
void cadastrarCuidador(int codigoResponsavel) {
    if (quantidadeUsuarios >= MAXIMO_USUARIOS) {
        printf("Limite de usuarios atingido!\n");
        return;
    }
    Usuario novoCuidador;
    titulo("CADASTRAR CUIDADOR");
    lerCpfUsuario(novoCuidador.cpf, 0);
    lerTexto("Nome do cuidador: ", novoCuidador.nome, sizeof(novoCuidador.nome));
    lerEmail(novoCuidador.email, 0);
    lerTelefone(novoCuidador.telefone, 1);
    lerSenha("Senha do cuidador (minimo 4 caracteres): ", novoCuidador.senha);

    novoCuidador.codigo = proximoCodigoUsuario();
    novoCuidador.tipo = TIPO_CUIDADOR;
    novoCuidador.codigoResponsavel = codigoResponsavel;
    usuarios[quantidadeUsuarios] = novoCuidador;
    quantidadeUsuarios++;
    salvarArquivo();
    printf("Cuidador cadastrado! Use 'Vincular cuidador a idoso' para ligar ele a um idoso.\n");
}

void alterarCuidador(int codigoResponsavel) {
    titulo("ALTERAR CUIDADOR");
    if (listarCuidadoresDoResponsavel(codigoResponsavel) == 0) {
        printf("Nenhum cuidador cadastrado.\n");
        return;
    }
    int codigoCuidador = lerInteiro("ID do cuidador (0 para cancelar): ");
    if (codigoCuidador == 0) return;

    int posicao = buscarCuidadorDoResponsavel(codigoCuidador, codigoResponsavel);
    if (posicao == -1) {
        printf("Cuidador nao encontrado!\n");
        return;
    }
    lerTexto("Novo nome: ", usuarios[posicao].nome, sizeof(usuarios[posicao].nome));
    lerCpfUsuario(usuarios[posicao].cpf, usuarios[posicao].codigo);
    lerEmail(usuarios[posicao].email, usuarios[posicao].codigo);
    lerTelefone(usuarios[posicao].telefone, 1);
    lerSenha("Nova senha (minimo 4 caracteres): ", usuarios[posicao].senha);
    salvarArquivo();
    printf("Cuidador alterado!\n");
}

void vincularCuidador(int codigoResponsavel) {
    titulo("VINCULAR CUIDADOR A IDOSO");
    if (listarCuidadoresDoResponsavel(codigoResponsavel) == 0) {
        printf("Cadastre um cuidador primeiro!\n");
        return;
    }
    int codigoCuidador = lerInteiro("ID do cuidador (0 para cancelar): ");
    if (codigoCuidador == 0) return;
    if (buscarCuidadorDoResponsavel(codigoCuidador, codigoResponsavel) == -1) {
        printf("Cuidador nao encontrado!\n");
        return;
    }

    printf("\nIdosos sem cuidador:\n");
    int encontrouIdoso = 0;
    for (int indice = 0; indice < quantidadeIdosos; indice++) {
        if (idosos[indice].codigoResponsavel == codigoResponsavel &&
            idosos[indice].codigoCuidador == 0) {
            printf("[ID %d] %s\n", idosos[indice].codigo, idosos[indice].nome);
            encontrouIdoso = 1;
        }
    }
    if (!encontrouIdoso) {
        printf("Nao ha idosos sem cuidador. Cadastre um idoso ou desvincule um cuidador.\n");
        return;
    }

    int codigoIdoso = lerInteiro("ID do idoso (0 para cancelar): ");
    if (codigoIdoso == 0) return;
    int posicaoIdoso = buscarIdosoDoResponsavel(codigoIdoso, codigoResponsavel);
    if (posicaoIdoso == -1) {
        printf("Idoso nao encontrado!\n");
    } else if (idosos[posicaoIdoso].codigoCuidador != 0) {
        printf("Esse idoso ja tem cuidador!\n");
    } else {
        idosos[posicaoIdoso].codigoCuidador = codigoCuidador;
        salvarArquivo();
        printf("Cuidador vinculado ao idoso %s!\n", idosos[posicaoIdoso].nome);
    }
}

void desvincularCuidador(int codigoResponsavel) {
    titulo("DESVINCULAR CUIDADOR");
    printf("Idosos que tem cuidador:\n");
    int encontrouIdoso = 0;
    for (int indice = 0; indice < quantidadeIdosos; indice++) {
        if (idosos[indice].codigoResponsavel == codigoResponsavel &&
            idosos[indice].codigoCuidador != 0) {
            int posicaoCuidador = buscarUsuarioPorCodigo(idosos[indice].codigoCuidador);
            printf("[ID %d] %s | Cuidador: %s\n", idosos[indice].codigo, idosos[indice].nome,
                   usuarios[posicaoCuidador].nome);
            encontrouIdoso = 1;
        }
    }
    if (!encontrouIdoso) {
        printf("Nenhum idoso com cuidador vinculado.\n");
        return;
    }

    int codigoIdoso = lerInteiro("ID do idoso (0 para cancelar): ");
    if (codigoIdoso == 0) return;
    int posicaoIdoso = buscarIdosoDoResponsavel(codigoIdoso, codigoResponsavel);
    if (posicaoIdoso == -1 || idosos[posicaoIdoso].codigoCuidador == 0) {
        printf("Idoso nao encontrado ou sem cuidador!\n");
    } else {
        idosos[posicaoIdoso].codigoCuidador = 0;
        salvarArquivo();
        printf("Cuidador desvinculado!\n");
    }
}

void excluirCuidador(int codigoResponsavel) {
    titulo("EXCLUIR CUIDADOR");
    if (listarCuidadoresDoResponsavel(codigoResponsavel) == 0) {
        printf("Nenhum cuidador cadastrado.\n");
        return;
    }
    int codigoCuidador = lerInteiro("ID do cuidador (0 para cancelar): ");
    if (codigoCuidador == 0) return;

    int posicao = buscarCuidadorDoResponsavel(codigoCuidador, codigoResponsavel);
    if (posicao == -1) {
        printf("Cuidador nao encontrado!\n");
        return;
    }
    if (confirmar("Os idosos desse cuidador ficarao sem cuidador. Confirmar?")) {
        removerUsuarioDaPosicao(posicao);
        salvarArquivo();
        printf("Cuidador excluido!\n");
    } else {
        printf("Exclusao cancelada.\n");
    }
}

void menuCuidadores(int codigoResponsavel) {
    int opcao;
    do {
        titulo("GERENCIAR CUIDADORES");
        printf("1 - Cadastrar cuidador\n");
        printf("2 - Listar cuidadores\n");
        printf("3 - Alterar cuidador\n");
        printf("4 - Vincular cuidador a idoso\n");
        printf("5 - Desvincular cuidador de idoso\n");
        printf("6 - Excluir cuidador\n");
        printf("0 - Voltar\n");
        opcao = lerInteiro("Escolha: ");

        switch (opcao) {
            case 1: cadastrarCuidador(codigoResponsavel); break;
            case 2:
                titulo("CUIDADORES CADASTRADOS");
                if (listarCuidadoresDoResponsavel(codigoResponsavel) == 0)
                    printf("Nenhum cuidador cadastrado.\n");
                break;
            case 3: alterarCuidador(codigoResponsavel); break;
            case 4: vincularCuidador(codigoResponsavel); break;
            case 5: desvincularCuidador(codigoResponsavel); break;
            case 6: excluirCuidador(codigoResponsavel); break;
            case 0: break;
            default: printf("Opcao invalida!\n");
        }
        if (opcao != 0) pausar();
    } while (opcao != 0);
}

// ---------- Responsavel: gerenciar tarefas ----------
void cadastrarTarefa(int codigoResponsavel) {
    titulo("CADASTRAR TAREFA");
    if (quantidadeTarefas >= MAXIMO_TAREFAS) {
        printf("Limite de tarefas atingido!\n");
        return;
    }
    if (listarIdososDoResponsavel(codigoResponsavel) == 0) {
        printf("Cadastre um idoso primeiro!\n");
        return;
    }
    int codigoIdoso = lerInteiro("ID do idoso (0 para cancelar): ");
    if (codigoIdoso == 0) return;
    if (buscarIdosoDoResponsavel(codigoIdoso, codigoResponsavel) == -1) {
        printf("Idoso nao encontrado!\n");
        return;
    }

    Tarefa novaTarefa;
    novaTarefa.codigo = proximoCodigoTarefa();
    novaTarefa.codigoIdoso = codigoIdoso;
    lerTexto("Descricao (ex: dar remedio): ", novaTarefa.descricao, sizeof(novaTarefa.descricao));
    lerHorario(novaTarefa.horario);
    novaTarefa.periodicidade = lerPeriodicidade();
    novaTarefa.feita = 0;
    novaTarefa.diaSemana = 0;

    tarefas[quantidadeTarefas] = novaTarefa;
    quantidadeTarefas++;
    salvarArquivo();
    printf("Tarefa cadastrada!\n");
}

void alterarTarefa(int codigoResponsavel) {
    titulo("ALTERAR TAREFA");
    if (listarTodasTarefasDoResponsavel(codigoResponsavel) == 0) {
        printf("Nenhuma tarefa cadastrada.\n");
        return;
    }
    int codigoTarefa = lerInteiro("ID da tarefa (0 para cancelar): ");
    if (codigoTarefa == 0) return;

    int posicao = buscarTarefaPorCodigo(codigoTarefa);
    if (posicao == -1 ||
        buscarIdosoDoResponsavel(tarefas[posicao].codigoIdoso, codigoResponsavel) == -1) {
        printf("Tarefa nao encontrada!\n");
        return;
    }
    lerTexto("Nova descricao: ", tarefas[posicao].descricao, sizeof(tarefas[posicao].descricao));
    lerHorario(tarefas[posicao].horario);
    tarefas[posicao].periodicidade = lerPeriodicidade();

    if (tarefas[posicao].feita == 1) {
        if (confirmar("Essa tarefa ja esta feita. Deseja marcar como pendente de novo?")) {
            tarefas[posicao].feita = 0;
            tarefas[posicao].diaSemana = 0;
        }
    }
    salvarArquivo();
    printf("Tarefa alterada!\n");
}

void excluirTarefa(int codigoResponsavel) {
    titulo("EXCLUIR TAREFA");
    if (listarTodasTarefasDoResponsavel(codigoResponsavel) == 0) {
        printf("Nenhuma tarefa cadastrada.\n");
        return;
    }
    int codigoTarefa = lerInteiro("ID da tarefa (0 para cancelar): ");
    if (codigoTarefa == 0) return;

    int posicao = buscarTarefaPorCodigo(codigoTarefa);
    if (posicao == -1 ||
        buscarIdosoDoResponsavel(tarefas[posicao].codigoIdoso, codigoResponsavel) == -1) {
        printf("Tarefa nao encontrada!\n");
        return;
    }
    if (confirmar("Confirmar a exclusao da tarefa?")) {
        removerTarefaDaPosicao(posicao);
        salvarArquivo();
        printf("Tarefa excluida!\n");
    } else {
        printf("Exclusao cancelada.\n");
    }
}

void menuTarefas(int codigoResponsavel) {
    int opcao;
    do {
        titulo("GERENCIAR TAREFAS");
        printf("1 - Cadastrar tarefa\n");
        printf("2 - Listar tarefas\n");
        printf("3 - Alterar tarefa\n");
        printf("4 - Excluir tarefa\n");
        printf("0 - Voltar\n");
        opcao = lerInteiro("Escolha: ");

        switch (opcao) {
            case 1: cadastrarTarefa(codigoResponsavel); break;
            case 2:
                titulo("TAREFAS");
                if (listarTodasTarefasDoResponsavel(codigoResponsavel) == 0)
                    printf("Nenhuma tarefa cadastrada.\n");
                break;
            case 3: alterarTarefa(codigoResponsavel); break;
            case 4: excluirTarefa(codigoResponsavel); break;
            case 0: break;
            default: printf("Opcao invalida!\n");
        }
        if (opcao != 0) pausar();
    } while (opcao != 0);
}

// ---------- Responsavel: indicadores ----------
// Preenche a matriz 7x4 com as tarefas feitas dos idosos do responsavel
void montarControleSemanal(int codigoResponsavel) {
    for (int linhaDia = 0; linhaDia < 7; linhaDia++)
        for (int colunaPeriodo = 0; colunaPeriodo < 4; colunaPeriodo++)
            controleSemanal[linhaDia][colunaPeriodo] = 0;

    for (int indice = 0; indice < quantidadeTarefas; indice++) {
        if (tarefas[indice].feita != 1) continue;
        if (buscarIdosoDoResponsavel(tarefas[indice].codigoIdoso, codigoResponsavel) == -1) continue;

        int linhaDia = tarefas[indice].diaSemana - 1;
        int colunaPeriodo = periodoDoHorario(tarefas[indice].horario);
        controleSemanal[linhaDia][colunaPeriodo]++;
    }
}

void consultarIndicadores(int codigoResponsavel) {
    titulo("INDICADORES");

    int possuiIdoso = 0;
    for (int indice = 0; indice < quantidadeIdosos; indice++)
        if (idosos[indice].codigoResponsavel == codigoResponsavel) possuiIdoso = 1;
    if (!possuiIdoso) {
        printf("Cadastre um idoso primeiro!\n");
        return;
    }

    // ----- Tabela 1: resumo por idoso -----
    int totalGeral = 0;
    int feitasGeral = 0;

    printf("\nRESUMO POR IDOSO\n");
    printf("-------------------------------------------------------------------------\n");
    printf("%-4s%-18s%7s%8s%11s%6s%7s%12s\n", "ID", "Idoso", "Total", "Feitas",
           "Pendentes", "6x6", "12x12", "Cumprido");
    printf("-------------------------------------------------------------------------\n");

    for (int indice = 0; indice < quantidadeIdosos; indice++) {
        if (idosos[indice].codigoResponsavel != codigoResponsavel) continue;

        int total = 0, feitas = 0, tarefasSeisPorSeis = 0, tarefasDozePorDoze = 0;
        for (int posicaoTarefa = 0; posicaoTarefa < quantidadeTarefas; posicaoTarefa++) {
            if (tarefas[posicaoTarefa].codigoIdoso != idosos[indice].codigo) continue;
            total++;
            if (tarefas[posicaoTarefa].feita == 1) feitas++;
            if (tarefas[posicaoTarefa].periodicidade == 6) tarefasSeisPorSeis++;
            else tarefasDozePorDoze++;
        }

        char textoCumprimento[10];
        if (total > 0) sprintf(textoCumprimento, "%.1f%%", (feitas * 100.0) / total);
        else strcpy(textoCumprimento, "-");

        // %-18.18s corta nomes muito grandes para a tabela nao quebrar
        printf("%-4d%-18.18s%7d%8d%11d%6d%7d%12s\n", idosos[indice].codigo, idosos[indice].nome,
               total, feitas, total - feitas, tarefasSeisPorSeis, tarefasDozePorDoze,
               textoCumprimento);

        totalGeral += total;
        feitasGeral += feitas;
    }
    printf("-------------------------------------------------------------------------\n");
    if (totalGeral > 0)
        printf("Cumprimento geral: %.1f%% (%d de %d tarefas feitas)\n",
               (feitasGeral * 100.0) / totalGeral, feitasGeral, totalGeral);
    else
        printf("Nenhuma tarefa cadastrada ainda.\n");

    // ----- Tabela 2: tarefas feitas por dia e periodo (so aparece se houver dados) -----
    printf("\nTAREFAS FEITAS POR DIA E PERIODO\n");
    if (feitasGeral == 0) {
        printf("Nenhuma tarefa feita ainda.\n");
        return;
    }

    montarControleSemanal(codigoResponsavel);
    int totalPorPeriodo[4] = {0, 0, 0, 0};

    printf("-------------------------------------------------\n");
    printf("%-6s%11s%8s%8s%8s%8s\n", "Dia", "Madrugada", "Manha", "Tarde", "Noite", "Total");
    printf("-------------------------------------------------\n");
    for (int linhaDia = 0; linhaDia < 7; linhaDia++) {
        int totalDoDia = 0;
        printf("%-6s", nomesDias[linhaDia]);
        for (int colunaPeriodo = 0; colunaPeriodo < 4; colunaPeriodo++) {
            int largura = (colunaPeriodo == 0) ? 11 : 8;
            printf("%*d", largura, controleSemanal[linhaDia][colunaPeriodo]);
            totalDoDia += controleSemanal[linhaDia][colunaPeriodo];
            totalPorPeriodo[colunaPeriodo] += controleSemanal[linhaDia][colunaPeriodo];
        }
        printf("%8d\n", totalDoDia);
    }
    printf("-------------------------------------------------\n");
    printf("%-6s%11d%8d%8d%8d%8d\n", "Total", totalPorPeriodo[0], totalPorPeriodo[1],
           totalPorPeriodo[2], totalPorPeriodo[3], feitasGeral);
}

void menuResponsavel(int codigoResponsavel) {
    int opcao;
    do {
        int posicao = buscarUsuarioPorCodigo(codigoResponsavel);
        titulo("AREA DO RESPONSAVEL");
        printf("Ola, %s\n\n", usuarios[posicao].nome);
        printf("1 - Gerenciar idosos\n");
        printf("2 - Gerenciar cuidadores\n");
        printf("3 - Gerenciar tarefas\n");
        printf("4 - Consultar indicadores\n");
        printf("5 - Meu cadastro\n");
        printf("0 - Sair\n");
        opcao = lerInteiro("Escolha: ");

        switch (opcao) {
            case 1: menuIdosos(codigoResponsavel); break;
            case 2: menuCuidadores(codigoResponsavel); break;
            case 3: menuTarefas(codigoResponsavel); break;
            case 4: consultarIndicadores(codigoResponsavel); pausar(); break;
            case 5: meuCadastro(codigoResponsavel); break;
            case 0: break;
            default: printf("Opcao invalida!\n"); pausar();
        }
    } while (opcao != 0);
}

// ---------- Cuidador ----------
void verTarefasDoCuidador(int codigoCuidador) {
    titulo("MINHAS TAREFAS");
    int encontrouIdoso = 0;
    for (int indice = 0; indice < quantidadeIdosos; indice++) {
        if (idosos[indice].codigoCuidador != codigoCuidador) continue;

        printf("Idoso: %s\n", idosos[indice].nome);
        if (listarTarefasDoIdoso(idosos[indice].codigo, 0) == 0)
            printf("  Nenhuma tarefa cadastrada.\n");
        encontrouIdoso = 1;
    }
    if (!encontrouIdoso) printf("Voce ainda nao esta vinculado a nenhum idoso.\n");
}

// Descobre o dia da semana de hoje: 1 = Dom ... 7 = Sab
int diaDaSemanaDeHoje(void) {
    time_t agora = time(NULL);
    struct tm *dataAtual = localtime(&agora);
    return dataAtual->tm_wday + 1;
}

void registrarExecucao(int codigoCuidador) {
    titulo("REGISTRAR EXECUCAO");
    int totalPendentes = 0;
    for (int indice = 0; indice < quantidadeIdosos; indice++) {
        if (idosos[indice].codigoCuidador != codigoCuidador) continue;

        printf("Idoso: %s\n", idosos[indice].nome);
        totalPendentes += listarTarefasDoIdoso(idosos[indice].codigo, 1);
    }
    if (totalPendentes == 0) {
        printf("Nenhuma tarefa pendente.\n");
        return;
    }

    int codigoTarefa = lerInteiro("\nID da tarefa que foi feita (0 para cancelar): ");
    if (codigoTarefa == 0) return;

    int posicaoTarefa = buscarTarefaPorCodigo(codigoTarefa);
    int tarefaValida = 0;
    if (posicaoTarefa != -1) {
        int posicaoIdoso = buscarIdosoPorCodigo(tarefas[posicaoTarefa].codigoIdoso);
        if (posicaoIdoso != -1 && idosos[posicaoIdoso].codigoCuidador == codigoCuidador &&
            tarefas[posicaoTarefa].feita == 0)
            tarefaValida = 1;
    }
    if (!tarefaValida) {
        printf("ID invalido!\n");
        return;
    }

    int dia = diaDaSemanaDeHoje();
    printf("Hoje e %s.\n", nomesDias[dia - 1]);
    if (!confirmar("Registrar como feita hoje?")) {
        dia = lerInteiroEntre("Dia da semana (1=Dom, 2=Seg, 3=Ter, 4=Qua, 5=Qui, 6=Sex, 7=Sab): ", 1, 7);
    }
    tarefas[posicaoTarefa].feita = 1;
    tarefas[posicaoTarefa].diaSemana = dia;
    salvarArquivo();
    printf("Tarefa marcada como concluida!\n");
}

void menuCuidador(int codigoCuidador) {
    int opcao;
    do {
        int posicao = buscarUsuarioPorCodigo(codigoCuidador);
        titulo("AREA DO CUIDADOR");
        printf("Ola, %s\n\n", usuarios[posicao].nome);
        printf("1 - Ver tarefas\n");
        printf("2 - Registrar execucao\n");
        printf("3 - Meu cadastro\n");
        printf("0 - Sair\n");
        opcao = lerInteiro("Escolha: ");

        switch (opcao) {
            case 1: verTarefasDoCuidador(codigoCuidador); pausar(); break;
            case 2: registrarExecucao(codigoCuidador); pausar(); break;
            case 3: meuCadastro(codigoCuidador); break;
            case 0: break;
            default: printf("Opcao invalida!\n"); pausar();
        }
    } while (opcao != 0);
}

// Deixa o usuario errar a senha so algumas vezes
int loginComTentativas(void) {
    for (int tentativa = 1; tentativa <= MAXIMO_TENTATIVAS_LOGIN; tentativa++) {
        int codigoUsuario = login();
        if (codigoUsuario != 0) return codigoUsuario;
        if (tentativa < MAXIMO_TENTATIVAS_LOGIN)
            printf("Tentativa %d de %d.\n", tentativa, MAXIMO_TENTATIVAS_LOGIN);
        pausar();
    }
    printf("Numero maximo de tentativas atingido. Voltando ao menu inicial.\n");
    pausar();
    return 0;
}

// ---------- Programa principal ----------
int main(void) {
    carregarArquivo();

    int opcao;
    do {
        titulo("MEU IDOSO BEM");
        printf("1 - Entrar (login)\n");
        printf("2 - Cadastrar Responsavel\n");
        printf("3 - Alterar dados de acesso\n");
        printf("0 - Sair\n");
        opcao = lerInteiro("Escolha: ");

        switch (opcao) {
            case 1: {
                int codigoUsuario = loginComTentativas();
                if (codigoUsuario != 0) {
                    int posicao = buscarUsuarioPorCodigo(codigoUsuario);
                    if (usuarios[posicao].tipo == TIPO_RESPONSAVEL) menuResponsavel(codigoUsuario);
                    else menuCuidador(codigoUsuario);
                }
                break;
            }
            case 2: cadastrarResponsavel(); pausar(); break;
            case 3: alterarDadosDeAcesso(); break;
            case 0: printf("Sistema encerrado.\n"); break;
            default: printf("Opcao invalida!\n"); pausar();
        }
    } while (opcao != 0);

    return 0;
}