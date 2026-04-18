#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

typedef struct {
    char nome[50];
    int endereco;
} Rotulo;

void remover_espacos(char *string) {
    string[strcspn(string, "\n")] = 0;
}

void remover_comentario(char *linha) {
    char *p = strchr(linha, '#');
    if (p) *p = '\0';
}

int linha_vazia(char *string) {
    for (int i = 0; string[i]; i++)
        if (!isspace(string[i])) return 0;
    return 1;
}

void registrar_para_binario(char *registrador, char *saida) {
    int numero = atoi(registrador + 1);
    for (int i = 4; i >= 0; i--)
        saida[4 - i] = ((numero >> i) & 1) + '0';
    saida[5] = '\0';
}

int analisar_imediato(char *string, int *valor) {
    if (strncmp(string, "0x", 2) == 0)
        return sscanf(string, "%x", valor);
    if (strncmp(string, "0b", 2) == 0) {
        *valor = 0;
        for (int i = 2; string[i]; i++) {
            if (string[i] != '0' && string[i] != '1') return 0;
            *valor = (*valor << 1) | (string[i] - '0');
        }
        return 1;
    }
    return sscanf(string, "%d", valor);
}

void numero_para_binario(int numero, int bits, char *saida) {
    unsigned int mascara = (1 << bits) - 1;
    unsigned int n = (unsigned int)numero & mascara;
    for (int i = bits - 1; i >= 0; i--)
        saida[bits - 1 - i] = ((n >> i) & 1) + '0';
    saida[bits] = '\0';
}

void tipo_R(char *f7, char *f3, char *op,
            char *rd, char *rs1, char *rs2, char *saida) {
    char b_rd[6], b_rs1[6], b_rs2[6];
    registrar_para_binario(rd, b_rd);
    registrar_para_binario(rs1, b_rs1);
    registrar_para_binario(rs2, b_rs2);
    sprintf(saida, "%s%s%s%s%s%s", f7, b_rs2, b_rs1, f3, b_rd, op);
}

void tipo_I(char *f3, char *op,
            char *rd, char *rs1, int imediato, char *saida) {
    char b_rd[6], b_rs1[6], b_imediato[13];
    registrar_para_binario(rd, b_rd);
    registrar_para_binario(rs1, b_rs1);
    numero_para_binario(imediato, 12, b_imediato);
    sprintf(saida, "%s%s%s%s%s", b_imediato, b_rs1, f3, b_rd, op);
}

void tipo_S(char *f3, char *op,
            char *rs1, char *rs2, int imediato, char *saida) {
    char b_rs1[6], b_rs2[6], b_imediato[13];
    registrar_para_binario(rs1, b_rs1);
    registrar_para_binario(rs2, b_rs2);
    numero_para_binario(imediato, 12, b_imediato);

    char imediato1[8], imediato2[6];
    strncpy(imediato1, b_imediato, 7);
    imediato1[7] = '\0';
    strcpy(imediato2, b_imediato + 7);

    sprintf(saida, "%s%s%s%s%s%s", imediato1, b_rs2, b_rs1, f3, imediato2, op);
}

void tipo_B(char *f3, char *op,
            char *rs1, char *rs2, int imediato, char *saida) {
    char b_rs1[6], b_rs2[6], b_imediato[14];
    registrar_para_binario(rs1, b_rs1);
    registrar_para_binario(rs2, b_rs2);
    numero_para_binario(imediato, 13, b_imediato);

    sprintf(saida, "%c%.6s%s%s%s%.4s%c%s",
            b_imediato[0], b_imediato+2, b_rs2, b_rs1,
            f3, b_imediato+8, b_imediato[1], op);
}


int encontrar_rotulo(char *nome, Rotulo *rotulos, int quantidade_rotulos) {
    for (int i = 0; i < quantidade_rotulos; i++)
        if (strcmp(rotulos[i].nome, nome) == 0)
            return rotulos[i].endereco;
    return -1;
}

int montar_instrucao(char *linha, int pc, char *binario, Rotulo *rotulos, int quantidade_rotulos) {
    char op[10], a[10], b[10], c[10], imediato_str[20];
    int imediato;
    if (sscanf(linha, "%s", op) != 1) return 0;

    if (!strcmp(op, "sub")) { 
        sscanf(linha, "%s %s %s %s", op, a, b, c); 
        tipo_R("0100000","000","0110011",a,b,c,binario); 

    } else if (!strcmp(op, "or")) { 
        sscanf(linha, "%s %s %s %s", op, a, b, c); 
        tipo_R("0000000","110","0110011",a,b,c,binario); 

    }else if (!strcmp(op, "srl")) { 
        sscanf(linha, "%s %s %s %s", op, a, b, c); 
        tipo_R("0000000","101","0110011",a,b,c,binario); 

    } else if (!strcmp(op, "add")) { 
        sscanf(linha, "%s %s %s %s", op, a, b, c); 
        tipo_R("0000000","000","0110011",a,b,c,binario); 

    } else if (!strcmp(op, "xor")) { 
        sscanf(linha, "%s %s %s %s", op, a, b, c); 
        tipo_R("0000000","100","0110011",a,b,c,binario); 

    } else if (!strcmp(op, "andi")) { 
        sscanf(linha, "%s %s %s %s", op, a, b, imediato_str); 
        analisar_imediato(imediato_str, &imediato); 
        tipo_I("111","0010011",a,b,imediato,binario); 

    } else if (!strcmp(op, "ori")) {
        sscanf(linha, "%s %s %s %s", op, a, b, imediato_str); 
        analisar_imediato(imediato_str, &imediato); 
        tipo_I("110","0010011",a,b,imediato,binario); 

    } else if (!strcmp(op, "lh")) { 
        sscanf(linha, "%s %s %[^(\n](%[^)])", op, a, imediato_str, b); 
        analisar_imediato(imediato_str, &imediato); 
        tipo_I("001","0000011",a,b,imediato,binario); 

    } else if (!strcmp(op, "lw")) { 
        sscanf(linha, "%s %s %[^(\n](%[^)])", op, a, imediato_str, b); 
        analisar_imediato(imediato_str, &imediato); 
        tipo_I("010","0000011",a,b,imediato,binario);
    
    } else if (!strcmp(op, "sh")) { 
        sscanf(linha, "%s %s %[^(\n](%[^)])", op, a, imediato_str, b); 
        analisar_imediato(imediato_str, &imediato); 
        tipo_S("001","0100011",b,a,imediato,binario); 

    } else if (!strcmp(op, "sw")) { 
        sscanf(linha, "%s %s %[^(\n](%[^)])", op, a, imediato_str, b); 
        analisar_imediato(imediato_str, &imediato); 
        tipo_S("010","0100011",b,a,imediato,binario); 

    } else if (!strcmp(op, "beq") || !strcmp(op, "bne")) {
        char destino[50];
        sscanf(linha, "%s %s %s %s", op, a, b, destino);

        int deslocamento;
        if (isdigit(destino[0]) || (destino[0] == '-' && isdigit(destino[1]))) {
            analisar_imediato(destino, &deslocamento);
        } else {
            int endereco = encontrar_rotulo(destino, rotulos, quantidade_rotulos);
            if (endereco < 0) return 0;
            deslocamento = (endereco - pc);
        }
        if (!strcmp(op, "beq"))
            tipo_B("000","1100011",a,b,deslocamento,binario);
        else
            tipo_B("001","1100011",a,b,deslocamento,binario);

    } else {
        return 0;
    }
    return 1;
}

int main(int argc, char *argv[]) {
    int maximo_linhas = 1000;
    int maximo_rotulos = 200;

    if (argc < 2) return 1;

    FILE *entrada = fopen(argv[1], "r");
    if (!entrada) return 1;

    FILE *saida = NULL;
    if (argc == 4 && strcmp(argv[2], "-o") == 0)
        saida = fopen(argv[3], "w");

    Rotulo rotulos[maximo_rotulos];
    int quantidade_rotulos = 0;

    char linhas[maximo_linhas][100];
    int contador = 0;

    while (fgets(linhas[contador], 100, entrada)) {
        remover_espacos(linhas[contador]);
        remover_comentario(linhas[contador]);

        if (linha_vazia(linhas[contador])) continue;

        if (strchr(linhas[contador], ':')) {
            char nome[50];
            sscanf(linhas[contador], "%[^:]", nome);
            strcpy(rotulos[quantidade_rotulos].nome, nome);
            rotulos[quantidade_rotulos].endereco = contador * 4;
            quantidade_rotulos++;
            continue;
        }

        contador++;
    }
    fclose(entrada);

    for (int i = 0; i < contador; i++) {
        char binario[33];

        if (montar_instrucao(linhas[i], i*4, binario, rotulos, quantidade_rotulos)) {
            if (saida)
                fprintf(saida, "%s\n", binario);
            else
                printf("%s\n", binario);
        }
    }

    if (saida) fclose(saida);

    return 0;
}