#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

// Constantes do programa
#define TIPOS_SENSOR 10
#define MAX_LEITURAS 20
#define MAX_CAMPOS 5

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

struct caract_sensor sensor[TIPOS_SENSOR]; //array de estruturas

int numero_sensores = 0;

struct leitura registos[TIPOS_SENSOR * MAX_LEITURAS]; //Guarda espaço para 200 leituras 
                                                      //ou seja 20 leituras de cada sensor (temos espaço para 10)

double temperatura[TIPOS_SENSOR][MAX_LEITURAS];
int instante_sensor[TIPOS_SENSOR][MAX_LEITURAS];
int contadoreses[TIPOS_SENSOR] = {0};
char *item[TIPOS_SENSOR];

// Declaração das funções 
//neste sprint a nossa função leituras já não é necessária pois o programa já não vai receber valores
//dados pelo utilizador mas sim apartir de um ficheiro que já tem os dados escritos
int ler_configuracao(void);
int abrir_ficheiro_leituras(FILE **f_out, char *ficheiro_arg);
int converter_valores(char *campos[], long valores[]);
void libertar_sensores(void);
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

int main(int argc, char *argv[]){ // O main passa a receber argumentos da linha de comandos: argc indica o número
                                  // de elementos passados (incluindo o nome do programa) e argv é o array de strings
                                  // com as palavras escritas no terminal.

    char valores[100];
    int total = 0;
    int leituras_validas = 0;

    // Carrega os sensores do ficheiro
    if (ler_configuracao() == 0)
    {
        return 1;
    }

    FILE *f_leituras = NULL;
    char *nome_arg = NULL;

    if (argc >= 2)
    {
        nome_arg = argv[1];
    }

    if (abrir_ficheiro_leituras(&f_leituras, nome_arg) == 0){

        libertar_sensores();
        return 1;
    }

    while (leituras_validas < MAX_LEITURAS)
    {
        // Lê uma linha agora apartir do ficheiro dado
        if (fgets(valores, sizeof(valores), f_leituras) == NULL){

            break;
        }

        valores[strcspn(valores, "\n")] = '\0';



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
                fclose(f_leituras);
                libertar_sensores();
                return 0;
            }
            break;
        }


        // Verifica se os dados recebidos são válidos
        // Se retorna 1 é válida, se retornar 2 está fora da gama ou seja conta para o limite),
        // se retornar 0 o sensor ou a linha são inválidos e não contam
        int estado = validacao(item, numero_dados,
                               &registos[total].id,
                               &registos[total].instante,
                               &registos[total].valor);

        if (estado == 0)
        {
            continue;
        }

        if (estado == 2)
        {
            leituras_validas++;
            continue; //tem de quebrar aqui porque se o valor está fora da gama não podemos fazer contas com ele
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
        leituras_validas++;
        total++;
    }

    imprime_registos(total);

    for (int i = 0; i < numero_sensores; i++)
    {
        imprime_estatistica(i);
    }

    fclose(f_leituras);
    libertar_sensores();
    return 0;
}

//--------------------------------------------------------------
//                         Funções
//---------------------------------------------------------------

int abrir_ficheiro_leituras(FILE **f_out, char *ficheiro_arg){ //aqui temos de meter dois asteriscos porque queremos mudar a variavel 
                                           //que está anunciada no main se metessemos só 1 estariamos a só dar
                                           //uma cópia e no main nao mudaria a variavel
    char nome_ficheiro[200];
    char cabecalho[200];
    FILE *f = NULL; //apenas serve para inicializar a variável f

    if (ficheiro_arg != NULL && ficheiro_arg[0] != '\0'){  //O ficheiro é indicado pelo utilizar quando ele 
                                                           //inicia o programa aqui verificamos se foi dado esse nome com sucesso
        f = fopen(ficheiro_arg, "r");
    }

    // Isto serve para o caso do nome do ficheiro não ser indicado na linha
    //  de comando, ou se o ficheiro indicado não existir, assim
    //  o programa reverte para o comportamento do v8_2, ou seja,
    //  pede o nome ao utilizador.

    while (f == NULL)
    {
        printf("Nome do ficheiro de dados:");
        if (fgets(nome_ficheiro, sizeof(nome_ficheiro), stdin) == NULL){

            return 0;
        }
        nome_ficheiro[strcspn(nome_ficheiro, "\n")] = '\0';

        f = fopen(nome_ficheiro, "r");
        if (f == NULL)
        {
            printf("Ficheiro não encontrado.\n");
        }
    }

    if (fgets(cabecalho, sizeof(cabecalho), f) == NULL) //se o ficheiro existir mas tiver vazio 
    {
        fprintf(stderr, "Ficheiro de dados vazio.\n");
        fclose(f);
        return 0;
    }

    cabecalho[strcspn(cabecalho, "\n")] = '\0';
    if (strcmp(cabecalho, "sensor,instante,valor") != 0)
    {
        fprintf(stderr, "Cabeçalho inválido no ficheiro de dados.\n");
        fclose(f);
        return 0;
    }

    *f_out = f;
    return 1;
}


// LER CONFIGURAÇÃO DOS SENSORES
int ler_configuracao(void){

    char linha[200];
    char *campos[MAX_CAMPOS];
    char *token;
    int numero_campos;

    FILE *f = fopen("sensores.csv", "r");

    // Caso o ficheiro nao exista dá erro
    if (f == NULL)
    {
        fprintf(stderr, "Não foi possível abrir o ficheiro sensores.csv .\n");
        return 0;
    }


    // Verifica a primeira linha do ficheiro (cabeçalho)
    if (fgets(linha, sizeof(linha), f) == NULL)
    {
        fprintf(stderr, "Ficheiro sensores.csv vazio.\n");
        fclose(f);
        return 0;
    }

    linha[strcspn(linha, "\n")] = '\0';

    if (strcmp(linha, "Nome,ganho,desvio,tMin,tMax") != 0)
    {
        fprintf(stderr, "Cabeçalho inválido no ficheiro sensores.csv.\n");
        fclose(f);
        return 0;
    }


    while (fgets(linha, sizeof(linha), f) != NULL)
    {
        // Substitui o enter, \n, do fim da linha por um \0
        linha[strcspn(linha, "\n")] = '\0';

        // Ignora linhas vazias
        if (linha[0] == '\0')
        {
            continue;
        }


        // Ignora sensores para além do décimo
        if (numero_sensores >= TIPOS_SENSOR)
        {
            continue;
        }


        // Separa os diferentes campos por uma vírgula
        numero_campos = 0;
        token = strtok(linha, ",");

        while (token != NULL && numero_campos < MAX_CAMPOS)
        {
            campos[numero_campos] = token;
            numero_campos++;

            token = strtok(NULL, ",");
        }

        // Verifica se existem exatamente cinco campos (retorna 0 se tiver menos ou mais do que 5)
        if (numero_campos != MAX_CAMPOS || token != NULL)
        {
            fprintf(stderr, "Linha inválida no ficheiro de sensores.\n");
            continue;
        }

        // Verifica se o nome do sensor está vazio 
        if (campos[0][0] == '\0') //utiliza-se aqui um array bidimensional para aceder ao primeiro caracter do primeiro campo 
        {
            fprintf(stderr, "Nome do sensor inválido.\n");
            continue;
        }


        long valores[4]; // Guarda os valores convertidos dos diferentes campos

        if (converter_valores(campos, valores) == 0)
        {
            continue;
        }

        // Verificar se a temperatura mínima é inferior ou igual à máxima
        if (valores[2] > valores[3])
        {
            fprintf(stderr, "Intervalo de temperaturas inválido.\n");
            continue;
        }


        // Guardar o nome do sensor
        char *nome_copia = malloc(strlen(campos[0]) + 1);

        if (nome_copia == NULL)
        {
            fprintf(stderr, "Não foi possível reservar memória para o nome do sensor.\n");
            continue;
        }

        strcpy(nome_copia, campos[0]);


        sensor[numero_sensores].nome_sensor = nome_copia;
        sensor[numero_sensores].ganho = (int)valores[0];
        sensor[numero_sensores].desvio = (int)valores[1];
        sensor[numero_sensores].temperatura_min = (int)valores[2];
        sensor[numero_sensores].temperatura_max = (int)valores[3];

        numero_sensores++;
    }

    fclose(f);

    if (numero_sensores == 0)
    {
        fprintf(stderr, "O ficheiro não contém sensores.\n");
        return 0;
    }

    return 1;
}


// Converte os campos numéricos para long e valida cada um deles
int converter_valores(char *campos[], long valores[]){

    char *fim_numero;

    for (int i = 1; i < MAX_CAMPOS; i++)
    {
        valores[i - 1] = strtol(campos[i], &fim_numero, 10);

        if (fim_numero == campos[i] || *fim_numero != '\0')
        {
            if (i == 1) { fprintf(stderr, "Ganho inválido no ficheiro.\n");}
            if (i == 2) { fprintf(stderr, "Desvio inválido no ficheiro.\n");}
            if (i == 3) { fprintf(stderr, "Temperatura mínima inválida no ficheiro.\n");}
            if (i == 4) { fprintf(stderr, "Temperatura máxima inválida no ficheiro.\n");}
            return 0;
        }
    }

    return 1;
}

// Liberta a memória dos nomes dos sensores (isto usa-se por causa do malloc)
void libertar_sensores(void){

    for (int i = 0; i < numero_sensores; i++)
    {
        free(sensor[i].nome_sensor);
        sensor[i].nome_sensor = NULL;
    }
}


// Verifica se o utilizador escreveu FIM para acabar de introduzir dados
int fim(char *dados){

    if (dados != NULL && strcmp(dados, "FIM") == 0){
        
        printf("\nRecolha de dados terminada.\n");
        return 0;
    }

    return 1;
}

// Separa os diferentes elementos da linha 
int recolha(char valores[], char *item[]){

    int i = 0;
    char *token = strtok(valores, ","); //aqui é necessário mudar o delimitador porque nos ficheiros
                                        //os valores estão separados por vírgulas e não por espaços

    while (token != NULL){

        if (i < 3){

            item[i] = token;
        }

        i++;
        token = strtok(NULL, ",");
    }

    return i;
}

// Valida se o sensor existe: devolve a posição ou -1 se não encontrar
int validar_sensor(char *nome){

    for (int i = 0; i < numero_sensores; i++){

        if (strcmp(nome, sensor[i].nome_sensor) == 0){

            return i;
        }
    }

    return -1;
}

// Valida o instante: devolve o instante ou -1 se for inválido 
int valida_instante(char *instante){

    char *fim;
    int inst = strtol(instante, &fim, 10);

    if (*fim != '\0' || fim == instante || inst < 0){

        return -1;
    }

    return inst;
}

// Valida o valor dado pelo utilizador primeiro convertendo-o de string para numero
int valida_temperatura(char *temperatura){

    char *fim;
    int valor = strtol(temperatura, &fim, 10);

    if (*fim != '\0' || fim == temperatura || valor < 0 || valor > 1023){

        return 0;
    }

    return 1;
}

// Verifica se a leitura dada já foi dada, ou seja, se é repetida
int repetir(int id, int instante, int valor, int total){

    for (int i = 0; i < total; i++){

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
double converter(double valor, const struct caract_sensor *sensor){

    double temp;

    temp = (double)sensor->ganho * valor / 1023 + sensor->desvio;
    return temp;
}

// Calcula a media das temperaturas
double calcular_media(double temperatura[], int contadores){

    double med = 0;
    double soma = 0;

    for (int i = 0; i < contadores; i++){

        soma += temperatura[i];
    }

    med = soma / contadores;
    return med;
}

// Calcula o desvio padrao
double calcular_dv(double temperatura[], int contadores){

    double somadequadrados = 0;
    double media;
    double desviopadrao;

    media = calcular_media(temperatura, contadores);

    for (int i = 0; i < contadores; i++){

        somadequadrados += temperatura[i] * temperatura[i];
    }

    desviopadrao = sqrt(somadequadrados / contadores - media * media);
    return desviopadrao;
}

// Calcula qual foi a temperatura minima
double calcular_minimo(double temperatura[], int contadores){

    double min = temperatura[0];

    for (int i = 1; i < contadores; i++){

        if (min > temperatura[i]){
            min = temperatura[i];
        }
    }

    return min;
}

// Calcula qual foi a temperatura maxima
double calcular_maximo(double temperatura[], int contadores){

    double max = temperatura[0];

    for (int i = 1; i < contadores; i++){

        if (max < temperatura[i]){
            max = temperatura[i];
        }
    }

    return max;
}

// Imprime a lista da estatística
void imprime_dados(int contadores, double max, double min, double media, double dv, int instante_min, int instante_max){

    printf("Nº de valores lidos: %d\n", contadores);
    printf("Temperatura máxima, ocorrido no intervalo %d: %.2f ºC\n", instante_max, max);
    printf("Temperatura mínima, ocorrido no intervalo %d: %.2f ºC\n", instante_min, min);
    printf("Temperatura média: %.2f ºC\n", media);
    printf("Desvio-padrão: %.2f\n", dv);
}

// Imprime a estatistica de cada sensor em separado
void imprime_estatistica(int id){

    if (contadoreses[id] > 0){

        printf("\nEstatísticas do sensor %s:\n", sensor[id].nome_sensor);

        double max = calcular_maximo(temperatura[id], contadoreses[id]);
        double min = calcular_minimo(temperatura[id], contadoreses[id]);
        double media = calcular_media(temperatura[id], contadoreses[id]);
        double dv = calcular_dv(temperatura[id], contadoreses[id]);

        int instante_max = 0;
        int instante_min = 0;

        /* Encontrar os instantes correspondentes ao máximo e ao mínimo */
        for (int i = 0; i < contadoreses[id]; i++){
            if (temperatura[id][i] == max){
                instante_max = instante_sensor[id][i];
                break;
            }
        }

        for (int i = 0; i < contadoreses[id]; i++){
            if (temperatura[id][i] == min){
                instante_min = instante_sensor[id][i];
                break;
            }
        }

        imprime_dados(contadoreses[id], max, min, media, dv, instante_min, instante_max);
    }
}

// Imprime todas as leituras efetuadas independentemente do sensor
void imprime_registos(int total){

    printf("\nLeituras Registadas (Sensor instante: Valor -> Temperatura):\n\n");

    for (int i = 0; i < total; i++){
        printf("%s %d: %d -> %.2f ºC\n",
               sensor[registos[i].id].nome_sensor,
               registos[i].instante,
               registos[i].valor,
               registos[i].temperatura);
    }
}

// valida vários dados diferentes
int validacao(char *item[], int numero_dados, int *id, int *instante, int *valor){

    // Valida o sensor chamando a funcao validar_sensor
    *id = validar_sensor(item[0]);

    if (*id == -1){
        printf("Sensor desconhecido ou inválido. Deverá ser TEMP1, TEMP2 ou TEMP3.\n");
        return 0;
    }

    // Verifica o número de argumentos dados
    if (numero_dados < 3){
        printf("Foram colocados dados insuficientes...\n");
        return 0;
    }

    if (numero_dados > 3){
        printf("Foram colocados demasiados dados...\n");
        return 0;
    }

    // Validar o instante dado pelo utilizador
    *instante = valida_instante(item[1]);

    if (*instante == -1){
        printf("Instante não reconhecido.\n");
        return 0;
    }

    // Valida o valor dado pelo utilizador do sensor
    if (valida_temperatura(item[2]) == 0){
        printf("Valor rejeitado! Deve ser um inteiro entre 0 e 1023.\n");
        return 0;
    }

    // Verifica o limite de leituras que é possivel dar para cada sensor
    if (contadoreses[*id] >= MAX_LEITURAS){
        printf("Limite de leituras atingido para este sensor!\n");
        return 0;
    }


    *valor = atoi(item[2]);

    // Verifica se a temperatura calculada está na gama do sensor
    double temperatura_convertida = converter(*valor, &sensor[*id]);

    if (temperatura_convertida < sensor[*id].temperatura_min ||
        temperatura_convertida > sensor[*id].temperatura_max)
    {
        printf("Valor fora da gama do sensor.\n");
        return 2;
    }
    else{
        printf("[%s]: %.2f (t=%d)\n",item[0], temperatura_convertida, *instante);
    }

    return 1;
}
