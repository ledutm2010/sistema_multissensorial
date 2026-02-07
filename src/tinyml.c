#include "headers/tinyml.h"

ambiente_t tinyml_predict(const tinyml_input_t *in)
{
    float temperatura = in->temperatura;
    float umidade = in->umidade;
    float luminosidade = in->luminosidade;

    if (umidade <= 63.0f) {
        if (temperatura <= 27.4f) {
            if (luminosidade <= 20.0f) {
                return NOITE_FRIA_SECA;   
            } else {
                return DIA_FRIO_SECO;    
            }
        } else { 
            if (luminosidade <= 20.0f) {
                return NOITE_QUENTE_SECA; 
            } else {
                return DIA_QUENTE_SECO;   
            }
        }
    } else { 
        if (temperatura <= 27.4f) {
            if (luminosidade <= 20.0f) {
                return NOITE_FRIA_UMIDA;  
            } else {
                return DIA_FRIO_UMIDO;   
            }
        } else { 
            if (luminosidade <= 20.0f) {
                return NOITE_QUENTE_UMIDA; 
            } else {
                return DIA_QUENTE_UMIDO;  
            }
        }
    }
}

