/*
============================================================
                    PROJETO MEU IDOSO BEM
                         CONECTA VIDA

                       DESENVOLVEDORES

                 - Daniel Ribeiro Cavalcante
                 - Sabrina de Lima Sales
                 - Weslley Henrique da Silva
                 - Cauã Belém dos Santos
                 - Luis Otavio Mesquita

              Projeto academico desenvolvido em C
============================================================

 */

/*
 * Meu Idoso Bem
 *
 * Este programa foi feito em C para ajudar a organizar os cuidados com os idosos.
 * O responsavel cadastra os idosos, os cuidadores e as atividades.
 * O cuidador consulta o que precisa fazer e registra o que foi realizado.
 *
 * Os dados ficam guardados no arquivo meu_idoso_bem.txt.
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

// Aqui ficam os tipos de dados usados nos cadastros.
// Cada estrutura guarda as informacoes de uma parte do sistema.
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
    int diaSemana;
    int categoria, dias, nHorarios, prioridade, ativa;
    char detalhes[6][100];
    char horarios[24][6], inicio[11], fim[11], quantidade[40], unidade[30], obs[150];
} Tarefa;

// Os vetores guardam os cadastros enquanto o programa esta aberto.
Usuario usuarios[MAXIMO_USUARIOS];
Idoso idosos[MAXIMO_IDOSOS];
Tarefa tarefas[MAXIMO_TAREFAS];
typedef struct { int tarefa, idoso, cuidador, estado; char data[11], previsto[6], registro[20], motivo[150], resultados[4][100]; } Execucao;
#define MAX_EXEC 20000
Execucao execucoes[MAX_EXEC];
int nExec = 0;
int quantidadeUsuarios = 0;
int quantidadeIdosos = 0;
int quantidadeTarefas = 0;

// Esta matriz separa os dias da semana e os periodos do dia.
int controleSemanal[7][4];

const char *nomesDias[7] = {"Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sab"};

// Estas cores deixam as telas mais faceis de entender.
#define AZUL "\033[94m"
#define CIANO "\033[96m"
#define VERDE "\033[92m"
#define AMARELO "\033[93m"
#define VERMELHO "\033[91m"
#define CINZA "\033[90m"
#define BRANCO "\033[97m"
#define ROTULO "\033[37m"
#define RESET "\033[0m"
static int cores = 1;
static void cor(const char *c) { if (cores) fputs(c, stdout); }
static void textoColorido(const char *c, const char *texto) {
    cor(c); fputs(texto, stdout); cor(RESET);
}

// ---------- Visual ----------
void limparRestoDaLinha(void) {
    int caractere;
    do {
        caractere = getchar();
    } while (caractere != '\n' && caractere != EOF);
}

// Limpa o terminal para as informacoes antigas nao ficarem acumulando
// Apaga o que estava na tela antes de mostrar outra parte do sistema.
void limparTela(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

// Espera o usuario ler as mensagens antes de a tela ser limpa
// Espera a pessoa apertar Enter para continuar.
void pausar(void) {
    char linha[200];
    textoColorido(ROTULO,"\nPressione Enter para voltar...");
    if (fgets(linha, sizeof(linha), stdin) != NULL && strchr(linha, '\n') == NULL)
        limparRestoDaLinha();
}

// Cada titulo comeca uma tela nova
// Funcoes usadas para montar os titulos e os menus.
static void linhaVisual(void) { textoColorido(CIANO,"+----------------------------------------------------------+\n"); }
static void centroVisual(const char *texto) {
    int n=(int)strlen(texto); if(n>56)n=56;
    int esquerda=(58-n)/2;
    cor(CIANO); printf("|%*s%.*s%*s|\n",esquerda,"",n,texto,58-esquerda-n,""); cor(RESET);
}
static void secaoVisual(const char *texto) { cor(CIANO); printf("\n  -- %s --\n",texto); cor(RESET); }
static void opcaoVisual(int numero,const char *texto) { cor(numero?AZUL:CINZA); printf("  [%02d]",numero); cor(BRANCO); printf("  %s\n",texto); cor(RESET); }
static void separadorVisual(void) { textoColorido(CINZA,"------------------------------------------------------------\n"); }
static void campoVisual(const char *rotulo,const char *valor,const char *c) {
    cor(ROTULO); printf("  %-14s: ",rotulo); cor(c); printf("%s\n",valor); cor(RESET);
}
static void codigoVisual(const char *prefixo,int id) {
    separadorVisual(); cor(AZUL); printf("  %s-%03d\n",prefixo,id); cor(RESET);
}
// Mostra o nome do sistema e o titulo da tela atual.
void titulo(const char *texto) {
    limparTela();
    linhaVisual(); centroVisual("CONECTA VIDA"); centroVisual("MEU IDOSO BEM");
    linhaVisual(); centroVisual(texto); linhaVisual(); puts("");
}

// Funcoes para receber o que a pessoa digita.
int textoSoTemEspacos(const char *texto) {
    for (int indice = 0; texto[indice] != '\0'; indice++) {
        if (!isspace((unsigned char)texto[indice])) return 0;
    }
    return 1;
}

// Le um texto, nao deixa vazio, nao deixa passar do tamanho e nao aceita ';'
// (o ponto e virgula e usado para separar os campos no arquivo)
// Le textos e confere se o campo pode ficar vazio ou se passou do tamanho.
void lerTextoComRegra(const char *mensagem, char *destino, int tamanhoMaximo, int permiteVazio) {
    char linha[200];
    int textoValido = 0;

    while (textoValido == 0) {
        textoColorido(AZUL,mensagem);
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
            do { cor(VERMELHO); printf("Este campo nao pode ficar vazio!\n"); cor(RESET); } while(0);
        } else if (strchr(linha, ';') != NULL) {
            textoColorido(VERMELHO,"Nao use o caractere ';' neste campo!\n");
        } else if ((int)strlen(linha) >= tamanhoMaximo) {
            do { cor(VERMELHO); printf("Texto muito grande! Use no maximo %d caracteres.\n", tamanhoMaximo - 1); cor(RESET); } while(0);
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

        textoColorido(AZUL,mensagem);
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
            do { cor(VERMELHO); printf("Este campo nao pode ficar vazio!\n"); cor(RESET); } while(0);
        } else if (strchr(senha, ';') != NULL) {
            textoColorido(VERMELHO,"Nao use o caractere ';' neste campo!\n");
        } else if ((int)strlen(senha) >= tamanhoMaximo) {
            do { cor(VERMELHO); printf("Texto muito grande! Use no maximo %d caracteres.\n", tamanhoMaximo - 1); cor(RESET); } while(0);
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
// Le um numero digitado no menu.
int lerInteiro(const char *mensagem) {
    char linha[100];
    int numero;
    char sobra;

    while (1) {
        textoColorido(AZUL,mensagem);
        if (fgets(linha, sizeof(linha), stdin) == NULL) {
            printf("\nEntrada encerrada. Saindo do sistema.\n");
            exit(0);
        }
        if (strchr(linha, '\n') == NULL) limparRestoDaLinha();

        if (sscanf(linha, "%d %c", &numero, &sobra) == 1) return numero;
        do { cor(VERMELHO); printf("Digite apenas um numero inteiro!\n"); cor(RESET); } while(0);
    }
}

// Confere se o numero esta dentro do limite pedido.
int lerInteiroEntre(const char *mensagem, int minimo, int maximo) {
    int numero;
    while (1) {
        numero = lerInteiro(mensagem);
        if (numero >= minimo && numero <= maximo) return numero;
        do { cor(VERMELHO); printf("Valor invalido! Digite um numero entre %d e %d.\n", minimo, maximo); cor(RESET); } while(0);
    }
}

int confirmar(const char *pergunta) {
    printf("%s\n", pergunta);
    return lerInteiroEntre("1 - Sim | 0 - Nao: ", 0, 1);
}

// Aqui ficam algumas verificacoes dos dados digitados.
void paraMinusculas(char *texto) {
    for (int indice = 0; texto[indice] != '\0'; indice++)
        texto[indice] = (char)tolower((unsigned char)texto[indice]);
}

// Faz uma verificacao simples do formato do email.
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
// Confere os digitos do CPF para evitar erros de digitacao.
// Confere se o CPF tem o formato e os digitos esperados.
int cpfValido(const char *cpf) {
    if (strlen(cpf) != 11) return 0;
    for (int i = 0; i < 11; i++)
        if (!isdigit((unsigned char)cpf[i])) return 0;
    return 1;
}

// Telefone com DDD: 10 numeros (fixo) ou 11 numeros (celular, comeca com 9)
// Confere se o telefone tem a quantidade de numeros correta.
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

// Funcoes para encontrar os cadastros pelos seus codigos.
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

// Gera o proximo codigo para cada tipo de cadastro.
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

// Aqui o programa salva e carrega os dados do arquivo.
// Campo vazio vira "-" no arquivo (assim a leitura nao se perde)
const char *textoParaArquivo(const char *texto) {
    if (texto[0] == '\0') return "-";
    return texto;
}

// Guarda os cadastros e os registros no arquivo de texto.
void salvarArquivo(void) {
    // grava primeiro num arquivo temporario; so troca o original se tudo der certo
    FILE *arquivo = fopen(ARQUIVO_TEMPORARIO, "w");
    if (arquivo == NULL) {
        do { cor(VERMELHO); printf("Erro ao abrir o arquivo para salvar!\n"); cor(RESET); } while(0);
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
    for (int i=0;i<quantidadeTarefas;i++) {
        Tarefa *t=&tarefas[i];
        fprintf(arquivo,"ATIV;%d;%d;%s;%d;%d;%d;%d;%d;%s;%s;%s;%s;%s",t->codigo,t->codigoIdoso,t->descricao,t->categoria,t->dias,t->nHorarios,t->prioridade,t->ativa,t->inicio,textoParaArquivo(t->fim),textoParaArquivo(t->quantidade),textoParaArquivo(t->unidade),textoParaArquivo(t->obs));
        for(int j=0;j<t->nHorarios;j++) fprintf(arquivo,";%s",t->horarios[j]);
        for(int j=0;j<6;j++) fprintf(arquivo,";%s",textoParaArquivo(t->detalhes[j]));
        fprintf(arquivo,"\n");
    }
    for(int i=0;i<nExec;i++) { Execucao *e=&execucoes[i]; fprintf(arquivo,"EXEC;%d;%d;%d;%d;%s;%s;%s;%s",e->tarefa,e->idoso,e->cuidador,e->estado,e->data,e->previsto,e->registro,textoParaArquivo(e->motivo)); for(int j=0;j<4;j++) fprintf(arquivo,";%s",textoParaArquivo(e->resultados[j])); fputc('\n',arquivo); }

    fclose(arquivo);

    remove(ARQUIVO);
    if (rename(ARQUIVO_TEMPORARIO, ARQUIVO) != 0)
        do { cor(VERMELHO); printf("Erro ao atualizar o arquivo de dados!\n"); cor(RESET); } while(0);
}

// Quando o programa abre, carrega os dados que ja estavam salvos.
void carregarArquivo(void) {
    FILE *arquivo = fopen(ARQUIVO, "r");
    if (arquivo == NULL) return; // primeira vez: o arquivo ainda nao existe

    char linha[2048];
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
        } else if (strncmp(linha,"ATIV;",5)==0 && quantidadeTarefas<MAXIMO_TAREFAS) {
            Tarefa t={0}; int off=0;
            if(sscanf(linha,"ATIV;%d;%d;%49[^;];%d;%d;%d;%d;%d;%10[^;];%10[^;];%39[^;];%29[^;];%149[^;]%n",&t.codigo,&t.codigoIdoso,t.descricao,&t.categoria,&t.dias,&t.nHorarios,&t.prioridade,&t.ativa,t.inicio,t.fim,t.quantidade,t.unidade,t.obs,&off)==13 && t.nHorarios>=1 && t.nHorarios<=24) {
                char *p=linha+off; int j; for(j=0;j<t.nHorarios;j++){ if(*p!=';' || strlen(p)<6) break; memcpy(t.horarios[j],p+1,5); t.horarios[j][5]=0; if(!horarioValido(t.horarios[j])) break; p+=6; }
                if(j==t.nHorarios){ for(int k=0;k<6 && *p==';';k++){p++; size_t z=strcspn(p,";\r\n"); if(z>=100)break; if(!(z==1 && *p=='-')){memcpy(t.detalhes[k],p,z);t.detalhes[k][z]=0;}p+=z;} if(!strcmp(t.fim,"-"))t.fim[0]=0; if(!strcmp(t.quantidade,"-"))t.quantidade[0]=0; if(!strcmp(t.unidade,"-"))t.unidade[0]=0; if(!strcmp(t.obs,"-"))t.obs[0]=0; tarefas[quantidadeTarefas++]=t; }
            }
        } else if(strncmp(linha,"EXEC;",5)==0 && nExec<MAX_EXEC){
            Execucao e={0}; int off=0; if(sscanf(linha,"EXEC;%d;%d;%d;%d;%10[^;];%5[^;];%19[^;];%149[^;\r\n]%n",&e.tarefa,&e.idoso,&e.cuidador,&e.estado,e.data,e.previsto,e.registro,e.motivo,&off)==8){ char *p=linha+off; for(int k=0;k<4 && *p==';';k++){p++;size_t z=strcspn(p,";\r\n");if(z>=100)break;if(!(z==1 && *p=='-')){memcpy(e.resultados[k],p,z);e.resultados[k][z]=0;}p+=z;} execucoes[nExec++]=e;}
        } else if (strncmp(linha, "TAREFA;", 7) == 0 && quantidadeTarefas < MAXIMO_TAREFAS) {
            Tarefa *tarefa = &tarefas[quantidadeTarefas];
            if (sscanf(linha, "TAREFA;%d;%d;%49[^;];%9[^;];%d;%d;%d",
                       &tarefa->codigo, &tarefa->codigoIdoso, tarefa->descricao,
                       tarefa->horario, &tarefa->periodicidade, &tarefa->feita,
                       &tarefa->diaSemana) == 7)
            { tarefa->categoria=12; tarefa->dias=127; tarefa->ativa=1; tarefa->prioridade=2; strcpy(tarefa->inicio,"1900-01-01");
              int h=atoi(tarefa->horario), m=atoi(tarefa->horario+3), passo=tarefa->periodicidade==6?6:12; tarefa->nHorarios=24/passo;
              for(int j=0;j<tarefa->nHorarios;j++) sprintf(tarefa->horarios[j],"%02d:%02d",(h+j*passo)%24,m);
              quantidadeTarefas++; }
        }
    }
    fclose(arquivo);
}

// Algumas informacoes precisam de validacao antes de serem salvas.
void lerEmail(char *destino, int codigoIgnorado) {
    char email[50];
    int emailAceito = 0;

    while (emailAceito == 0) {
        lerTexto("Email: ", email, sizeof(email));
        paraMinusculas(email);
        if (!emailValido(email)) {
            do { cor(VERMELHO); printf("Email invalido! Exemplo: nome@dominio.com\n"); cor(RESET); } while(0);
        } else if (emailExiste(email, codigoIgnorado)) {
            do { cor(VERMELHO); printf("Esse email ja esta cadastrado!\n"); cor(RESET); } while(0);
        } else {
            char confirmacao[50];
            lerTexto("Digite o email novamente para confirmar: ", confirmacao, sizeof(confirmacao));
            paraMinusculas(confirmacao);
            if (strcmp(email, confirmacao) == 0) emailAceito = 1;
            else do { cor(VERMELHO); printf("Os emails nao sao iguais! Digite de novo.\n"); cor(RESET); } while(0);
        }
    }
    strcpy(destino, email);
}

int lerCpfUsuario(char *destino, int codigoIgnorado) {
    char textoDigitado[20];
    char cpf[20];
    int cpfAceito = 0;

    while (cpfAceito == 0) {
        lerTexto("CPF (11 numeros, 0 para cancelar): ", textoDigitado, sizeof(textoDigitado));
        if (strcmp(textoDigitado, "0") == 0) return 0;
        apenasDigitos(textoDigitado, cpf);
        if (!cpfValido(cpf)) {
            do { cor(VERMELHO); printf("CPF invalido! Digite exatamente 11 numeros.\n"); cor(RESET); } while(0);
        } else if (cpfExisteEmUsuarios(cpf, codigoIgnorado)) {
            do { cor(VERMELHO); printf("Esse CPF ja esta cadastrado!\n"); cor(RESET); } while(0);
        } else {
            cpfAceito = 1;
        }
    }
    strcpy(destino, cpf);
    return 1;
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
            do { cor(VERMELHO); printf("CPF invalido! Digite 11 numeros ou deixe em branco.\n"); cor(RESET); } while(0);
        } else if (cpfExisteEmIdosos(cpf, codigoIgnorado)) {
            do { cor(VERMELHO); printf("Esse CPF ja esta cadastrado em outro idoso!\n"); cor(RESET); } while(0);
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
        else do { cor(VERMELHO); printf("Telefone invalido! Use DDD + numero (10 ou 11 digitos).\n"); cor(RESET); } while(0);
    }
    strcpy(destino, telefone);
}

void lerSenha(const char *mensagem, char *destino) {
    char senha[30];
    int senhaAceita = 0;

    while (senhaAceita == 0) {
        lerTextoSenha(mensagem, senha, sizeof(senha));
        if (strlen(senha) < 4) do { cor(VERMELHO); printf("A senha precisa ter pelo menos 4 caracteres!\n"); cor(RESET); } while(0);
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
        else do { cor(VERMELHO); printf("Horario invalido! Use HH:MM, de 00:00 ate 23:59.\n"); cor(RESET); } while(0);
    }
    strcpy(destino, horario);
}

int lerPeriodicidade(void) {
    printf("Periodicidade da tarefa:\n");
    opcaoVisual(1, "6x6  (a cada 6 horas)");
    opcaoVisual(2, "12x12 (a cada 12 horas)");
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

// Funcoes para remover cadastros quando isso for necessario.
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

// Funcoes que mostram os dados cadastrados na tela.
// Mostra as tarefas de um idoso e retorna quantas foram mostradas
const char *categorias[]={"Medicamento","Alimentacao","Hidratacao","Higiene","Atividade fisica","Pressao arterial","Glicemia","Consulta","Fisioterapia","Lazer","Descanso","Outros"};
typedef struct {const char *nome,*quant,*unidade; const char *campos[6],*resultados[4];} Modelo;
static const Modelo modelos[12]={
{"Nome do medicamento","Quantidade prescrita","Unidade prescrita",{"Dosagem prescrita","Via de administracao","Orientacoes da prescricao"},{"Quantidade administrada e unidade"}},
{"Tipo de refeicao","Porcao prevista","Unidade da porcao",{"Alimentos recomendados","Restricoes alimentares","Necessidade de auxilio"},{"Quantidade consumida","Aceitacao da refeicao"}},
{"Tipo de liquido","Quantidade em ml","@ml",{"Meta diaria orientada (ml)","Necessidade de auxilio"},{"!Quantidade ingerida (ml)"}},
{"Tipo de higiene","","",{"Necessidade de auxilio","Produtos necessarios","Orientacoes especiais"},{"Procedimento realizado"}},
{"Tipo de exercicio","Duracao em minutos","@min",{"Intensidade orientada","Necessidade de acompanhante","Limitacoes fisicas"},{"Tempo realizado (min)"}},
{"Medicao de pressao arterial","","",{"Posicao para medicao","Orientacoes do profissional"},{"!Pressao sistolica (mmHg)","!Pressao diastolica (mmHg)","!Batimentos cardiacos (bpm)"}},
{"Medicao de glicemia","","",{"Tipo de medicao (jejum, antes ou apos refeicao)","Orientacoes medicas"},{"!Glicemia (mg/dL)"}},
{"Especialidade medica","","",{"Nome do medico","Local da consulta","Necessidade de acompanhante","Documentos necessarios"},{"Comparecimento e orientacoes recebidas"}},
{"Tipo de sessao","Duracao em minutos","@min",{"Repeticoes prescritas","Profissional responsavel","Orientacoes especificas"},{"Exercicios realizados","Duracao efetiva (min)"}},
{"Tipo de lazer","Duracao em minutos","@min",{"Local","Necessidade de acompanhante"},{"Participacao do idoso","Duracao efetiva (min)"}},
{"Tipo de descanso","Duracao prevista em minutos","@min",{"Orientacoes especiais"},{"Tempo efetivo de descanso (min)"}},
{"Nome da atividade","Quantidade (opcional)","Unidade (opcional)",{"Descricao complementar","Orientacoes personalizadas"},{"Resultado da atividade"}}
};
static const Modelo *modelo(int c){return &modelos[c>=1 && c<=12?c-1:11];}
void mostrarDetalhes(Tarefa *t){const Modelo *m=modelo(t->categoria);for(int i=0;i<6 && m->campos[i];i++)if(t->detalhes[i][0])campoVisual(m->campos[i],t->detalhes[i],BRANCO);}
// Os campos seguem a mesma ordem do arquivo TXT antigo.
static void escolhaTexto(const char *msg,char *dest,int tam,const char *opcoes){
    char copia[512]; snprintf(copia,sizeof copia,"%s",opcoes);
    const char *itens[20]; int n=0; char *p=strtok(copia,"|");
    while(p && n<20){itens[n++]=p;p=strtok(NULL,"|");}
    puts(msg);for(int i=0;i<n;i++)opcaoVisual(i+1,itens[i]);opcaoVisual(n+1,"Outro (digitar)");
    int k=lerInteiroEntre("Escolha: ",1,n+1);
    if(k==n+1)lerTexto("Informe: ",dest,tam);else snprintf(dest,tam,"%s",itens[k-1]);
}
static void numeroTexto(const char *msg,char *dest,int tam,int min,int max){
    snprintf(dest,tam,"%d",lerInteiroEntre(msg,min,max));
}
static void simNaoTexto(const char *msg,char *dest,int tam){snprintf(dest,tam,"%s",confirmar(msg)?"Sim":"Nao");}
// Mostra as perguntas que mudam conforme o tipo de atividade.
void preencherModelo(Tarefa *t){
    const Modelo *m=modelo(t->categoria);char msg[150];int c=t->categoria;
    memset(t->detalhes,0,sizeof(t->detalhes));t->quantidade[0]=t->unidade[0]=0;
    const char *tipos[]={NULL,"Cafe da manha|Almoco|Lanche|Jantar|Ceia","Agua|Suco|Cha|Leite","Banho|Higiene bucal|Troca de fralda|Higiene intima|Troca de roupa","Caminhada|Alongamento|Exercicio orientado",NULL,NULL,"Clinica geral|Geriatria|Cardiologia|Neurologia","Sessao presencial|Exercicios orientados","Leitura|Musica|Passeio|Jogos|Televisao","Sono noturno|Cochilo|Repouso",NULL};
    if(c==6||c==7)strcpy(t->descricao,m->nome);
    else if(tipos[c-1])escolhaTexto(m->nome,t->descricao,sizeof t->descricao,tipos[c-1]);
    else {snprintf(msg,sizeof msg,"%s: ",m->nome);lerTexto(msg,t->descricao,sizeof t->descricao);}
    if(c==1){
        for(;;){char *end;lerTexto("Quantidade prescrita (numero): ",t->quantidade,sizeof t->quantidade);for(char *p=t->quantidade;*p;p++)if(*p==',')*p='.';double v=strtod(t->quantidade,&end);if(!*end && v>0 && v<=999999)break;puts("Informe uma quantidade numerica positiva.");}
        escolhaTexto("Unidade prescrita",t->unidade,sizeof t->unidade,"comprimido|capsula|ml|gotas|dose|mg|unidade");
    }else if(c==3||c==5||c==9||c==10||c==11){
        snprintf(msg,sizeof msg,"%s: ",m->quant);numeroTexto(msg,t->quantidade,sizeof t->quantidade,1,c==3?9999:1440);strcpy(t->unidade,m->unidade+1);
    }else if(c==2){lerTextoOpcional("Porcao prevista (Enter se nao definida): ",t->quantidade,sizeof t->quantidade);if(t->quantidade[0])escolhaTexto("Unidade da porcao",t->unidade,sizeof t->unidade,"porcao|g|ml|unidade");}
    else if(c==12){lerTextoOpcional("Quantidade (Enter se nao aplicavel): ",t->quantidade,sizeof t->quantidade);if(t->quantidade[0])lerTexto("Unidade: ",t->unidade,sizeof t->unidade);}
    for(int i=0;i<6 && m->campos[i];i++){
        char *d=t->detalhes[i];int tam=sizeof t->detalhes[i];const char *campo=m->campos[i];
        if(strstr(campo,"Necessidade de"))simNaoTexto(campo,d,tam);
        else if(c==1&&i==1)escolhaTexto(campo,d,tam,"Oral|Topica|Inalatoria|Sublingual|Outra via prescrita");
        else if(c==6&&i==0)escolhaTexto(campo,d,tam,"Sentado|Deitado|Em pe (conforme orientacao)");
        else if(c==7&&i==0)escolhaTexto(campo,d,tam,"Jejum|Antes da refeicao|Apos a refeicao|Horario orientado");
        else if(c==5&&i==0)escolhaTexto(campo,d,tam,"Leve|Moderada|Conforme orientacao profissional|Nao informada");
        else {snprintf(msg,sizeof msg,"%s (Enter se nao informado): ",campo);lerTextoOpcional(msg,d,tam);}
    }
}
// Pede ao cuidador o resultado da atividade, conforme a categoria.
void preencherResultado(Tarefa *t,Execucao *e){
    const Modelo *m=modelo(t->categoria);char msg[150];
    for(int i=0;i<4 && m->resultados[i];i++){
        const char *r=m->resultados[i];snprintf(msg,sizeof msg,"%s: ",r+(*r=='!'));
        if(*r=='!')numeroTexto(msg,e->resultados[i],100,1,9999);
        else if(strstr(r,"(min)"))numeroTexto(msg,e->resultados[i],100,1,1440);
        else if(t->categoria==2&&i==1)escolhaTexto(r,e->resultados[i],100,"Total|Parcial|Nao aceitou");
        else if(t->categoria==10&&i==0)escolhaTexto(r,e->resultados[i],100,"Participou|Participou parcialmente");
        else lerTexto(msg,e->resultados[i],100);
    }
}

void hoje(char *d){ time_t n=time(NULL); strftime(d,11,"%Y-%m-%d",localtime(&n)); }
int dataValida(const char *d){ int a,m,b; char x; if(strlen(d)!=10 || d[4]!='-' || d[7]!='-' || sscanf(d,"%d-%d-%d%c",&a,&m,&b,&x)!=3 || a<1900 || a>9999 || m<1 || m>12) return 0; int dias[]={31,28,31,30,31,30,31,31,30,31,30,31}; return b>=1 && b<=dias[m-1]+(m==2 && a%4==0 && (a%100!=0 || a%400==0)); }
int converterData(const char *entrada, char *d){
    char dig[9]; int n=0; size_t len=strlen(entrada);
    if(len==10 && entrada[4]=='-' && entrada[7]=='-'){
        for(int i=0;i<10;i++) if(i!=4 && i!=7 && !isdigit((unsigned char)entrada[i])) return 0;
        if(!dataValida(entrada))return 0;
        strcpy(d,entrada); return 1;
    }
    if(len!=8 && !(len==10 && entrada[2]=='/' && entrada[5]=='/'))return 0;
    for(size_t i=0;i<len;i++){if(len==10 && (i==2 || i==5))continue; if(!isdigit((unsigned char)entrada[i]))return 0;dig[n++]=entrada[i];}
    dig[n]=0; snprintf(d,11,"%.4s-%.2s-%.2s",dig+4,dig+2,dig);return dataValida(d);
}
void lerData(const char *msg,char *d){char entrada[32];for(;;){lerTextoOpcional(msg,entrada,sizeof(entrada));if(!entrada[0]){hoje(d);return;}if(converterData(entrada,d))return;do { cor(VERMELHO); puts("Data invalida! Use DD/MM/AAAA ou DDMMAAAA."); cor(RESET); } while(0);}}
const char *dataBR(const char *d,char *buf){if(!d[0])return "Continuo";snprintf(buf,11,"%.2s/%.2s/%.4s",d+8,d+5,d);return buf;}

int diaData(const char *d){ int a,m,b; sscanf(d,"%d-%d-%d",&a,&m,&b); int v[]={0,3,2,5,0,3,5,1,4,6,2,4}; a-=m<3; return (a+a/4-a/100+a/400+v[m-1]+b)%7; }
// Verifica se a tarefa esta ativa e se deve acontecer naquela data.
int programada(Tarefa *t,const char *d){return t->ativa && strcmp(d,t->inicio)>=0 && (!t->fim[0] || strcmp(d,t->fim)<=0) && (t->dias & (1<<diaData(d)));}
int estadoExec(int id,const char *d,const char *h){for(int i=0;i<nExec;i++)if(execucoes[i].tarefa==id && !strcmp(execucoes[i].data,d) && !strcmp(execucoes[i].previsto,h))return execucoes[i].estado; return 0;}
const char *estadoTexto(int e){return e==1?"Realizada":e==2?"Recusada":e==3?"Nao realizada":"Pendente";}
typedef struct {int tarefa, horario, idoso;} OpcaoExec;
int compararOpcoes(const void *a,const void *b){const OpcaoExec *x=a,*y=b;int r=strcmp(tarefas[x->tarefa].horarios[x->horario],tarefas[y->tarefa].horarios[y->horario]);if(r)return r;if(x->tarefa!=y->tarefa)return x->tarefa-y->tarefa;return x->horario-y->horario;}
int montarOpcoes(OpcaoExec *op,int id,int cuidador,const char *d,int pend){int n=0;for(int i=0;i<quantidadeTarefas;i++){Tarefa *t=&tarefas[i];int p=buscarIdosoPorCodigo(t->codigoIdoso);if(p<0 || (id && t->codigoIdoso!=id) || (cuidador && idosos[p].codigoCuidador!=cuidador) || !programada(t,d))continue;for(int j=0;j<t->nHorarios;j++){if(pend && estadoExec(t->codigo,d,t->horarios[j]))continue;op[n++]=(OpcaoExec){i,j,p};}}qsort(op,n,sizeof(*op),compararOpcoes);return n;}
// Mostra as tarefas em uma lista menor, para nao ocupar a tela inteira.
// Os detalhes completos aparecem somente quando o usuario escolhe uma tarefa.
void mostrarOpcoes(OpcaoExec *op,int n,const char *d){
    char agora[6],atual[11];
    time_t tm=time(NULL);
    strftime(agora,6,"%H:%M",localtime(&tm));
    hoje(atual);

    if(n==0){
        cor(AMARELO); puts("Nenhuma atividade encontrada para esta data."); cor(RESET);
        return;
    }

    printf("  Atividades encontradas: %d\n\n",n);
    cor(CINZA);
    printf(" OP | HORA  | IDOSO      | ATIVIDADE          | QTD      | STATUS\n");
    printf("----+-------+------------+--------------------+----------+------------\n");
    cor(RESET);

    for(int k=0;k<n;k++){
        Tarefa *t=&tarefas[op[k].tarefa];
        const char *h=t->horarios[op[k].horario];
        int e=estadoExec(t->codigo,d,h);
        int atraso=!e && (strcmp(d,atual)<0 || (!strcmp(d,atual)&&strcmp(h,agora)<0));
        char quantidade[80];
        char status[16];

        if(t->quantidade[0]) snprintf(quantidade,sizeof quantidade,"%s%s%s",t->quantidade,t->unidade[0]?" ":"",t->unidade);
        else strcpy(quantidade,"-");

        if(atraso) strcpy(status,"ATRASADA");
        else if(e==1) strcpy(status,"REALIZADA");
        else if(e==2) strcpy(status,"RECUSADA");
        else if(e==3) strcpy(status,"NAO FEITA");
        else strcpy(status,"PENDENTE");

        cor(AZUL); printf("[%02d]",k+1); cor(RESET);
        printf(" | %-5.5s | %-10.10s | %-18.18s | %-8.8s | ",h,idosos[op[k].idoso].nome,t->descricao,quantidade);
        if(!strcmp(status,"REALIZADA")) cor(VERDE);
        else if(!strcmp(status,"ATRASADA") || !strcmp(status,"NAO FEITA")) cor(VERMELHO);
        else if(!strcmp(status,"RECUSADA")) cor(AMARELO);
        else cor(AMARELO);
        printf("%s\n",status);
        cor(RESET);
    }
    cor(CINZA); printf("----+-------+------------+--------------------+----------+------------\n"); cor(RESET);
    puts("");
}

int listarDia(int id,const char *d,int pend){
    OpcaoExec op[MAXIMO_TAREFAS*24];
    int n=montarOpcoes(op,id,0,d,pend);
    mostrarOpcoes(op,n,d);
    return n;
}

// Mostra as tarefas de um idoso escolhido.
int listarTarefasDoIdoso(int id,int pend){
 char d[11]; hoje(d); if(pend)return listarDia(id,d,1);
 int n=0; separadorVisual();
 printf("%4s | %-24s | %-17s | %s\n","ID","ATIVIDADE","CATEGORIA","STATUS");
 separadorVisual();
 for(int i=0;i<quantidadeTarefas;i++){Tarefa *t=&tarefas[i];if(t->codigoIdoso!=id)continue;
 cor(AZUL); printf("%04d",t->codigo); cor(RESET); printf(" | %-24.24s | %-17.17s | ",t->descricao,categorias[t->categoria>=1&&t->categoria<=12?t->categoria-1:11]); textoColorido(t->ativa?VERDE:CINZA,t->ativa?"Ativa":"Inativa"); puts("");n++;}
 separadorVisual();return n;
}

int listarIdososDoResponsavel(int codigoResponsavel) {
    int quantidadeMostrada = 0;
    for (int indice = 0; indice < quantidadeIdosos; indice++) {
        if (idosos[indice].codigoResponsavel != codigoResponsavel) continue;

        codigoVisual("IDO",idosos[indice].codigo);
        campoVisual("Nome",idosos[indice].nome,BRANCO);
        char idade[32]; snprintf(idade,sizeof idade,"%d anos",idosos[indice].idade);
        campoVisual("Idade",idade,BRANCO);
        int posicaoCuidador = buscarUsuarioPorCodigo(idosos[indice].codigoCuidador);
        campoVisual("Cuidador",posicaoCuidador<0?"Sem cuidador":usuarios[posicaoCuidador].nome,posicaoCuidador<0?AMARELO:BRANCO);
        campoVisual("Situacao",posicaoCuidador<0?"Sem vinculo":"Vinculado",posicaoCuidador<0?AMARELO:VERDE);
        quantidadeMostrada++;
    }
    return quantidadeMostrada;
}

/* Primeiro escolhemos o idoso.
   Se a pessoa voltar, a funcao retorna zero. */
static int selecionarIdosoParaTarefas(int codigoResponsavel) {
    titulo("SELECIONAR IDOSO");
    if (listarIdososDoResponsavel(codigoResponsavel) == 0) {
        cor(AMARELO);
        puts("Nenhum idoso cadastrado.");
        cor(RESET);
        pausar();
        return 0;
    }

    int codigo = lerInteiro("Codigo do idoso (0 para voltar): ");
    if (codigo == 0) return 0;

    if (buscarIdosoDoResponsavel(codigo, codigoResponsavel) < 0) {
        cor(VERMELHO);
        puts("Idoso nao encontrado. Selecione um codigo da lista.");
        cor(RESET);
        pausar();
        return 0;
    }
    return codigo;
}

int listarCuidadoresDoResponsavel(int codigoResponsavel) {
    int quantidadeMostrada = 0;
    for (int indice = 0; indice < quantidadeUsuarios; indice++) {
        if (usuarios[indice].tipo != TIPO_CUIDADOR) continue;
        if (usuarios[indice].codigoResponsavel != codigoResponsavel) continue;

        char telefoneTexto[20];
        formatarTelefone(usuarios[indice].telefone, telefoneTexto);
        codigoVisual("CUI",usuarios[indice].codigo);
        campoVisual("Nome",usuarios[indice].nome,BRANCO);
        campoVisual("E-mail",usuarios[indice].email,BRANCO);
        campoVisual("Telefone",telefoneTexto,BRANCO);
        cor(ROTULO); printf("  %-14s: ","Cuida de"); cor(BRANCO);
        int cuidaDeAlguem = 0;
        for (int posicaoIdoso = 0; posicaoIdoso < quantidadeIdosos; posicaoIdoso++) {
            if (idosos[posicaoIdoso].codigoCuidador == usuarios[indice].codigo) {
                if (cuidaDeAlguem) printf(", ");
                printf("%s", idosos[posicaoIdoso].nome);
                cuidaDeAlguem = 1;
            }
        }
        if (!cuidaDeAlguem) textoColorido(AMARELO,"Sem vinculo");
        cor(RESET); printf("\n");
        quantidadeMostrada++;
    }
    return quantidadeMostrada;
}

// Mostra as tarefas de todos os idosos do responsavel e retorna o total
int listarTodasTarefasDoResponsavel(int codigoResponsavel) {
    int total = 0;
    for (int indice = 0; indice < quantidadeIdosos; indice++) {
        if (idosos[indice].codigoResponsavel != codigoResponsavel) continue;

        campoVisual("Idoso",idosos[indice].nome,BRANCO);
        int quantidadeDoIdoso = listarTarefasDoIdoso(idosos[indice].codigo, 0);
        if (quantidadeDoIdoso == 0) do { cor(AMARELO); printf("  Nenhuma tarefa cadastrada.\n"); cor(RESET); } while(0);
        total += quantidadeDoIdoso;
    }
    return total;
}

// Parte de login e dos dados de quem usa o sistema.
int login(void) {
    char identificacao[50];
    char cpfDigitado[50];
    char senha[30];

    titulo("LOGIN");
    lerTexto("Email ou CPF: ", identificacao, sizeof(identificacao));
    titulo("LOGIN - SENHA");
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
    textoColorido(VERMELHO,"Email/CPF ou senha incorretos!\n");
    printf("Dica: voce pode entrar com o CPF no lugar do email.\n");
    printf("Para alterar email, senha ou telefone use a opcao 3 do menu inicial.\n");
    return 0;
}

void cadastrarResponsavel(void) {
    if (quantidadeUsuarios >= MAXIMO_USUARIOS) {
        do { cor(AMARELO); printf("Limite de usuarios atingido!\n"); cor(RESET); } while(0);
        return;
    }
    Usuario novoUsuario;
    titulo("CADASTRO DE RESPONSAVEL");
    if (!lerCpfUsuario(novoUsuario.cpf, 0)) { do { cor(AMARELO); printf("Operacao cancelada!\n"); cor(RESET); } while(0); return; }
    lerTexto("Nome: ", novoUsuario.nome, sizeof(novoUsuario.nome));
    titulo("CADASTRO - CONTATO E ACESSO");
    printf("Nome: %s\n", novoUsuario.nome);
    lerEmail(novoUsuario.email, 0);
    lerTelefone(novoUsuario.telefone, 1);
    lerSenha("Senha (minimo 4 caracteres): ", novoUsuario.senha);

    novoUsuario.codigo = proximoCodigoUsuario();
    novoUsuario.tipo = TIPO_RESPONSAVEL;
    novoUsuario.codigoResponsavel = 0;
    usuarios[quantidadeUsuarios] = novoUsuario;
    quantidadeUsuarios++;
    salvarArquivo();
    do { cor(VERDE); printf("Responsavel cadastrado! Ja pode fazer login.\n"); cor(RESET); } while(0);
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
        do { cor(AMARELO); printf("Nenhum cadastro encontrado com esse CPF!\n"); cor(RESET); } while(0);
        pausar();
        return;
    }

    mascararEmail(usuarios[posicao].email, emailMascarado);
    printf("Cadastro encontrado! Email: %s\n\n", emailMascarado);
    printf("Como deseja confirmar que e voce?\n");
    opcaoVisual(1, "Com a minha senha");
    opcaoVisual(2, "Esqueci a senha (ultimos 4 digitos do telefone cadastrado)");
    opcaoVisual(0, "Voltar");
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
            do { cor(AMARELO); printf("Dado incorreto! Tentativa %d de %d.\n", tentativa, MAXIMO_TENTATIVAS_LOGIN); cor(RESET); } while(0);
    }
    if (identidadeConfirmada == 0) {
        do { cor(AMARELO); printf("Dado incorreto! Numero maximo de tentativas atingido.\n"); cor(RESET); } while(0);
        pausar();
        return;
    }

    int opcao;
    do {
        titulo("ALTERAR DADOS DE ACESSO");
        printf("  Bem-vindo(a), %s!\n", usuarios[posicao].nome);
        printf("Email   : %s\n", usuarios[posicao].email);
        printf("Telefone: ");
        char telefoneTexto[20];
        formatarTelefone(usuarios[posicao].telefone, telefoneTexto);
        printf("%s\n\n", telefoneTexto);
        opcaoVisual(1, "Alterar email");
        opcaoVisual(2, "Alterar senha");
        opcaoVisual(3, "Alterar telefone");
        opcaoVisual(0, "Voltar");
        puts(""); linhaVisual();
        opcao = lerInteiro("Selecione uma opcao: ");

        switch (opcao) {
            case 1:
                lerEmail(usuarios[posicao].email, usuarios[posicao].codigo);
                salvarArquivo();
                do { cor(VERDE); printf("Email alterado com sucesso!\n"); cor(RESET); } while(0);
                break;
            case 2: {
                char novaSenha[30];
                char confirmacaoSenha[30];
                lerSenha("Nova senha (minimo 4 caracteres): ", novaSenha);
                lerTextoSenha("Repita a nova senha: ", confirmacaoSenha, sizeof(confirmacaoSenha));
                if (strcmp(novaSenha, confirmacaoSenha) != 0) {
                    do { cor(VERMELHO); printf("As senhas nao sao iguais! Senha nao alterada.\n"); cor(RESET); } while(0);
                } else {
                    strcpy(usuarios[posicao].senha, novaSenha);
                    salvarArquivo();
                    do { cor(VERDE); printf("Senha alterada com sucesso!\n"); cor(RESET); } while(0);
                }
                break;
            }
            case 3:
                lerTelefone(usuarios[posicao].telefone, 1);
                salvarArquivo();
                do { cor(VERDE); printf("Telefone alterado com sucesso!\n"); cor(RESET); } while(0);
                break;
            case 0: break;
            default: do { cor(VERMELHO); printf("Opcao invalida!\n"); cor(RESET); } while(0);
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
        opcaoVisual(1, "Alterar nome");
        opcaoVisual(2, "Alterar email");
        opcaoVisual(3, "Alterar senha");
        opcaoVisual(4, "Alterar CPF");
        opcaoVisual(5, "Alterar telefone");
        opcaoVisual(0, "Voltar");
        puts(""); linhaVisual();
        opcao = lerInteiro("Selecione uma opcao: ");

        if (opcao >= 1 && opcao <= 5) { titulo("ALTERAR MEU CADASTRO"); printf("Usuario: %s\n\n", usuarios[posicao].nome); }
        switch (opcao) {
            case 1:
                lerTexto("Novo nome: ", usuarios[posicao].nome, sizeof(usuarios[posicao].nome));
                salvarArquivo();
                do { cor(VERDE); printf("Nome alterado!\n"); cor(RESET); } while(0);
                break;
            case 2:
                lerEmail(usuarios[posicao].email, usuarios[posicao].codigo);
                salvarArquivo();
                do { cor(VERDE); printf("Email alterado!\n"); cor(RESET); } while(0);
                break;
            case 3: {
                char senhaAtual[30];
                lerTextoSenha("Senha atual: ", senhaAtual, sizeof(senhaAtual));
                if (strcmp(senhaAtual, usuarios[posicao].senha) != 0) {
                    printf("Senha atual incorreta!\n");
                } else {
                    lerSenha("Nova senha (minimo 4 caracteres): ", usuarios[posicao].senha);
                    salvarArquivo();
                    do { cor(VERDE); printf("Senha alterada!\n"); cor(RESET); } while(0);
                }
                break;
            }
            case 4:
                if (!lerCpfUsuario(usuarios[posicao].cpf, usuarios[posicao].codigo)) { do { cor(AMARELO); printf("Operacao cancelada!\n"); cor(RESET); } while(0); break; }
                salvarArquivo();
                do { cor(VERDE); printf("CPF alterado!\n"); cor(RESET); } while(0);
                break;
            case 5:
                lerTelefone(usuarios[posicao].telefone, 1);
                salvarArquivo();
                do { cor(VERDE); printf("Telefone alterado!\n"); cor(RESET); } while(0);
                break;
            case 0: break;
            default: do { cor(VERMELHO); printf("Opcao invalida!\n"); cor(RESET); } while(0);
        }
        if (opcao != 0) pausar();
    } while (opcao != 0);
}

// Opcoes que o responsavel usa para cuidar dos cadastros de idosos.
// Cadastra um novo idoso para o responsavel que entrou no sistema.
void cadastrarIdoso(int codigoResponsavel) {
    if (quantidadeIdosos >= MAXIMO_IDOSOS) {
        do { cor(AMARELO); printf("Limite de idosos atingido!\n"); cor(RESET); } while(0);
        return;
    }
    Idoso novoIdoso;
    titulo("CADASTRAR IDOSO");
    lerTexto("Nome do idoso: ", novoIdoso.nome, sizeof(novoIdoso.nome));
    novoIdoso.idade = lerInteiroEntre("Idade (60 a 120): ", 60, 120);
    titulo("CADASTRO DE IDOSO - DOCUMENTO E CONTATO");
    printf("Idoso: %s\n",novoIdoso.nome);
    lerCpfIdoso(novoIdoso.cpf, 0);
    lerTelefone(novoIdoso.telefone, 0);

    novoIdoso.codigo = proximoCodigoIdoso();
    novoIdoso.codigoResponsavel = codigoResponsavel;
    novoIdoso.codigoCuidador = 0;
    idosos[quantidadeIdosos] = novoIdoso;
    quantidadeIdosos++;
    salvarArquivo();
    do { cor(VERDE); printf("Idoso cadastrado!\n"); cor(RESET); } while(0);
}

void alterarIdoso(int r){
 titulo("ALTERAR IDOSO - SELECAO");if(!listarIdososDoResponsavel(r)){do { cor(AMARELO); puts("Nenhum idoso cadastrado."); cor(RESET); } while(0);return;}
 int id=lerInteiro("Numero do IDO (0 cancela): ");if(!id)return;int p=buscarIdosoDoResponsavel(id,r);if(p<0){do { cor(VERMELHO); puts("Idoso nao encontrado."); cor(RESET); } while(0);return;}
 for(;;){Idoso t=idosos[p];titulo("ALTERAR IDOSO");printf("Nome: %s\nIdade: %d anos\nCPF: %s\nTelefone: %s\n\n",t.nome,t.idade,t.cpf,t.telefone);
 puts("1 - Nome\n2 - Idade\n3 - CPF\n4 - Telefone\n0 - Voltar");int op=lerInteiroEntre("Escolha: ",0,4);if(!op)return;
 const char *campos[]={"","NOME","IDADE","CPF","TELEFONE"};titulo(campos[op]);printf("Idoso: %s\n\n",t.nome);
 if(op==1)lerTexto("Novo nome: ",t.nome,sizeof t.nome);
 if(op==2)t.idade=lerInteiroEntre("Nova idade (60 a 120): ",60,120);
 if(op==3)lerCpfIdoso(t.cpf,t.codigo);
 if(op==4)lerTelefone(t.telefone,0);
 if(confirmar("Salvar alteracao?")){idosos[p]=t;salvarArquivo();titulo("ALTERACAO CONCLUIDA");do { cor(VERDE); puts("Idoso atualizado!"); cor(RESET); } while(0);}else do { cor(AMARELO); puts("Alteracao cancelada."); cor(RESET); } while(0);pausar();}
}

void excluirIdoso(int codigoResponsavel) {
    titulo("EXCLUIR IDOSO");
    if (listarIdososDoResponsavel(codigoResponsavel) == 0) {
        do { cor(AMARELO); printf("Nenhum idoso cadastrado.\n"); cor(RESET); } while(0);
        return;
    }
    int codigoIdoso = lerInteiro("Numero do IDO (0 para cancelar): ");
    if (codigoIdoso == 0) return;

    int posicao = buscarIdosoDoResponsavel(codigoIdoso, codigoResponsavel);
    if (posicao == -1) {
        do { cor(VERMELHO); printf("Idoso nao encontrado!\n"); cor(RESET); } while(0);
        return;
    }
    titulo("EXCLUIR IDOSO - CONFIRMACAO");
    printf("Idoso: %s\n",idosos[posicao].nome);
    if (confirmar("Isso tambem apaga todas as tarefas desse idoso. Confirmar?")) {
        removerIdosoDaPosicao(posicao);
        salvarArquivo();
        printf("Idoso excluido!\n");
    } else {
        do { cor(AMARELO); printf("Exclusao cancelada.\n"); cor(RESET); } while(0);
    }
}

void menuIdosos(int codigoResponsavel) {
    int opcao;
    do {
        titulo("GERENCIAR IDOSOS");
        opcaoVisual(1, "Cadastrar idoso");
        opcaoVisual(2, "Listar idosos");
        opcaoVisual(3, "Alterar idoso");
        opcaoVisual(4, "Excluir idoso");
        opcaoVisual(0, "Voltar");
        puts(""); linhaVisual();
        opcao = lerInteiro("Selecione uma opcao: ");

        switch (opcao) {
            case 1: cadastrarIdoso(codigoResponsavel); break;
            case 2:
                titulo("IDOSOS CADASTRADOS");
                if (listarIdososDoResponsavel(codigoResponsavel) == 0)
                    do { cor(AMARELO); printf("Nenhum idoso cadastrado.\n"); cor(RESET); } while(0);
                break;
            case 3: alterarIdoso(codigoResponsavel); break;
            case 4: excluirIdoso(codigoResponsavel); break;
            case 0: break;
            default: do { cor(VERMELHO); printf("Opcao invalida!\n"); cor(RESET); } while(0);
        }
        if (opcao != 0) pausar();
    } while (opcao != 0);
}

// Opcoes para cadastrar e organizar os cuidadores.
// Cadastra uma pessoa que vai ajudar nos cuidados do idoso.
void cadastrarCuidador(int codigoResponsavel) {
    if (quantidadeUsuarios >= MAXIMO_USUARIOS) {
        do { cor(AMARELO); printf("Limite de usuarios atingido!\n"); cor(RESET); } while(0);
        return;
    }
    Usuario novoCuidador;
    titulo("CADASTRAR CUIDADOR");
    if (!lerCpfUsuario(novoCuidador.cpf, 0)) { do { cor(AMARELO); printf("Operacao cancelada!\n"); cor(RESET); } while(0); return; }
    lerTexto("Nome do cuidador: ", novoCuidador.nome, sizeof(novoCuidador.nome));
    titulo("CADASTRO - CONTATO E ACESSO");
    printf("Nome: %s\n", novoCuidador.nome);
    lerEmail(novoCuidador.email, 0);
    lerTelefone(novoCuidador.telefone, 1);
    lerSenha("Senha do cuidador (minimo 4 caracteres): ", novoCuidador.senha);

    novoCuidador.codigo = proximoCodigoUsuario();
    novoCuidador.tipo = TIPO_CUIDADOR;
    novoCuidador.codigoResponsavel = codigoResponsavel;
    usuarios[quantidadeUsuarios] = novoCuidador;
    quantidadeUsuarios++;
    salvarArquivo();
    do { cor(VERDE); printf("Cuidador cadastrado! Use 'Vincular cuidador a idoso' para ligar ele a um idoso.\n"); cor(RESET); } while(0);
}

void alterarCuidador(int codigoResponsavel) {
    titulo("ALTERAR CUIDADOR");
    if (listarCuidadoresDoResponsavel(codigoResponsavel) == 0) {
        do { cor(AMARELO); printf("Nenhum cuidador cadastrado.\n"); cor(RESET); } while(0);
        return;
    }
    int codigoCuidador = lerInteiro("Numero do CUI (0 para cancelar): ");
    if (codigoCuidador == 0) return;

    int posicao = buscarCuidadorDoResponsavel(codigoCuidador, codigoResponsavel);
    if (posicao == -1) {
        do { cor(VERMELHO); printf("Cuidador nao encontrado!\n"); cor(RESET); } while(0);
        return;
    }
    titulo("ALTERAR CUIDADOR - IDENTIFICACAO");
    printf("Cuidador: %s\n",usuarios[posicao].nome);
    if (!lerCpfUsuario(usuarios[posicao].cpf, usuarios[posicao].codigo)) { do { cor(AMARELO); printf("Operacao cancelada!\n"); cor(RESET); } while(0); return; }
    lerTexto("Novo nome: ", usuarios[posicao].nome, sizeof(usuarios[posicao].nome));
    titulo("ALTERAR CUIDADOR - CONTATO");
    lerEmail(usuarios[posicao].email, usuarios[posicao].codigo);
    lerTelefone(usuarios[posicao].telefone, 1);
    lerSenha("Nova senha (minimo 4 caracteres): ", usuarios[posicao].senha);
    salvarArquivo();
    do { cor(VERDE); printf("Cuidador alterado!\n"); cor(RESET); } while(0);
}

void vincularCuidador(int codigoResponsavel) {
    titulo("VINCULAR CUIDADOR A IDOSO");
    if (listarCuidadoresDoResponsavel(codigoResponsavel) == 0) {
        printf("Cadastre um cuidador primeiro!\n");
        return;
    }
    int codigoCuidador = lerInteiro("Numero do CUI (0 para cancelar): ");
    if (codigoCuidador == 0) return;
    if (buscarCuidadorDoResponsavel(codigoCuidador, codigoResponsavel) == -1) {
        do { cor(VERMELHO); printf("Cuidador nao encontrado!\n"); cor(RESET); } while(0);
        return;
    }

    titulo("VINCULAR - SELECIONAR IDOSO");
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

    int codigoIdoso = lerInteiro("Numero do IDO (0 para cancelar): ");
    if (codigoIdoso == 0) return;
    int posicaoIdoso = buscarIdosoDoResponsavel(codigoIdoso, codigoResponsavel);
    if (posicaoIdoso == -1) {
        do { cor(VERMELHO); printf("Idoso nao encontrado!\n"); cor(RESET); } while(0);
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
        do { cor(AMARELO); printf("Nenhum idoso com cuidador vinculado.\n"); cor(RESET); } while(0);
        return;
    }

    int codigoIdoso = lerInteiro("Numero do IDO (0 para cancelar): ");
    if (codigoIdoso == 0) return;
    int posicaoIdoso = buscarIdosoDoResponsavel(codigoIdoso, codigoResponsavel);
    if (posicaoIdoso == -1 || idosos[posicaoIdoso].codigoCuidador == 0) {
        do { cor(VERMELHO); printf("Idoso nao encontrado ou sem cuidador!\n"); cor(RESET); } while(0);
    } else {
        idosos[posicaoIdoso].codigoCuidador = 0;
        salvarArquivo();
        printf("Cuidador desvinculado!\n");
    }
}

void excluirCuidador(int codigoResponsavel) {
    titulo("EXCLUIR CUIDADOR");
    if (listarCuidadoresDoResponsavel(codigoResponsavel) == 0) {
        do { cor(AMARELO); printf("Nenhum cuidador cadastrado.\n"); cor(RESET); } while(0);
        return;
    }
    int codigoCuidador = lerInteiro("Numero do CUI (0 para cancelar): ");
    if (codigoCuidador == 0) return;

    int posicao = buscarCuidadorDoResponsavel(codigoCuidador, codigoResponsavel);
    if (posicao == -1) {
        do { cor(VERMELHO); printf("Cuidador nao encontrado!\n"); cor(RESET); } while(0);
        return;
    }
    titulo("EXCLUIR CUIDADOR - CONFIRMACAO");
    printf("Cuidador: %s\n",usuarios[posicao].nome);
    if (confirmar("Os idosos desse cuidador ficarao sem cuidador. Confirmar?")) {
        removerUsuarioDaPosicao(posicao);
        salvarArquivo();
        printf("Cuidador excluido!\n");
    } else {
        do { cor(AMARELO); printf("Exclusao cancelada.\n"); cor(RESET); } while(0);
    }
}

void menuCuidadores(int codigoResponsavel) {
    int opcao;
    do {
        titulo("GERENCIAR CUIDADORES");
        opcaoVisual(1, "Cadastrar cuidador");
        opcaoVisual(2, "Listar cuidadores");
        opcaoVisual(3, "Alterar cuidador");
        opcaoVisual(4, "Vincular cuidador a idoso");
        opcaoVisual(5, "Desvincular cuidador de idoso");
        opcaoVisual(6, "Excluir cuidador");
        opcaoVisual(0, "Voltar");
        puts(""); linhaVisual();
        opcao = lerInteiro("Selecione uma opcao: ");

        switch (opcao) {
            case 1: cadastrarCuidador(codigoResponsavel); break;
            case 2:
                titulo("CUIDADORES CADASTRADOS");
                if (listarCuidadoresDoResponsavel(codigoResponsavel) == 0)
                    do { cor(AMARELO); printf("Nenhum cuidador cadastrado.\n"); cor(RESET); } while(0);
                break;
            case 3: alterarCuidador(codigoResponsavel); break;
            case 4: vincularCuidador(codigoResponsavel); break;
            case 5: desvincularCuidador(codigoResponsavel); break;
            case 6: excluirCuidador(codigoResponsavel); break;
            case 0: break;
            default: do { cor(VERMELHO); printf("Opcao invalida!\n"); cor(RESET); } while(0);
        }
        if (opcao != 0) pausar();
    } while (opcao != 0);
}

// Parte onde o responsavel organiza as atividades dos idosos.
// Preenche os dados da atividade de acordo com a categoria escolhida.
int preencherTarefa(Tarefa *t){
    titulo("ATIVIDADE - 1/4: CATEGORIA");
    printf("Idoso: %s\n\n", idosos[buscarIdosoPorCodigo(t->codigoIdoso)].nome);
    for(int i=0;i<12;i++)printf("%d - %s\n",i+1,categorias[i]);
    t->categoria=lerInteiroEntre("Categoria (0 cancela): ",0,12);
    if(!t->categoria)return 0;
    titulo("ATIVIDADE - 2/4: INFORMACOES");
    printf("Categoria: %s\n\n",categorias[t->categoria-1]);
    preencherModelo(t);
    titulo("ATIVIDADE - 3/4: PROGRAMACAO");
    printf("Atividade: %s\n\n",t->descricao);
    lerData(t->categoria==8?"Data da consulta (DD/MM/AAAA ou Enter para hoje): ":"Inicio (DD/MM/AAAA ou Enter para hoje): ",t->inicio);
    int f=t->categoria==8?1:lerInteiroEntre("1 - Uma vez | 2 - Todos os dias | 3 - Dias especificos: ",1,3);
    t->dias=127; t->fim[0]=0;
    if(f==1){strcpy(t->fim,t->inicio);t->dias=1<<diaData(t->inicio);}
    else {if(f==3){do{t->dias=0;for(int i=0;i<7;i++){printf("%s: ",nomesDias[i]);if(lerInteiroEntre("1-Sim 0-Nao: ",0,1))t->dias|=1<<i;}}while(!t->dias);} if(!confirmar("Uso continuo?")){do{lerData("Termino (DD/MM/AAAA ou Enter para hoje): ",t->fim);}while(strcmp(t->fim,t->inicio)<0);}}
    titulo("PROGRAMACAO - HORARIOS");
    printf("Atividade: %s\n",t->descricao);
    int modo=(f==1 || (t->categoria!=1 && t->categoria!=3))?1:lerInteiroEntre("1 - Horarios definidos | 2 - Intervalo em horas: ",1,2);
    if(modo==1){t->nHorarios=f==1?1:lerInteiroEntre(t->categoria==2?"Quantas refeicoes deste tipo por dia (1-24): ":t->categoria==6||t->categoria==7?"Quantas medicoes por dia (1-24): ":t->categoria==9?"Quantas sessoes por dia (1-24): ":"Quantas vezes ao dia (1-24): ",1,24);for(int i=0;i<t->nHorarios;i++){int dup;do{lerHorario(t->horarios[i]);dup=0;for(int j=0;j<i;j++)if(!strcmp(t->horarios[i],t->horarios[j]))dup=1;if(dup)puts("Horario repetido.");}while(dup);}}
    else {int p;do{p=lerInteiroEntre("Intervalo em horas (divisor de 24): ",1,24);}while(24%p);char h[10];lerHorario(h);t->nHorarios=24/p;for(int i=0;i<t->nHorarios;i++)sprintf(t->horarios[i],"%02d:%s",(atoi(h)+i*p)%24,h+3);}
    titulo("PROGRAMACAO - PRIORIDADE E OBSERVACOES");
    printf("Atividade: %s\n",t->descricao);
    t->prioridade=lerInteiroEntre("Prioridade (1 baixa, 2 normal, 3 alta): ",1,3);
    lerTextoOpcional("Observacoes: ",t->obs,sizeof(t->obs));t->ativa=1;
    return 1;
}
static int revisarTarefa(Tarefa *t){
    for(;;){
        if(!preencherTarefa(t))return 0;
        titulo("ATIVIDADE - 4/4: REVISAO");
        char a[11],b[11];
        printf("Idoso: %s\nCategoria: %s\nAtividade: %s\n",idosos[buscarIdosoPorCodigo(t->codigoIdoso)].nome,categorias[t->categoria-1],t->descricao); if(t->quantidade[0])printf("Quantidade/duracao: %s %s\n",t->quantidade,t->unidade);
        mostrarDetalhes(t);
        printf("Inicio: %s | Termino: %s\nDias: ",dataBR(t->inicio,a),dataBR(t->fim,b));
        for(int i=0;i<7;i++)if(t->dias&(1<<i))printf("%s ",nomesDias[i]);
        printf("\nHorarios: ");for(int i=0;i<t->nHorarios;i++)printf("%s ",t->horarios[i]);
        printf("\nPrioridade: %d\nObservacoes: %s\n\n",t->prioridade,t->obs);
        int op=lerInteiroEntre("1 - Salvar | 2 - Refazer cadastro | 0 - Cancelar: ",0,2);
        if(op!=2)return op==1;
    }
}
// Cadastra uma atividade para o idoso selecionado.
void cadastrarTarefa(int codigoResponsavel) {
    if (quantidadeTarefas >= MAXIMO_TAREFAS) {
        titulo("LIMITE DE ATIVIDADES");
        cor(AMARELO);
        puts("O limite de atividades cadastradas foi atingido.");
        cor(RESET);
        pausar();
        return;
    }

    /* Primeiro seleciona o idoso; so depois inicia o cadastro da atividade. */
    int codigoIdoso = selecionarIdosoParaTarefas(codigoResponsavel);
    if (!codigoIdoso) return;

    int posicaoIdoso = buscarIdosoDoResponsavel(codigoIdoso, codigoResponsavel);
    if (posicaoIdoso < 0) return;

    Tarefa nova = {0};
    nova.codigo = proximoCodigoTarefa();
    nova.codigoIdoso = codigoIdoso;

    titulo("CADASTRAR ATIVIDADE");
    campoVisual("Idoso selecionado", idosos[posicaoIdoso].nome, BRANCO);
    puts("");

    if (revisarTarefa(&nova)) {
        tarefas[quantidadeTarefas++] = nova;
        salvarArquivo();
        titulo("CADASTRO CONCLUIDO");
        campoVisual("Idoso", idosos[posicaoIdoso].nome, BRANCO);
        campoVisual("Atividade", nova.descricao, BRANCO);
        cor(VERDE);
        puts("Atividade cadastrada com sucesso!");
        cor(RESET);
        pausar();
    }
}
void alterarTarefa(int r) {
    int idoso = selecionarIdosoParaTarefas(r);
    if (!idoso) return;

    for (;;) {
        titulo("ALTERAR ATIVIDADE - SELECIONE");
        int total = listarTarefasDoIdoso(idoso, 0);
        if (total == 0) {
            cor(AMARELO); puts("Este idoso ainda nao possui atividades cadastradas."); cor(RESET);
            pausar();
            return;
        }

        int codigo = lerInteiro("ID da atividade (0 para voltar): ");
        if (codigo == 0) return;

        int pos = buscarTarefaPorCodigo(codigo);
        if (pos < 0 || tarefas[pos].codigoIdoso != idoso) {
            cor(VERMELHO); puts("Atividade nao encontrada para o idoso selecionado."); cor(RESET);
            pausar();
            continue;
        }

        for (int j = 0; j < nExec; j++) {
            if (execucoes[j].tarefa == tarefas[pos].codigo) {
                cor(AMARELO);
                puts("Esta atividade possui historico. Inative e cadastre uma nova programacao.");
                cor(RESET);
                pausar();
                return;
            }
        }

        Tarefa temporaria = tarefas[pos];
        if (revisarTarefa(&temporaria)) {
            tarefas[pos] = temporaria;
            salvarArquivo();
            titulo("ALTERACAO CONCLUIDA");
            cor(VERDE); puts("Atividade atualizada com sucesso!"); cor(RESET);
        }
        return;
    }
}

static void fichaTarefa(Tarefa *t){
 char a[11],b[11];int p=buscarIdosoPorCodigo(t->codigoIdoso);
 printf("ID: %04d\nIdoso: %s\nAtividade: %s\nCategoria: %s\nSituacao: %s\n",t->codigo,p>=0?idosos[p].nome:"Nao encontrado",t->descricao,categorias[t->categoria>=1&&t->categoria<=12?t->categoria-1:11],t->ativa?"Ativa":"Inativa");
 if(t->quantidade[0])printf("Quantidade: %s %s\n",t->quantidade,t->unidade);
 mostrarDetalhes(t);
 printf("\n--- PROGRAMACAO ---\nInicio: %s\nTermino: %s\nDias: ",dataBR(t->inicio,a),dataBR(t->fim,b));for(int j=1;j<=7;j++)if(t->dias&(1<<(j%7)))printf("%s ",nomesDias[j%7]);
 puts("\nHorarios:");int usados[24]={0};for(int j=0;j<t->nHorarios;j++){int k=-1;for(int h=0;h<t->nHorarios;h++)if(!usados[h]&&(k<0||strcmp(t->horarios[h],t->horarios[k])<0))k=h;if(k>=0){usados[k]=1;printf("  [%s]%s",t->horarios[k],(j%5==4||j==t->nHorarios-1)?"\n":"");}}
 printf("Prioridade: %d\nObservacoes: %s\n",t->prioridade,t->obs);
}
static void consultarTarefas(int r) {
    int idoso = selecionarIdosoParaTarefas(r);
    if (!idoso) return;

    for (;;) {
        titulo("ATIVIDADES DO IDOSO");
        int posIdoso = buscarIdosoDoResponsavel(idoso, r);
        if (posIdoso < 0) return;

        campoVisual("Idoso", idosos[posIdoso].nome, BRANCO);
        int total = listarTarefasDoIdoso(idoso, 0);
        if (total == 0) {
            cor(AMARELO); puts("Este idoso ainda nao possui atividades cadastradas."); cor(RESET);
            pausar();
            return;
        }

        int codigo = lerInteiro("ID da atividade para detalhes (0 para voltar): ");
        if (codigo == 0) return;

        int pos = buscarTarefaPorCodigo(codigo);
        if (pos < 0 || tarefas[pos].codigoIdoso != idoso) {
            cor(VERMELHO); puts("Atividade nao encontrada para o idoso selecionado."); cor(RESET);
            pausar();
            continue;
        }

        titulo("DETALHES DA ATIVIDADE");
        fichaTarefa(&tarefas[pos]);
        pausar();
    }
}
void excluirTarefa(int codigoResponsavel) {
    int idoso = selecionarIdosoParaTarefas(codigoResponsavel);
    if (!idoso) return;

    for (;;) {
        titulo("INATIVAR ATIVIDADE - SELECIONE");
        int total = listarTarefasDoIdoso(idoso, 0);
        if (total == 0) {
            cor(AMARELO); puts("Este idoso ainda nao possui atividades cadastradas."); cor(RESET);
            pausar();
            return;
        }

        int codigoTarefa = lerInteiro("ID da atividade (0 para voltar): ");
        if (codigoTarefa == 0) return;

        int posicao = buscarTarefaPorCodigo(codigoTarefa);
        if (posicao < 0 || tarefas[posicao].codigoIdoso != idoso) {
            cor(VERMELHO); puts("Atividade nao encontrada para o idoso selecionado."); cor(RESET);
            pausar();
            continue;
        }

        if (!tarefas[posicao].ativa) {
            cor(AMARELO); puts("Esta atividade ja esta inativa."); cor(RESET);
            pausar();
            continue;
        }

        titulo("CONFIRMAR INATIVACAO");
        fichaTarefa(&tarefas[posicao]);
        if (confirmar("Inativar atividade e preservar o historico?")) {
            tarefas[posicao].ativa = 0;
            salvarArquivo();
            cor(VERDE); puts("Atividade inativada com sucesso!"); cor(RESET);
        } else {
            cor(AMARELO); puts("Operacao cancelada. Nenhum dado foi alterado."); cor(RESET);
        }
        pausar();
        return;
    }
}

// Reativa a tarefa mantendo o mesmo codigo e os registros antigos.
// Permite ativar novamente uma tarefa que estava inativa.
static void reativarTarefa(int codigoResponsavel) {
    int idoso = selecionarIdosoParaTarefas(codigoResponsavel);
    if (!idoso) return;

    for (;;) {
        titulo("REATIVAR ATIVIDADE");
        int posIdoso = buscarIdosoDoResponsavel(idoso, codigoResponsavel);
        if (posIdoso < 0) return;
        campoVisual("Idoso", idosos[posIdoso].nome, BRANCO);

        int encontradas = 0;
        separadorVisual();
        printf("%4s | %-30s | %-18s\n", "ID", "ATIVIDADE", "CATEGORIA");
        separadorVisual();
        for (int i = 0; i < quantidadeTarefas; i++) {
            Tarefa *t = &tarefas[i];
            if (t->codigoIdoso != idoso || t->ativa) continue;
            cor(AZUL); printf("%04d", t->codigo); cor(RESET);
            printf(" | %-30.30s | %-18.18s\n", t->descricao,
                   categorias[t->categoria >= 1 && t->categoria <= 12 ? t->categoria - 1 : 11]);
            encontradas++;
        }
        separadorVisual();

        if (encontradas == 0) {
            cor(AMARELO); puts("Este idoso nao possui atividades inativas."); cor(RESET);
            pausar();
            return;
        }

        int codigoTarefa = lerInteiro("ID da atividade para reativar (0 para voltar): ");
        if (codigoTarefa == 0) return;

        int posicao = buscarTarefaPorCodigo(codigoTarefa);
        if (posicao < 0 || tarefas[posicao].codigoIdoso != idoso) {
            cor(VERMELHO); puts("Atividade nao encontrada para o idoso selecionado."); cor(RESET);
            pausar();
            continue;
        }
        if (tarefas[posicao].ativa) {
            cor(AMARELO); puts("Esta atividade ja esta ativa."); cor(RESET);
            pausar();
            continue;
        }

        titulo("CONFIRMAR REATIVACAO");
        fichaTarefa(&tarefas[posicao]);
        if (confirmar("Reativar esta atividade e preservar todo o historico?")) {
            tarefas[posicao].ativa = 1;
            salvarArquivo();
            cor(VERDE); puts("Atividade reativada com sucesso!"); cor(RESET);
            puts("O ID original e o historico de execucoes foram preservados.");
            if (tarefas[posicao].fim[0]) {
                char hojeData[11]; hoje(hojeData);
                if (strcmp(tarefas[posicao].fim, hojeData) < 0) {
                    cor(AMARELO);
                    puts("Atencao: o periodo programado ja terminou. Ajuste as datas para voltar a agenda.");
                    cor(RESET);
                }
            }
        } else {
            cor(AMARELO); puts("Operacao cancelada. Nenhum dado foi alterado."); cor(RESET);
        }
        pausar();
        return;
    }
}

void menuTarefas(int codigoResponsavel) {
    int opcao;
    do {
        titulo("GERENCIAR TAREFAS");
        opcaoVisual(1, "Cadastrar tarefa");
        opcaoVisual(2, "Listar tarefas");
        opcaoVisual(3, "Alterar tarefa");
        opcaoVisual(4, "Inativar tarefa");
        opcaoVisual(5, "Reativar tarefa");
        opcaoVisual(0, "Voltar");
        puts(""); linhaVisual();
        opcao = lerInteiro("Selecione uma opcao: ");

        switch (opcao) {
            case 1: cadastrarTarefa(codigoResponsavel); break;
            case 2: consultarTarefas(codigoResponsavel); break;
            case 3: alterarTarefa(codigoResponsavel); break;
            case 4: excluirTarefa(codigoResponsavel); break;
            case 5: reativarTarefa(codigoResponsavel); break;
            case 0: break;
            default: do { cor(VERMELHO); printf("Opcao invalida!\n"); cor(RESET); } while(0);
        }
        if (opcao != 0) pausar();
    } while (opcao != 0);
}

// Aqui sao montados os graficos e os indicadores.
// Preenche a matriz 7x4 com as tarefas feitas dos idosos do responsavel
// Mostra as semanas para a pessoa escolher qual quer consultar.
static int selecionarSemana(char *inicio, char *fim) {
    time_t agora = time(NULL);
    struct tm *local = localtime(&agora);
    if (!local) { do { cor(AMARELO); puts("Data do sistema indisponivel."); cor(RESET); } while(0); return 0; }
    struct tm segunda = *local;
    segunda.tm_hour = 12; segunda.tm_min = 0; segunda.tm_sec = 0;
    segunda.tm_mday -= (segunda.tm_wday + 6) % 7;
    segunda.tm_isdst = -1;
    if (mktime(&segunda) == (time_t)-1) return 0;
    int pagina = 0;
    for (;;) {
        char inicios[5][11], fins[5][11], br1[11], br2[11];
        titulo("SELECIONAR SEMANA");
        for (int i = 0; i < 5; i++) {
            struct tm a = segunda;
            a.tm_mday -= 7 * (pagina * 5 + i); a.tm_isdst = -1;
            if (mktime(&a) == (time_t)-1) return 0;
            struct tm b = a; b.tm_mday += 6; b.tm_isdst = -1;
            if (mktime(&b) == (time_t)-1) return 0;
            if (!strftime(inicios[i], 11, "%Y-%m-%d", &a) ||
                !strftime(fins[i], 11, "%Y-%m-%d", &b)) return 0;
            printf("%d - %s a %s%s\n", i+1, dataBR(inicios[i],br1),
                   dataBR(fins[i],br2), pagina==0 && i==0 ? " (Atual)" : "");
        }
        puts("6 - Semanas anteriores\n7 - Semanas mais recentes\n0 - Voltar");
        int op = lerInteiroEntre("Escolha a semana: ",0,7);
        if (!op) return 0;
        if (op==6) { if (pagina<520) pagina++; continue; }
        if (op==7) { if (pagina>0) pagina--; continue; }
        strcpy(inicio,inicios[op-1]); strcpy(fim,fins[op-1]);
        printf("Semana selecionada: %s a %s\n",dataBR(inicio,br1),dataBR(fim,br2));
        return 1;
    }
}

// Calcula os indicadores usando as atividades programadas.
typedef struct {long n[5];} Indicador;
static int avancarData(char *d){int a,m,b;sscanf(d,"%d-%d-%d",&a,&m,&b);if(a==9999&&m==12&&b==31)return 0;char tmp[32];b++;snprintf(tmp,sizeof tmp,"%04d-%02d-%02d",a,m,b);if(!dataValida(tmp)){b=1;if(++m>12){m=1;a++;}}snprintf(tmp,sizeof tmp,"%04d-%02d-%02d",a,m,b);strcpy(d,tmp);return 1;}
static long totalInd(Indicador x){long n=0;for(int i=0;i<5;i++)n+=x.n[i];return n;}
// Desenha uma barra para mostrar o percentual.
static void barraVisual(double proporcao, const char *c) {
    int k=(int)(30*proporcao+0.5);
    if(proporcao>0 && k==0) k=1;
    if(k>30) k=30;
    cor(CINZA); putchar('[');
    for(int i=0;i<30;i++){cor(i<k?c:CINZA);putchar(i<k?'#':'.');}
    cor(CINZA);putchar(']');cor(RESET);
}
static void barra(const char *nome,long n,long total){
    double p=total?100.0*n/total:0;
    const char *c=!strcmp(nome,"Realizadas")?VERDE:!strcmp(nome,"Pendentes")?AMARELO:(!strcmp(nome,"Atrasadas")||!strcmp(nome,"Nao realizadas"))?VERMELHO:!strcmp(nome,"Recusadas")?AMARELO:AZUL;
    printf("  %-19s ",nome);barraVisual(p/100,c);cor(c);
    printf(" %6.1f%%",p);cor(RESET);printf(" (%ld/%ld)\n",n,total);
}
static int filtroIdoso(int id,int r,int filtro){return (!filtro||id==filtro)&&buscarIdosoDoResponsavel(id,r)>=0;}
// Junta os dados da semana e mostra os graficos do painel.
static void painel(int r,int filtro,const char *a,const char *b){char d[11],atual[11],hora[6],br[11],br2[11];if(strcmp(a,b)>0){do { cor(VERMELHO); puts("Periodo invalido."); cor(RESET); } while(0);return;}hoje(atual);time_t now=time(NULL);strftime(hora,sizeof hora,"%H:%M",localtime(&now));Indicador geral={{0}},cat[12]={0}; double taxas[7]={0}; int tem[7]={0}, indiceDia=0;strcpy(d,a);int dias=0;while(1){if(++dias>366){puts("Selecione um periodo de ate 366 dias.");return;}if(!strcmp(d,b)||!avancarData(d))break;}strcpy(d,a);printf("Periodo: %s a %s\n",dataBR(a,br),dataBR(b,br2));puts("Base: programacao atualmente ativa; historico de inativas nao entra na taxa.");while(1){Indicador dia={{0}};for(int i=0;i<quantidadeTarefas;i++){Tarefa *t=&tarefas[i];if(!filtroIdoso(t->codigoIdoso,r,filtro)||!programada(t,d))continue;for(int j=0;j<t->nHorarios;j++){int e=estadoExec(t->codigo,d,t->horarios[j]);int s=e==1?0:e==2?3:e==3?4:(strcmp(d,atual)<0||(!strcmp(d,atual)&&strcmp(t->horarios[j],hora)<0))?2:1;dia.n[s]++;geral.n[s]++;cat[t->categoria>=1&&t->categoria<=12?t->categoria-1:11].n[s]++;}}{if(indiceDia<7){tem[indiceDia]=totalInd(dia)>0; taxas[indiceDia]=tem[indiceDia]?100.0*dia.n[0]/totalInd(dia):0;indiceDia++;}}if(!strcmp(d,b)||!avancarData(d))break;}long total=totalInd(geral);
    secaoVisual("01 | RESUMO DA SEMANA");
    printf("  Atividades previstas: %ld\n",total);
    if(total){cor(VERDE);printf("  Taxa de cumprimento: %.1f%% (%ld/%ld)\n",100.0*geral.n[0]/total,geral.n[0],total);cor(RESET);
        const char *nomes[]={"Realizadas","Pendentes","Atrasadas","Recusadas","Nao realizadas"};
        for(int i=0;i<5;i++)barra(nomes[i],geral.n[i],total);
    }else textoColorido(AMARELO,"  Sem atividades previstas; taxa indisponivel.\n");
    secaoVisual("02 | DESEMPENHO SEMANAL (%)");
    for(int nivel=100;nivel>=10;nivel-=10){
        printf(" %3d%% |",nivel);
        for(int j=0;j<7;j++){
            int cheio=tem[j]&&taxas[j]>0&&taxas[j]>nivel-10;
            cor(cheio?VERDE:CINZA);printf("%s",cheio?"  ####  ":"    .   ");cor(RESET);
        }puts("");
    }
    puts("   0% +--------------------------------------------------------");
    const char *semana[]={"Seg","Ter","Qua","Qui","Sex","Sab","Dom"};
    printf("       ");for(int j=0;j<7;j++)printf("  %-6s",semana[j]);puts("");
    printf("       ");for(int j=0;j<7;j++){cor(tem[j]?VERDE:CINZA);if(tem[j])printf(" %5.1f%% ",taxas[j]);else printf("   --   ");cor(RESET);}puts("");
    textoColorido(ROTULO,"  -- = sem atividades previstas | barras em passos de 10%\n");
    secaoVisual("03 | CUMPRIMENTO POR CATEGORIA");
    for(int i=0;i<12;i++)if(totalInd(cat[i]))barra(categorias[i],cat[i].n[0],totalInd(cat[i]));
}
// Mostra os resultados da semana usando caracteres no terminal.
static void graficoMedidas(const char *nome,double valores[7],int cont[7],int soma){
    double v[7]={0},max=0; int algum=0;
    for(int j=0;j<7;j++)if(cont[j]){algum=1;v[j]=soma?valores[j]:valores[j]/cont[j];if(v[j]>max)max=v[j];}
    if(!algum)return;
    secaoVisual(nome);
    for(int j=0;j<7;j++){const char *dias[]={"Seg","Ter","Qua","Qui","Sex","Sab","Dom"};printf("%s | ",dias[j]);if(!cont[j]){do { cor(AMARELO); puts("-- sem registro"); cor(RESET); } while(0);continue;}barraVisual(max>0?v[j]/max:0,CIANO);printf(" | %.1f (%d registros)\n",v[j],cont[j]);}
    textoColorido(ROTULO,"Escala relativa ao maior valor da semana.\n");
}
static void painelSaude(int r,int id,int categoria,const char *a,const char *b){
    char datas[7][11];strcpy(datas[0],a);for(int j=1;j<7;j++){strcpy(datas[j],datas[j-1]);avancarData(datas[j]);}
    for(int pId=0;pId<quantidadeIdosos;pId++){
        int codigo=idosos[pId].codigo;if(!filtroIdoso(codigo,r,id))continue;
        double valores[3][7]={{0}};int cont[3][7]={{0}},n=0;
        for(int i=0;i<nExec;i++){Execucao *e=&execucoes[i];int p=buscarTarefaPorCodigo(e->tarefa);
            if(e->idoso!=codigo||e->estado!=1||p<0||tarefas[p].categoria!=categoria||strcmp(e->data,a)<0||strcmp(e->data,b)>0)continue;
            int dia=0;while(dia<7&&strcmp(datas[dia],e->data))dia++;if(dia==7)continue;n++;
            for(int j=0;j<(categoria==6?3:1);j++){char *fim;double v=strtod(e->resultados[j],&fim);if(fim!=e->resultados[j]&&!*fim&&v>=0&&v<=99999){valores[j][dia]+=v;cont[j][dia]++;}}
        }
        if(!n)continue;
        int temMedida=0;for(int j=0;j<3;j++)for(int k=0;k<7;k++)temMedida+=cont[j][k];
        if(!temMedida)continue;
        do { cor(CIANO); printf("\n=== %s | %s ===\n",categorias[categoria-1],idosos[pId].nome); cor(RESET); } while(0);
        if(categoria==6){graficoMedidas("Sistolica - media diaria (mmHg)",valores[0],cont[0],0);graficoMedidas("Diastolica - media diaria (mmHg)",valores[1],cont[1],0);graficoMedidas("Batimentos - media diaria (bpm)",valores[2],cont[2],0);}
        else if(categoria==7)graficoMedidas("Glicemia - media diaria (mg/dL)",valores[0],cont[0],0);
        else graficoMedidas("Hidratacao - total diario registrado (ml)",valores[0],cont[0],1);
    }
}

void consultarIndicadores(int r){
    char a[11],b[11];
    titulo("PAINEL GERAL DE CUIDADOS");
    if(!listarIdososDoResponsavel(r)){do { cor(AMARELO); puts("Nenhum idoso cadastrado."); cor(RESET); } while(0);pausar();return;}
    int id=lerInteiro("Numero do IDO (0 = todos): ");
    if(id && buscarIdosoDoResponsavel(id,r)<0){do { cor(VERMELHO); puts("Idoso invalido."); cor(RESET); } while(0);pausar();return;}
    if(!selecionarSemana(a,b))return;
    titulo("PAINEL GERAL DE CUIDADOS");
    printf("Idoso: %s\n",id?idosos[buscarIdosoPorCodigo(id)].nome:"Todos os idosos");
    painel(r,id,a,b);
    painelSaude(r,id,6,a,b);
    painelSaude(r,id,7,a,b);
    painelSaude(r,id,3,a,b);
    pausar();
}

void menuResponsavel(int codigoResponsavel) {
    int opcao;
    do {
        int posicao = buscarUsuarioPorCodigo(codigoResponsavel);
        titulo("AREA DO RESPONSAVEL");
        printf("  Bem-vindo(a), %s!\n", usuarios[posicao].nome);
        secaoVisual("GERENCIAMENTO");
        opcaoVisual(1, "Gerenciar idosos");
        opcaoVisual(2, "Gerenciar cuidadores");
        opcaoVisual(3, "Gerenciar tarefas");
        secaoVisual("ACOMPANHAMENTO");
        opcaoVisual(4, "Painel geral de cuidados");
        secaoVisual("MINHA CONTA");
        opcaoVisual(5, "Meu cadastro");
        opcaoVisual(0, "Sair");
        puts(""); linhaVisual();
        opcao = lerInteiro("Selecione uma opcao: ");

        switch (opcao) {
            case 1: menuIdosos(codigoResponsavel); break;
            case 2: menuCuidadores(codigoResponsavel); break;
            case 3: menuTarefas(codigoResponsavel); break;
            case 4: consultarIndicadores(codigoResponsavel); break;
            case 5: meuCadastro(codigoResponsavel); break;
            case 0: break;
            default: do { cor(VERMELHO); printf("Opcao invalida!\n"); cor(RESET); } while(0); pausar();
        }
    } while (opcao != 0);
}

// Parte usada pelo cuidador no dia a dia.
void verTarefasDoCuidador(int codigoCuidador) {
    titulo("MINHAS TAREFAS");
    int encontrouIdoso = 0;
    char d[11], dataFormatada[11];
    hoje(d);
    printf("  Data: %s\n",dataBR(d,dataFormatada));
    puts("  Consulte os horarios e a situacao de cada atividade.\n");

    for (int indice = 0; indice < quantidadeIdosos; indice++) {
        if (idosos[indice].codigoCuidador != codigoCuidador) continue;

        cor(CIANO); printf("  IDOSO: %s\n",idosos[indice].nome); cor(RESET);
        int total = listarDia(idosos[indice].codigo,d,0);
        if (total == 0) {
            cor(AMARELO); printf("  Nenhuma atividade programada para hoje.\n"); cor(RESET);
        }
        encontrouIdoso = 1;
    }
    if (!encontrouIdoso) {
        cor(AMARELO); printf("Voce ainda nao esta vinculado a nenhum idoso.\n"); cor(RESET);
    }
}

// Descobre o dia da semana de hoje: 1 = Dom ... 7 = Sab
int diaDaSemanaDeHoje(void) {
    time_t agora = time(NULL);
    struct tm *dataAtual = localtime(&agora);
    return dataAtual->tm_wday + 1;
}

// O cuidador escolhe a data e depois registra o que aconteceu.
void registrarExecucao(int c) {
    char d[11], atual[11], hojeBR[11], entrada[32];
    hoje(atual);
    dataBR(atual, hojeBR);

    titulo("REGISTRAR EXECUCAO");
    secaoVisual("ESCOLHER DATA");
    printf("\n  Hoje: ");
    textoColorido(VERDE, hojeBR);
    printf("\n\n  Informe a data das atividades que deseja registrar.\n");
    printf("  Voce pode digitar de duas formas:\n");
    textoColorido(AZUL, "  27112026");
    printf("  ou  ");
    textoColorido(AZUL, "27/11/2026");
    printf("\n  Aperte Enter para usar a data de hoje.\n\n");
    separadorVisual();

    for (;;) {
        lerTextoOpcional("Data da atividade: ", entrada, sizeof(entrada));
        if (entrada[0] == '\0') {
            strcpy(d, atual);
            break;
        }
        if (!converterData(entrada, d)) {
            textoColorido(VERMELHO, "Data invalida. Confira o dia, mes e ano e tente novamente.\n\n");
            continue;
        }
        if (strcmp(d, atual) > 0) {
            textoColorido(VERMELHO, "A data nao pode ser futura. Digite novamente.\n\n");
            continue;
        }
        break;
    }

    titulo("REGISTRAR EXECUCAO - SELECAO");
    char br[11];
    printf("  Data selecionada: ");
    textoColorido(VERDE, dataBR(d, br));
    printf("\n\n  Escolha a atividade pelo numero.\n\n");

    OpcaoExec op[MAXIMO_TAREFAS * 24];
    int n = montarOpcoes(op, 0, c, d, 1);
    if (!n) {
        textoColorido(AMARELO, "Nenhuma atividade pendente para esta data.\n");
        return;
    }
    if (nExec >= MAX_EXEC) {
        textoColorido(AMARELO, "Limite de registros atingido.\n");
        return;
    }

    mostrarOpcoes(op, n, d);
    int escolha = lerInteiroEntre("Selecione a atividade (0 cancela): ", 0, n);
    if (!escolha) return;

    OpcaoExec selecionada = op[escolha - 1];
    Tarefa *t = &tarefas[selecionada.tarefa];
    int j = selecionada.horario;
    titulo("REGISTRAR EXECUCAO - RESULTADO");
    printf("Selecionada: %s | %s | %s\n", idosos[selecionada.idoso].nome, t->descricao, t->horarios[j]);

    Execucao e = {0};
    e.tarefa = t->codigo;
    e.idoso = t->codigoIdoso;
    e.cuidador = c;
    strcpy(e.data, d);
    strcpy(e.previsto, t->horarios[j]);
    e.estado = lerInteiroEntre("1-Realizada 2-Recusada 3-Nao realizada 0-Cancelar: ", 0, 3);
    if (!e.estado) return;

    if (e.estado != 1) {
        lerTexto("Motivo: ", e.motivo, sizeof(e.motivo));
    } else {
        mostrarDetalhes(t);
        preencherResultado(t, &e);
        lerTextoOpcional("Observacao: ", e.motivo, sizeof(e.motivo));
    }

    time_t now = time(NULL);
    strftime(e.registro, sizeof(e.registro), "%Y-%m-%d %H:%M:%S", localtime(&now));
    if (confirmar("Confirmar registro?")) {
        execucoes[nExec++] = e;
        salvarArquivo();
        titulo("REGISTRO CONCLUIDO");
        textoColorido(VERDE, "Execucao registrada!\n");
    }
}

void menuCuidador(int codigoCuidador) {
    int opcao;
    do {
        int posicao = buscarUsuarioPorCodigo(codigoCuidador);
        titulo("AREA DO CUIDADOR");
        printf("  Bem-vindo(a), %s!\n", usuarios[posicao].nome);
        opcaoVisual(1, "Ver tarefas");
        opcaoVisual(2, "Registrar execucao");
        opcaoVisual(3, "Meu cadastro");
        opcaoVisual(0, "Sair");
        puts(""); linhaVisual();
        opcao = lerInteiro("Selecione uma opcao: ");

        switch (opcao) {
            case 1: verTarefasDoCuidador(codigoCuidador); pausar(); break;
            case 2: registrarExecucao(codigoCuidador); pausar(); break;
            case 3: meuCadastro(codigoCuidador); break;
            case 0: break;
            default: do { cor(VERMELHO); printf("Opcao invalida!\n"); cor(RESET); } while(0); pausar();
        }
    } while (opcao != 0);
}

// Deixa o usuario errar a senha so algumas vezes
int loginComTentativas(void) {
    for (int tentativa = 1; tentativa <= MAXIMO_TENTATIVAS_LOGIN; tentativa++) {
        int codigoUsuario = login();
        if (codigoUsuario != 0) return codigoUsuario;
        if (tentativa < MAXIMO_TENTATIVAS_LOGIN)
            do { cor(AMARELO); printf("Tentativa %d de %d.\n", tentativa, MAXIMO_TENTATIVAS_LOGIN); cor(RESET); } while(0);
        pausar();
    }
    do { cor(AMARELO); printf("Numero maximo de tentativas atingido. Voltando ao menu inicial.\n"); cor(RESET); } while(0);
    pausar();
    return 0;
}

// Inicio do programa: mostra o menu e chama as outras partes.
// Funcao principal. O programa comeca por aqui.
int main(void) {
    if (getenv("NO_COLOR") || (getenv("TERM") && !strcmp(getenv("TERM"),"dumb"))) cores=0;
    carregarArquivo();

    int opcao;
    do {
        titulo("MENU PRINCIPAL");
        opcaoVisual(1, "Entrar (login)");
        opcaoVisual(2, "Cadastrar Responsavel");
        opcaoVisual(3, "Alterar dados de acesso");
        opcaoVisual(0, "Sair");
        puts(""); linhaVisual();
        opcao = lerInteiro("Selecione uma opcao: ");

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
            default: do { cor(VERMELHO); printf("Opcao invalida!\n"); cor(RESET); } while(0); pausar();
        }
    } while (opcao != 0);

    return 0;
}
