#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

const maxInstructions = 1000;
const maxLength = 256;
const memory = 0x00400000;

int codigo[] = {79, 108, 97, 44, 32, 117, 115, 101, 105, 32, 73, 65};

typedef struct {
    char label[50];
    int address;
} Label;

typedef struct {
    char instruction[10];
    char operands[100];
    char label[50];
} Instruction;

Label labels[maxInstructions];
int labelCount = 0;
Instruction instructions[maxInstructions];
int instrCount = 0;

void trim(char *str) {
    int i = 0, j = 0;
    while (space(str[i])) i++;
    while (str[i]) {
        if (!space(str[i]) || !space(str[i+1])) {
            str[j++] = str[i];
        }
        i++;
    }
    str[j] = '\0';
    while (j > 0 && space(str[j-1])) str[--j] = '\0';
}

int getRegistor(const char *reg) {
    if (strcmp(reg, "$zero") == 0 || strcmp(reg, "$0") == 0) return 0;
    if (strcmp(reg, "$at") == 0 || strcmp(reg, "$1") == 0) return 1;
    if (strcmp(reg, "$v0") == 0 || strcmp(reg, "$2") == 0) return 2;
    if (strcmp(reg, "$v1") == 0 || strcmp(reg, "$3") == 0) return 3;
    if (strcmp(reg, "$a0") == 0 || strcmp(reg, "$4") == 0) return 4;
    if (strcmp(reg, "$a1") == 0 || strcmp(reg, "$5") == 0) return 5;
    if (strcmp(reg, "$a2") == 0 || strcmp(reg, "$6") == 0) return 6;
    if (strcmp(reg, "$a3") == 0 || strcmp(reg, "$7") == 0) return 7;
    if (strcmp(reg, "$t0") == 0 || strcmp(reg, "$8") == 0) return 8;
    if (strcmp(reg, "$t1") == 0 || strcmp(reg, "$9") == 0) return 9;
    if (strcmp(reg, "$t2") == 0 || strcmp(reg, "$10") == 0) return 10;
    if (strcmp(reg, "$t3") == 0 || strcmp(reg, "$11") == 0) return 11;
    if (strcmp(reg, "$t4") == 0 || strcmp(reg, "$12") == 0) return 12;
    if (strcmp(reg, "$t5") == 0 || strcmp(reg, "$13") == 0) return 13;
    if (strcmp(reg, "$t6") == 0 || strcmp(reg, "$14") == 0) return 14;
    if (strcmp(reg, "$t7") == 0 || strcmp(reg, "$15") == 0) return 15;
    if (strcmp(reg, "$s0") == 0 || strcmp(reg, "$16") == 0) return 16;
    if (strcmp(reg, "$s1") == 0 || strcmp(reg, "$17") == 0) return 17;
    if (strcmp(reg, "$s2") == 0 || strcmp(reg, "$18") == 0) return 18;
    if (strcmp(reg, "$s3") == 0 || strcmp(reg, "$19") == 0) return 19;
    if (strcmp(reg, "$s4") == 0 || strcmp(reg, "$20") == 0) return 20;
    if (strcmp(reg, "$s5") == 0 || strcmp(reg, "$21") == 0) return 21;
    if (strcmp(reg, "$s6") == 0 || strcmp(reg, "$22") == 0) return 22;
    if (strcmp(reg, "$s7") == 0 || strcmp(reg, "$23") == 0) return 23;
    if (strcmp(reg, "$t8") == 0 || strcmp(reg, "$24") == 0) return 24;
    if (strcmp(reg, "$t9") == 0 || strcmp(reg, "$25") == 0) return 25;
    if (strcmp(reg, "$k0") == 0 || strcmp(reg, "$26") == 0) return 26;
    if (strcmp(reg, "$k1") == 0 || strcmp(reg, "$27") == 0) return 27;
    if (strcmp(reg, "$gp") == 0 || strcmp(reg, "$28") == 0) return 28;
    if (strcmp(reg, "$sp") == 0 || strcmp(reg, "$29") == 0) return 29;
    if (strcmp(reg, "$fp") == 0 || strcmp(reg, "$30") == 0) return 30;
    if (strcmp(reg, "$ra") == 0 || strcmp(reg, "$31") == 0) return 31;
    return 1;
}

const char* getRegistorName(int reg) {
    switch(reg) {
        case 0: return "$zero";
        case 1: return "$at";
        case 2: return "$v0";
        case 3: return "$v1";
        case 4: return "$a0";
        case 5: return "$a1";
        case 6: return "$a2";
        case 7: return "$a3";
        case 8: return "$t0";
        case 9: return "$t1";
        case 10: return "$t2";
        case 11: return "$t3";
        case 12: return "$t4";
        case 13: return "$t5";
        case 14: return "$t6";
        case 15: return "$t7";
        case 16: return "$s0";
        case 17: return "$s1";
        case 18: return "$s2";
        case 19: return "$s3";
        case 20: return "$s4";
        case 21: return "$s5";
        case 22: return "$s6";
        case 23: return "$s7";
        case 24: return "$t8";
        case 25: return "$t9";
        case 26: return "$k0";
        case 27: return "$k1";
        case 28: return "$gp";
        case 29: return "$sp";
        case 30: return "$fp";
        case 31: return "$ra";
        default: return "$0";
    }
}

void removeCommas(char *str) {
    int i = 0, j = 0;
    while (str[i]) {
        if (str[i] != ',') {
            str[j++] = str[i];
        }
        i++;
    }
    str[j] = '\0';
}

typedef struct {
    int rd;
    int rs;
    int rt;
    int shamt;
} OperandR;

typedef struct {
    int rt;
    int rs;
    int imm;
} OperandI;

typedef struct {
    int target;
} OperandJ;

OperandR parseRType(const char *ops, int isSLL) {
    OperandR operand;
    char rdVal[20], rsVal[20], rtVal[20];
    int shamtVal;
    
    if (isSLL) {
        sscanf(ops, "%s %s %d", rdVal, rtVal, &shamtVal);
        operand.rd = getRegistor(rdVal);
        operand.rt = getRegistor(rtVal);
        operand.rs = 0;
        operand.shamt = shamtVal;
    } else {
        sscanf(ops, "%s %s %s", rdVal, rsVal, rtVal);
        operand.rd = getRegistor(rdVal);
        operand.rs = getRegistor(rsVal);
        operand.rt = getRegistor(rtVal);
        operand.shamt = 0;
    }
    
    return operand;
}

OperandI parseIType(const char *ops, const char *instr) {
    OperandI operand;
    char rtVal[20], rsVal[20], temp[100];
    int immVal;
    
    strcpy(temp, ops);
    
    if (strchr(temp, '(') != NULL) {
        char *paren = strchr(temp, '(');
        sscanf(temp, "%s %d", rtVal, &immVal);
        sscanf(paren, "(%s", rsVal);
        rsVal[strlen(rsVal)-1] = '\0';
        
        operand.rt = getRegistor(rtVal);
        operand.rs = getRegistor(rsVal);
        operand.imm = immVal & 0xFFFF;
    } else {
        sscanf(ops, "%s %s %d", rtVal, rsVal, &immVal);
        operand.rt = getRegistor(rtVal);
        operand.rs = getRegistor(rsVal);
        operand.imm = immVal & 0xFFFF;
    }
    
    return operand;
}

OperandJ parseJType(const char *ops) {
    OperandJ operand;
    int address;
    sscanf(ops, "%d", &address);
    operand.target = (address >> 2) & 0x3FFFFFF;

    return operand;
}

typedef struct {
    const char *name;
    int type;
    int opcode;
    int funct;
    int isSLL;
} InstructionInfo;

InstructionInfo instrTable[] = {
    {"sll", 0, 0, 0x00, 1},
    {"addu", 0, 0, 0x21, 0},
    {"slt", 0, 0, 0x2A, 0},
    {"andi", 1, 0x0C, 0, 0},
    {"lw", 1, 0x23, 0, 0},
    {"sw", 1, 0x2B, 0, 0},
    {"bne", 1, 0x05, 0, 0}, 
    {"j", 2, 0x02, 0, 0},
    {NULL, 0, 0, 0, 0} 
};

InstructionInfo* findInstruction(const char *name) {
    for (int i = 0; instrTable[i].name != NULL; i++) {
        if (strcmp(instrTable[i].name, name) == 0) {
            return &instrTable[i];
        }
    }
    return NULL;
}

int encodeRType(OperandR op, InstructionInfo *info) {
    return (info->opcode << 26) | (op.rs << 21) | (op.rt << 16) | 
           (op.rd << 11) | (op.shamt << 6) | info->funct;
}

int encodeIType(OperandI op, InstructionInfo *info) {
    return (info->opcode << 26) | (op.rs << 21) | (op.rt << 16) | op.imm;
}

int encodeJType(OperandJ op, InstructionInfo *info) {
    return (info->opcode << 26) | op.target;
}

int assembleInstruction(const char *instr, const char *ops) {
    char *opCode = malloc(strlen(ops) + 1);
    strcpy(opCode, ops);
    removeCommas(opCode);
    trim(opCode);
    
    InstructionInfo *info = findInstruction(instr);
    if (!info) {
        free(opCode);
        return 0;
    }
    
    int result = 0;
    
    if (info->type == 0) {
        OperandR operand = parseRType(opCode, info->isSLL);
        result = encodeRType(operand, info);
    }
    else if (info->type == 1) {
        OperandI operand = parseIType(opCode, instr);
        result = encodeIType(operand, info);
    }
    else if (info->type == 2) {
        OperandJ operand = parseJType(opCode);
        result = encodeJType(operand, info);
    }
    
    free(opCode);
    return result;
}

int isInstruction(const char *word) {
    const char *validInst[] = {"sll", "andi", "addu", "slt", "lw", "sw", "bne", "j"};
    for (int i = 0; i < 8; i++) {
        if (strcmp(word, validInst[i]) == 0) {
            return 1;
        }
    }
    return 0;
}

void parseAssemblyFile(const char *filename) {
    FILE *file = fileOpen(filename, "r");
    
    char line[maxLength];
    int address = memory;
    
    while (fileGets(line, sizeof(line), file)) {
        trim(line);
        
        if (strlen(line) == 0 || line[0] == '#') continue;
        
        if (strcmp(line, ".text") == 0 || strcmp(line, ".data") == 0) continue;
        
        char *space = strchr(line, ' ');
        char *colon = strchr(line, ':');
        
        char firstWord[50];
        if (space != NULL) {
            strncpy(firstWord, line, space - line);
            firstWord[space - line] = '\0';
        } else if (colon != NULL) {
            strncpy(firstWord, line, colon - line);
            firstWord[colon - line] = '\0';
        } else {
            strcpy(firstWord, line);
        }
        
        trim(firstWord);
        
        if (isInstruction(firstWord)) {
            char instr[10], ops[100];
            strcpy(instr, firstWord);
            
            if (space != NULL) {
                strcpy(ops, space + 1);
                trim(ops);
            } else {
                ops[0] = '\0';
            }
            
            if (strlen(ops) > 0) {
                strcpy(instructions[instrCount].instruction, instr);
                strcpy(instructions[instrCount].operands, ops);
                instrCount++;
                address += 4;
            }
        } else if (colon != NULL) {
            char label[50];
            strncpy(label, line, colon - line);
            label[colon - line] = '\0';
            trim(label);
            
            strcpy(labels[labelCount].label, label);
            labels[labelCount].address = address;
            labelCount++;
            
            strcpy(line, colon + 1);
            trim(line);
            
            space = strchr(line, ' ');
            if (space != NULL) {
                strncpy(firstWord, line, space - line);
                firstWord[space - line] = '\0';
            } else {
                strcpy(firstWord, line);
            }
            trim(firstWord);
            
            if (strlen(line) > 0 && isInstruction(firstWord)) {
                char instr[10], ops[100];
                strcpy(instr, firstWord);
                
                if (space != NULL) {
                    strcpy(ops, space + 1);
                    trim(ops);
                } else {
                    ops[0] = '\0';
                }
                
                if (strlen(ops) > 0) {
                    strcpy(instructions[instrCount].instruction, instr);
                    strcpy(instructions[instrCount].operands, ops);
                    instrCount++;
                    address += 4;
                }
            }
        }
    }
    
    fclose(file);
}

void assemble(const char *inputFile, const char *outputFile) {
    parseAssemblyFile(inputFile);
    
    FILE *output = fopen(outputFile, "w");
    for (int i = 0; i < instrCount; i++) {
        int code = assembleInstruction(instructions[i].instruction, instructions[i].operands);
        fprintf(output, "%08x\n", code);
    }
    
    fclose(output);
}

void disassemble(const char *inputFile, const char *outputFile) {
    FILE *input = fopen(inputFile, "r");
    FILE *output = fopen(outputFile, "w");
    
    fprintf(output, ".text\n");

    int code;
    int address = memory;
    int instruction_num = 0;
    
    char line[maxLength];
    while (fgets(line, sizeof(line), input)) {
        trim(line);
        if (strlen(line) == 0) continue;
        
        if (sscanf(line, "%x", &code) != 1) continue;
        
        int opcode = (code >> 26) & 0x3F;
        int rs = (code >> 21) & 0x1F;
        int rt = (code >> 16) & 0x1F;
        int rd = (code >> 11) & 0x1F;
        int shamt = (code >> 6) & 0x1F;
        int funct = code & 0x3F;
        int imm = code & 0xFFFF;
        int target = code & 0x3FFFFFF;
        
        if (instruction_num == 0) {
            fprintf(output, "main:\n");
        }
        
        if (opcode == 0) {
            if (funct == 0) {
                fprintf(output, "  sll %s, %s, %d\n", getRegistorName(rd), 
                       getRegistorName(rt), shamt);
            }
            else if (funct == 33) {
                fprintf(output, "  addu %s, %s, %s\n", getRegistorName(rd), 
                       getRegistorName(rs), getRegistorName(rt));
            }
            else if (funct == 42) {
                fprintf(output, "  slt %s, %s, %s\n", getRegistorName(rd), 
                       getRegistorName(rs), getRegistorName(rt));
            }
        }
        else if (opcode == 2) {
            fprintf(output, "  j %d\n", (target << 2));
        }
        else if (opcode == 5) {
            fprintf(output, "  bne %s, %s, %d\n", getRegistorName(rs), 
                   getRegistorName(rt), (int)imm);
        }
        else if (opcode == 12) {
            fprintf(output, "  andi %s, %s, %d\n", getRegistorName(rt), 
                   getRegistorName(rs), imm);
        }
        else if (opcode == 35) {
            fprintf(output, "  lw %s, %d(%s)\n", getRegistorName(rt), 
                   (int)imm, getRegistorName(rs));
        }
        else if (opcode == 43) {
            fprintf(output, "  sw %s, %d(%s)\n", getRegistorName(rt), 
                   (int)imm, getRegistorName(rs));
        }
        
        address += 4;
        instruction_num++;
    }
    
    fclose(input);
    fclose(output);
}

int main(int argc, char *argv[]) {
    const char *mode = argv[1];
    const char *inputFile = argv[2];
    const char *outputFile = argv[3];
    
    if (strcmp(mode, "-a") == 0) {
        assemble(inputFile, outputFile);
    }
    else if (strcmp(mode, "-d") == 0) {
        disassemble(inputFile, outputFile);
    }
    
    return 0;
}

// ./mips -a input.asm output.hex   # assemble
// ./mips -d input.hex output.asm   # disassemble
// gcc -std=c99 -Wall -O2 -o mips mips.c # compile