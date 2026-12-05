#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#define TIPOS_SENSOR 3
#define MAX_LEITURAS 20
#define MAX_AMOSTRAS 30

/* ----------------------------------
             ESTRUTURAS
------------------------------------*/
struct leitura
{
     int sensor;
     int instante;
     int valor;
     double temperatura;
};

struct dados
{
     int sensor;
     int instante;
     int valor;
     double temperatura_convertida;
};

char *nome_sensor[] = {"TEMP1", "TEMP2", "TEMP3"};

int ganho[] = {260, 250, 240};
int desvio[] = {-20, -15, -10};

struct leitura registos[MAX_AMOSTRAS];

double temperatura[TIPOS_SENSOR][MAX_LEITURAS];
int instante_sensor[TIPOS_SENSOR][MAX_LEITURAS];
int contadoreses[TIPOS_SENSOR] = {0};
char *item[TIPOS_SENSOR];

// Declaração das funcoes 
    int leituras(char valores[]);
    int fim( char *dados);
    int recolha(char valores[], char *item[]);
    int validar_sensor(char *nome);
    int valida_instante(char *instante);
    int valida_temperatura(char *temperatura);
    int repetir(int sensor, int instante, int valor, int total);
    double converter(double valor, int sensor);
    double calcular_media(double temperatura[], int contadores); 
    double calcular_dv(double temperatura[], int contadores);
    double calcular_minimo(double temperatura[], int contadores);
    double calcular_maximo(double temperatura[], int contadores);
    void imprime_dados(int contadores, double max, double min, double media, double dv, int instante_max, int instante_min);
    void imprime_estatistica(int sensor);
    void imprime_registos(int total);
    int validacao( char *item[], int numero_dados, int *sensor, int *instante, int *valor);

int main (void)
{    
     char valores[100];
     int total = 0;

     struct dados entrada;
    
     while( total < MAX_AMOSTRAS)
    {
        //ler uma linha
        if(leituras(valores) == 0)
        {
            break;
        }

        // Separar os elementos da linha
        int numero_dados = recolha(valores, item);
        // ignorar linhas vazias
        if(numero_dados == 0)
        {
            continue;
        }
        // verificar se o utilizador escreveu FIM
        if(numero_dados == 1 && fim(item[0]) == 0)
        {
            break;
        }
        //Validar os dados
        if(validacao(item, numero_dados, &entrada.sensor, &entrada.instante, &entrada.valor) == 0)
        {
            continue;
        }
        //verificar se a leitura esta repetida
        if(repetir(entrada.sensor, entrada.instante, entrada.valor, total) == 1)
        {
            continue;
        }
        //Converter o valor bruto em temperatura
        entrada.temperatura_convertida = converter(entrada.valor, entrada.sensor);

        //Guardar a temperatura na posição do sensor
        int posicao = contadoreses[entrada.sensor];

        temperatura[entrada.sensor][posicao] = entrada.temperatura_convertida;
        instante_sensor[entrada.sensor][posicao] = entrada.instante;

         //Guardar a informação das leituras
         registos[total].sensor = entrada.sensor;
         registos[total].instante = entrada.instante;
         registos[total].valor = entrada.valor;
         registos[total].temperatura = entrada.temperatura_convertida;

        // Atualizar contadores
        contadoreses[entrada.sensor]++;
        total++;

    }
imprime_registos(total);

for (int i = 0; i < TIPOS_SENSOR; i++)
{
    imprime_estatistica(i);
}

return 0;
}

/*--------------------------------------------------------------
                          Funções
---------------------------------------------------------------*/

// LER UMA LINHA
int leituras(char valores[])
{
     printf("Insira os dados no formato [sensor instante valor]: ");
     if (fgets(valores, 100 , stdin) == NULL)
         {
            return 0;
         }

     valores[strcspn(valores, "\n")] = '\0';

    return 1;
} 

// VERIFICAR FIM

 int fim( char *dados)
 {
     if (dados != NULL && strcmp(dados, "FIM") == 0)
          {
             printf("recolha de dados terminada\n");
             return 0;
          }
    return 1;
}

// SEPARAR ELEMENTOS DA LINHA 
int recolha(char valores[], char *item[])
{
    int i = 0;

    char *token = strtok(valores, " ");
    while (token != NULL && i < TIPOS_SENSOR)
    {
        item[i] = token;
        i++;

        token = strtok(NULL, " ");
    }
    return i;
}

 // VALIDAR SENSOR
 int validar_sensor(char *nome)
 {
     for (int i = 0; i < TIPOS_SENSOR; i++)
     {
        if (strcmp(nome, nome_sensor[i]) == 0)
            {
                 return i;
            }
     }

    printf("Sensor desconhecido ou inválido. Deverá ser TEMP1, TEMP2 ou TEMP3.\n");

    return -1;
 }

// VALIDAR INSTANTE
int valida_instante(char *instante)
 {
    char *fim;
    int inst = strtol(instante, &fim, 10);

    if (*fim != '\0' || fim == instante || inst < 0 )
        {
            printf("Instante não reconhecido.\n");
            return -1;
        }

        return inst;
 }

 // VALIDAR VALOR BRUTO DO SENSOR 
 int valida_temperatura(char *temperatura)
 {
     char *fim;
     int valor = strtol(temperatura, &fim, 10);

        if (*fim != '\0' || fim == temperatura ||
         valor < 0 || valor > 1023)
        {
            printf("Valor rejeitado! Deve ser um inteiro entre 0 e 1023.\n");
            return 0;
        }

        return 1;
 }

// VERIFICAR SE A LEITURA ESTÁ REPETIDA
int repetir(int sensor, int instante, int valor, int total)
{
     for (int i = 0; i < total; i++)
     {
         if (sensor == registos[i].sensor && 
             instante == registos[i].instante && 
             valor == registos[i].valor)
        {
            printf("Linha repetida!\n");
             return 1;
        }
     }
    return 0;   
 }

 // CONVERTER TEMPERATURA
double converter(double valor, int sensor)
 {
     double temp;

    temp = (double)ganho[sensor] * valor / 1023 + desvio[sensor];
    return temp;
}

// CALCULAR MEDIA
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

// CALCULAR DESVIO-PADRÃO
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

// CALCULAR MINIMO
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

 // CALCULAR MÁXIMO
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
  // IMPRIMIR ESTATÍSTICA
void imprime_dados(int contadores, double max, double min, double media, double dv, int instante_min, int instante_max)
{
    printf("Nº de valores lidos: %d\n", contadores);
    printf("Temperatura máxima, ocorrido no intervalo %d: %.2f ºC\n", instante_max, max);                     
    printf("Temperatura mínima, ocorrido no intervalo %d: %.2f ºC\n", instante_min, min);
    printf("Temperatura média: %.2f ºC\n", media);
    printf("Desvio-padrão: %.2f\n", dv);
 }

 // IMPRIMIR ESTATÍSTICA DE UM SENSOR
 void imprime_estatistica(int sensor)
{
    if (contadoreses[sensor] > 0)
     {
        printf("\nEstatísticas do sensor %s:\n", nome_sensor[sensor]);

         double max = calcular_maximo(temperatura[sensor], contadoreses[sensor]);
         double min = calcular_minimo(temperatura[sensor], contadoreses[sensor]);
         double media = calcular_media(temperatura[sensor], contadoreses[sensor]);
         double dv = calcular_dv(temperatura[sensor], contadoreses[sensor]);

         int instante_max = 0;
         int instante_min = 0;

         // Encontar os instantes correspondentes ao máximo e ao mínimo
         for (int i = 0; i < contadoreses[sensor]; i++)
         {
            if(temperatura[sensor][i] == max)
            {
                instante_max = instante_sensor[sensor][i];
                break;
            }
         }
         
         for (int i = 0; i < contadoreses[sensor]; i++)
         {
            if(temperatura[sensor][i] == min)
            {
                instante_min = instante_sensor[sensor][i];
                break;
            }
         }
    
          imprime_dados(contadoreses[sensor], max, min, media, dv, instante_min, instante_max);
     }
}

// IMPRIMIR TODAS AS LEITURAS
void imprime_registos(int total)
{
    printf("\nLeituras Registadas (Sensor instante: Valor -> Temperatura):\n\n");

    for (int i = 0; i < total; i++)
     {
        printf("%s %d: %d -> %.2f ºC\n",
        nome_sensor[registos[i].sensor],
        registos[i].instante,
        registos[i].valor,
        registos[i].temperatura);
     }
}

// VALIDAR TODOS OS DADOS
int validacao( char *item[], int numero_dados, int *sensor, int *instante, int *valor)
{
        // Verificar número de argumentos
        if (numero_dados < 3)
        {
            printf("Foram colocados dados insuficientes...\n");
            return 0;
        }
        else if (numero_dados > 3)
        {
            printf("Foram colocados demasiados dados...\n");
            return 0;;
        }

        // validar sensor
        *sensor = validar_sensor(item[0]);

        if (*sensor == -1)
        {
            return 0;
        }

        // Validar instante
        *instante = valida_instante(item[1]);

        if (*instante == -1)
        {
            return 0;
        }

        // Validar valor bruto do sensor
        if (valida_temperatura(item[2]) == 0)
        {
            return 0;
        }

        *valor = atoi(item[2]);

        // Verificar limite de leituras
        if (contadoreses[*sensor] >= MAX_LEITURAS)
        {
            printf("Limite de leituras atingido para %s!\n",
                   nome_sensor[*sensor]);
            return 0;
        }
        return 1;
}
        

