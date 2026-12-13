#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

/* Constantes do programa */
#define TIPOS_SENSOR 10
#define MAX_LEITURAS 20
#define MAX_AMOSTRAS 30

/* ----------------------------------
             ESTRUTURAS
------------------------------------*/

struct leitura
{
    int id;
    int instante;
    int valor;
    double temperatura;
};

struct cat_sensor
{
    char *nome_sensor;
    int ganho;
    int desvio;
    int temperatura_min;
    int temperatura_max;
};

/* Coleção dos sensores conhecidos */
struct cat_sensor sensor[TIPOS_SENSOR];

int numero_sensores = 0;

struct leitura registos[MAX_AMOSTRAS];

double temperatura[TIPOS_SENSOR][MAX_LEITURAS];
int instante_sensor[TIPOS_SENSOR][MAX_LEITURAS];
int contadoreses[TIPOS_SENSOR] = {0};
char *item[TIPOS_SENSOR];

/* Declaração das funções */
int ler_configuracao(void);
int leituras(char valores[]);
int fim(char *dados);
int recolha(char valores[], char *item[]);
int validar_sensor(char *nome);
int valida_instante(char *instante);
int valida_temperatura(char *temperatura);
int repetir(int id, int instante, int valor, int total);
double converter(double valor, const struct cat_sensor *sensor);
double calcular_media(double temperatura[], int contadores);
double calcular_dv(double temperatura[], int contadores);
double calcular_minimo(double temperatura[], int contadores);
double calcular_maximo(double temperatura[], int contadores);
void imprime_dados(int contadores, double max, double min, double media, double dv, int instante_min, int instante_max);
void imprime_estatistica(int id);
void imprime_registos(int total);
int validacao(char *item[], int numero_dados, int *id, int *instante, int *valor);


int main(void)
{
    char valores[100];
    int total = 0;

    /* Carregar os sensores do ficheiro */
    if (ler_configuracao() == 0)
    {
        return 1;
    }

    while (total < MAX_AMOSTRAS)
    {
        /* Ler uma linha */
        if (leituras(valores) == 0)
        {
            break;
        }

        /* Separar os elementos da linha */
        int numero_dados = recolha(valores, item);

        /* Ignorar linhas vazias */
        if (numero_dados == 0)
        {
            continue;
        }

        /* Verificar se o utilizador escreveu FIM */
        if (numero_dados == 1 && fim(item[0]) == 0)
        {
            break;
        }

        /* Verificar se os dados são válidos */
        if (validacao(item, numero_dados,
                      &registos[total].id,
                      &registos[total].instante,
                      &registos[total].valor) == 0)
        {
            continue;
        }

        /* Verificar se a leitura está repetida */
        if (repetir(registos[total].id, registos[total].instante,registos[total].valor, total) == 1)
        {
            printf("Linha repetida!\n");
            continue;
        }

        registos[total].temperatura = converter(registos[total].valor, &sensor[registos[total].id]);

        /* Guardar a temperatura na posição do sensor */
        int posicao = contadoreses[registos[total].id];

        temperatura[registos[total].id][posicao] = registos[total].temperatura;

        instante_sensor[registos[total].id][posicao] = registos[total].instante;

        contadoreses[registos[total].id]++;
        total++;
    }

    imprime_registos(total);

    for (int i = 0; i < numero_sensores; i++)
    {
        imprime_estatistica(i);
    }

    return 0;
}


/*--------------------------------------------------------------
                          Funções
---------------------------------------------------------------*/

/* LER CONFIGURAÇÃO DOS SENSORES */
int ler_configuracao(void)
{
    FILE *f;
    char linha[200];
    char *campos[5];
    char *token;
    char *fim_numero;
    long numero;
    int numero_campos;

    f = fopen("sensores.csv", "r");

    if (f == NULL)
    {
        printf("Não foi possível abrir o ficheiro sensores.csv.\n");
        return 0;
    }

    while (fgets(linha, sizeof(linha), f) != NULL)
    {
        /* Retirar o ENTER do fim da linha */
        linha[strcspn(linha, "\n")] = '\0';

        /* Ignorar linhas vazias */
        if (linha[0] == '\0')
        {
            continue;
        }

        /* Separar os campos pelo separador vírgula */
        numero_campos = 0;
        token = strtok(linha, ",");

        while (token != NULL && numero_campos < 5)
        {
            campos[numero_campos] = token;
            numero_campos++;

            token = strtok(NULL, ",");
        }

        /* Verificar se existem exatamente cinco campos */
        if (numero_campos != 5)
        {
            printf("Linha inválida no ficheiro de sensores.\n");
            fclose(f);
            return 0;
        }

        /* Verificar se existem campos adicionais */
        if (token != NULL)
        {
            printf("Linha inválida no ficheiro de sensores.\n");
            fclose(f);
            return 0;
        }

        /* Verificar se o nome do sensor está vazio */
        if (campos[0][0] == '\0')
        {
            printf("Nome do sensor inválido.\n");
            fclose(f);
            return 0;
        }

                /* Verificar se ainda existe espaço para sensores */
        if (numero_sensores >= TIPOS_SENSOR)
        {
            printf("Foi ultrapassado o limite de sensores.\n");
            fclose(f);
            return 0;
        }

        /* Converter o ganho */
        numero = strtol(campos[1], &fim_numero, 10);

        if (fim_numero == campos[1] || *fim_numero != '\0')
        {
            printf("Ganho inválido no ficheiro.\n");
            fclose(f);
            return 0;
        }
        int numero;
        sensor[numero_sensores].ganho = numero;

        /* Converter o desvio */
        numero = strtol(campos[2], &fim_numero, 10);

        if (fim_numero == campos[2] || *fim_numero != '\0')
        {
            printf("Desvio inválido no ficheiro.\n");
            fclose(f);
            return 0;
        }

        sensor[numero_sensores].desvio = numero;

        /* Converter a temperatura mínima */
        numero = strtol(campos[3], &fim_numero, 10);

        if (fim_numero == campos[3] || *fim_numero != '\0')
        {
            printf("Temperatura mínima inválida no ficheiro.\n");
            fclose(f);
            return 0;
        }

        sensor[numero_sensores].temperatura_min = numero;

        /* Converter a temperatura máxima */
        numero = strtol(campos[4], &fim_numero, 10);

        if (fim_numero == campos[4] || *fim_numero != '\0')
        {
            printf("Temperatura máxima inválida no ficheiro.\n");
            fclose(f);
            return 0;
        }
        sensor[numero_sensores].temperatura_max = numero;

        /* Verificar se a temperatura mínima é inferior à máxima */
        if (sensor[numero_sensores].temperatura_min >
            sensor[numero_sensores].temperatura_max)
        {
            printf("Intervalo de temperaturas inválido.\n");
            fclose(f);
            return 0;
        }

        /* Guardar o nome do sensor */
        sensor[numero_sensores].nome_sensor = malloc(strlen(campos[0]) + 1);

        if (sensor[numero_sensores].nome_sensor == NULL)
        {
            printf("Não foi possível reservar memória para o nome do sensor.\n");
            fclose(f);
            return 0;
        }

        strcpy(sensor[numero_sensores].nome_sensor, campos[0]);

        numero_sensores++;
    }

    fclose(f);

    if (numero_sensores == 0)
    {
        printf("O ficheiro não contém sensores.\n");
        return 0;
    }

    return 1;
}


/* LER UMA LINHA */
int leituras(char valores[])
{
    printf("Insira os dados no formato [sensor instante valor]: ");

    if (fgets(valores, 100, stdin) == NULL)
    {
        return 0;
    }

    valores[strcspn(valores, "\n")] = '\0';

    return 1;
}


/* VERIFICAR FIM */
int fim(char *dados)
{
    if (dados != NULL && strcmp(dados, "FIM") == 0)
    {
        printf("recolha de dados terminada\n");
        return 0;
    }

    return 1;
}


/* SEPARAR ELEMENTOS DA LINHA */
int recolha(char valores[], char *item[])
{
    int i = 0;
    char *token = strtok(valores, " ");

    while (token != NULL)
    {
        if (i < 3)
        {
            item[i] = token;
        }

        i++;
        token = strtok(NULL, " ");
    }

    return i;
}


/* VALIDAR SENSOR: devolve a posição ou -1 se não encontrar */
int validar_sensor(char *nome)
{
    for (int i = 0; i < numero_sensores; i++)
    {
        if (strcmp(nome, sensor[i].nome_sensor) == 0)
        {
            return i;
        }
    }

    return -1;
}


/* VALIDAR INSTANTE: devolve o instante ou -1 se for inválido */
int valida_instante(char *instante)
{
    char *fim;
    int inst = strtol(instante, &fim, 10);

    if (*fim != '\0' || fim == instante || inst < 0)
    {
        return -1;
    }

    return inst;
}


/* VALIDAR VALOR BRUTO DO SENSOR */
int valida_temperatura(char *temperatura)
{
    char *fim;
    int valor = strtol(temperatura, &fim, 10);

    if (*fim != '\0' || fim == temperatura || valor < 0 || valor > 1023)
    {
        return 0;
    }

    return 1;
}


/* VERIFICAR SE A LEITURA ESTÁ REPETIDA */
int repetir(int id, int instante, int valor, int total)
{
    for (int i = 0; i < total; i++)
    {
        if (id == registos[i].id &&
            instante == registos[i].instante &&
            valor == registos[i].valor)
        {
            return 1;
        }
    }

    return 0;
}


/* CONVERTER TEMPERATURA: recebe a ficha do sensor */
double converter(double valor, const struct cat_sensor *sensor)
{
    double temp;

    temp = (double)sensor->ganho * valor / 1023 + sensor->desvio;

    return temp;
}


/* CALCULAR MEDIA */
double calcular_media(double temperatura[], int contadores)
{
    double med = 0;
    double soma = 0;

    for (int i = 0; i < contadores; i++)
    {
        soma += temperatura[i];
    }

    med = soma / contadores;

    return med;
}


/* CALCULAR DESVIO-PADRÃO */
double calcular_dv(double temperatura[], int contadores)
{
    double somadequadrados = 0;
    double media;
    double desviopadrao;

    media = calcular_media(temperatura, contadores);

    for (int i = 0; i < contadores; i++)
    {
        somadequadrados += temperatura[i] * temperatura[i];
    }

    desviopadrao = sqrt(somadequadrados / contadores - media * media);

    return desviopadrao;
}


/* CALCULAR MINIMO */
double calcular_minimo(double temperatura[], int contadores)
{
    double min = temperatura[0];

    for (int i = 1; i < contadores; i++)
    {
        if (min > temperatura[i])
        {
            min = temperatura[i];
        }
    }

    return min;
}


/* CALCULAR MÁXIMO */
double calcular_maximo(double temperatura[], int contadores)
{
    double max = temperatura[0];

    for (int i = 1; i < contadores; i++)
    {
        if (max < temperatura[i])
        {
            max = temperatura[i];
        }
    }

    return max;
}


/* IMPRIMIR ESTATÍSTICA */
void imprime_dados(int contadores, double max, double min,
                   double media, double dv, int instante_min, int instante_max)
{
    printf("Nº de valores lidos: %d\n", contadores);
    printf("Temperatura máxima, ocorrido no intervalo %d: %.2f ºC\n",instante_max, max);
    printf("Temperatura mínima, ocorrido no intervalo %d: %.2f ºC\n",instante_min, min);
    printf("Temperatura média: %.2f ºC\n", media);
    printf("Desvio-padrão: %.2f\n", dv);
}


/* IMPRIMIR ESTATÍSTICA DE UM SENSOR */
void imprime_estatistica(int id)
{
    if (contadoreses[id] > 0)
    {
        printf("\nEstatísticas do sensor %s:\n", sensor[id].nome_sensor);

        double max = calcular_maximo(temperatura[id], contadoreses[id]);
        double min = calcular_minimo(temperatura[id], contadoreses[id]);
        double media = calcular_media(temperatura[id], contadoreses[id]);
        double dv = calcular_dv(temperatura[id], contadoreses[id]);

        int instante_max = 0;
        int instante_min = 0;

        /* Encontrar os instantes correspondentes ao máximo e ao mínimo */
        for (int i = 0; i < contadoreses[id]; i++)
        {
            if (temperatura[id][i] == max)
            {
                instante_max = instante_sensor[id][i];
                break;
            }
        }

        for (int i = 0; i < contadoreses[id]; i++)
        {
            if (temperatura[id][i] == min)
            {
                instante_min = instante_sensor[id][i];
                break;
            }
        }

        imprime_dados(contadoreses[id], max, min, media, dv,instante_min, instante_max);
    }
}


/* IMPRIMIR TODAS AS LEITURAS */
void imprime_registos(int total)
{
    printf("\nLeituras Registadas (Sensor instante: Valor -> Temperatura):\n\n");

    for (int i = 0; i < total; i++)
    {
        printf("%s %d: %d -> %.2f ºC\n",
               sensor[registos[i].id].nome_sensor,
               registos[i].instante,
               registos[i].valor,
               registos[i].temperatura);
    }
}


/* VALIDAR TODOS OS DADOS */
int validacao(char *item[], int numero_dados,
              int *id, int *instante, int *valor)
{
    /* Verificar número de argumentos */
    if (numero_dados < 3)
    {
        printf("Foram colocados dados insuficientes...\n");
        return 0;
    }

    if (numero_dados > 3)
    {
        printf("Foram colocados demasiados dados...\n");
        return 0;
    }

    /* Validar sensor */
    *id = validar_sensor(item[0]);

    if (*id == -1)
    {
        printf("Sensor desconhecido ou inválido.\n");
        return 0;
    }

    /* Verificar limite de leituras */
    if (contadoreses[*id] >= MAX_LEITURAS)
    {
        printf("Limite de leituras atingido para este sensor!\n");
        return 0;
    }

    /* Validar instante */
    *instante = valida_instante(item[1]);

    if (*instante == -1)
    {
        printf("Instante não reconhecido.\n");
        return 0;
    }

    /* Validar valor bruto do sensor */
    if (valida_temperatura(item[2]) == 0)
    {
        printf("Valor rejeitado! Deve ser um inteiro entre 0 e 1023.\n");
        return 0;
    }

    *valor = atoi(item[2]);

    /* Verificar se a temperatura calculada está na gama do sensor */
    double temperatura_convertida = converter(*valor, &sensor[*id]);

    if (temperatura_convertida < sensor[*id].temperatura_min ||
        temperatura_convertida > sensor[*id].temperatura_max)
    {
        printf("Valor fora da gama do sensor.\n");
        return 0;
    }

    return 1;
}