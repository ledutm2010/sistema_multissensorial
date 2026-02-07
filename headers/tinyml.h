#ifndef TINYML_H
#define TINYML_H

typedef enum {
    DIA_QUENTE_SECO  = 0,
    DIA_QUENTE_UMIDO = 1,
    DIA_FRIO_SECO   = 2,
    DIA_FRIO_UMIDO   = 3,
    NOITE_FRIA_SECA  = 4,
    NOITE_FRIA_UMIDA = 5,
    NOITE_QUENTE_SECA = 6,
    NOITE_QUENTE_UMIDA = 7
} ambiente_t;

typedef struct {
    float temperatura;
    float umidade;
    float luminosidade;
} tinyml_input_t;

ambiente_t tinyml_predict(const tinyml_input_t *in);

#endif
