#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

// Constantes do programa
#define TIPOS_SENSOR 3
#define MAX_LEITURAS 20
#define MAX_AMOSTRAS 30

// ----------------------------------
//             ESTRUTURAS
//------------------------------------
struct leitura
{
    int id;
    int instante;
    int valor;
    double temperatura;
};

struct caract_sensor
{
    char *nome_sensor;
    int ganho;
    int desvio;
    int temperatura_min;
    int temperatura_max;
};

struct caract_sensor sensor[] =
{
    {"TEMP1", 260, -20, -10, 190},
    {"TEMP2", 250, -15, 0, 150},
    {"TEMP3", 240, -10, -10, 100}
};

struct leitura registos[MAX_AMOSTRAS];

double temperatura[TIPOS_SENSOR][MAX_LEITURAS];
int instante_sensor[TIPOS_SENSOR][MAX_LEITURAS];
int contadoreses[TIPOS_SENSOR] = {0};
char *item[TIPOS_SENSOR];

// Declaração das funções 
int leituras(char valores[]);
int fim(char *dados);
int recolha(char valores[], char *item[]);
int validar_sensor(char *nome);
int valida_instante(char *instante);
int valida_temperatura(char *temperatura);
int repetir(int id, int instante, int valor, int total);
double converter(double valor, const struct caract_sensor *sensor);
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

    while (total < MAX_AMOSTRAS)
    {
        // Lê uma linha
        if (leituras(valores) == 0)
        {
            break;
        }

        // Separa os elementos da linha 
        int numero_dados = recolha(valores, item);

        // Ignora linhas vazias 
        if (numero_dados == 0)
        {
            continue;
        }

        // Verifica se o utilizador escreveu FIM e se o escreveu logo no primeiro registo de valores
        if (numero_dados == 1 && fim(item[0]) == 0)
        {
            if (total == 0)
            {
                return 0;
            }
            break;
        }

        // Verifica se os dados recebidos são válidos
        if (validacao(item, numero_dados,
                      &registos[total].id,
                      &registos[total].instante,
                      &registos[total].valor) == 0)
        {
            continue;
        }

        // Verifica se a leitura feita é repetida
        if (repetir(registos[total].id, registos[total].instante, registos[total].valor, total) == 1)
        {
            printf("Linha repetida!\n");
            continue;
        }

        registos[total].temperatura = converter(registos[total].valor, &sensor[registos[total].id]);

        // Guarda a temperatura na posição do sensor 
        int posicao = contadoreses[registos[total].id];

        temperatura[registos[total].id][posicao] = registos[total].temperatura;

        instante_sensor[registos[total].id][posicao] = registos[total].instante;

        contadoreses[registos[total].id]++;
        total++;
    }

    imprime_registos(total);

    for (int i = 0; i < TIPOS_SENSOR; i++)
    {
        imprime_estatistica(i);
    }

    return 0;
}

//--------------------------------------------------------------
//                         Funções
//---------------------------------------------------------------

// Recebe os valores dados pelo utilizador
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


// Verifica se o utilizador escreveu FIM para acabar de introduzir dados
int fim(char *dados)
{
    if (dados != NULL && strcmp(dados, "FIM") == 0)
    {
        printf("\nRecolha de dados terminada.\n");
        return 0;
    }

    return 1;
}

// Separa os diferentes elementos da linha 
int recolha(char valores[], char *item[])
{
    int i = 0;
    char *token = strtok(valores, " \t\r\n");

    while (token != NULL)
    {
        if (i < 3)
        {
            item[i] = token;
        }

        i++;
        token = strtok(NULL, " \t\r\n");
    }

    return i;
}

// Valida se o sensor existe: devolve a posição ou -1 se não encontrar
int validar_sensor(char *nome)
{
    for (int i = 0; i < TIPOS_SENSOR; i++)
    {
        if (strcmp(nome, sensor[i].nome_sensor) == 0)
        {
            return i;
        }
    }

    return -1;
}

// Valida o instante: devolve o instante ou -1 se for inválido 
int valida_instante(char *instante)
{
    char *fim;
    long inst = strtol(instante, &fim, 10);

    if (*fim != '\0' || fim == instante || inst < 0 || inst > 2147483647L)
    {
        return -1;
    }

    return (int)inst;
}

// Valida o valor dado pelo utilizador primeiro convertendo-o de string para numero
int valida_temperatura(char *temperatura)
{
    char *fim;
    long valor = strtol(temperatura, &fim, 10);

    if (*fim != '\0' || fim == temperatura || valor < 0 || valor > 1023)
    {
        return 0;
    }

    return 1;
}

// Verifica se a leitura dada já foi dada, ou seja, se é repetida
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

//Converte o valor dado pelo utilizador em temperatura
double converter(double valor, const struct caract_sensor *sensor)
{
    double temp;

    temp = (double)sensor->ganho * valor / 1023 + sensor->desvio;
    return temp;
}

// Calcula a media das temperaturas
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

// Calcula o desvio padrao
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

// Calcula qual foi a temperatura minima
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

// Calcula qual foi a temperatura maxima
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

// Imprime a lista da estatística
void imprime_dados(int contadores, double max, double min, double media, double dv, int instante_min, int instante_max)
{
    printf("Nº de valores lidos: %d\n", contadores);
    printf("Temperatura máxima, ocorrido no intervalo %d: %.2f ºC\n", instante_max, max);
    printf("Temperatura mínima, ocorrido no intervalo %d: %.2f ºC\n", instante_min, min);
    printf("Temperatura média: %.2f ºC\n", media);
    printf("Desvio-padrão: %.2f\n", dv);
}

// Imprime a estatistica de cada sensor em separado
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

        imprime_dados(contadoreses[id], max, min, media, dv, instante_min, instante_max);
    }
}

// Imprime todas as leituras efetuadas independentemente do sensor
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

// valida vários dados diferentes
int validacao(char *item[], int numero_dados, int *id, int *instante, int *valor)
{
    // Verifica o número de argumentos dados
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

    // Valida o sensor chamando a funcao validar_sensor
    *id = validar_sensor(item[0]);

    if (*id == -1)
    {
        printf("Sensor desconhecido ou inválido. Deverá ser TEMP1, TEMP2 ou TEMP3.\n");
        return 0;
    }

    // Verifica o limite de leituras que é possivel dar para cada sensor
    if (contadoreses[*id] >= MAX_LEITURAS)
    {
        printf("Limite de leituras atingido para este sensor!\n");
        return 0;
    }

    // Validar o instante dado pelo utilizador
    *instante = valida_instante(item[1]);

    if (*instante == -1)
    {
        printf("Instante não reconhecido.\n");
        return 0;
    }

    // Valida o valor dado pelo utilizador do sensor
    if (valida_temperatura(item[2]) == 0)
    {
        printf("Valor rejeitado! Deve ser um inteiro entre 0 e 1023.\n");
        return 0;
    }

    *valor = atoi(item[2]);

    // Verifica se a temperatura calculada está na gama do sensor
    double temperatura_convertida = converter(*valor, &sensor[*id]);

    if (temperatura_convertida < sensor[*id].temperatura_min ||
        temperatura_convertida > sensor[*id].temperatura_max)
    {
        printf("Valor fora da gama do sensor.\n");
        return 0;
    }
    else{
        printf("%.2f\n", temperatura_convertida);
    }

    return 1;
}
