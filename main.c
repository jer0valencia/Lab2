#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"

// ================= PINES =================

int filas[8] = {22,21,19,18,23,33,32,26};
int columnas[8] = {5,17,16,15,25,27,14,13};

#define BTN_A_DER 39
#define BTN_A_IZQ 36
#define BTN_B_DER 34
#define BTN_B_IZQ 35

// ================= VARIABLES =================

uint8_t imagen[8][8] = {0};

// Paletas
int centro_P1 = 3;
int centro_P2 = 3;

// Pelota
int ballx = 3;
int bally = 4;
int dx = 1;
int dy = 1;

// Contadores
int contador_palas = 0;
int contador_pelota = 0;
int contador_rebotes = 0;
int r=0;

// ================= FUNCIONES =================

void init_gpio()
{
    gpio_config_t io_conf = {
        .mode = GPIO_MODE_OUTPUT,
        .pull_down_en = 0,
        .pull_up_en = 0,
        .intr_type = GPIO_INTR_DISABLE
    };

    for(int i=0;i<8;i++){
        io_conf.pin_bit_mask = (1ULL << filas[i]);
        gpio_config(&io_conf);

        io_conf.pin_bit_mask = (1ULL << columnas[i]);
        gpio_config(&io_conf);
    }

    gpio_config_t btn_conf = {
        .pin_bit_mask = (1ULL<<BTN_A_DER) | (1ULL<<BTN_A_IZQ) |
                        (1ULL<<BTN_B_DER) | (1ULL<<BTN_B_IZQ),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE
    };
    gpio_config(&btn_conf);
}

void apagar_todo()
{
    for(int i=0;i<8;i++){
        gpio_set_level(filas[i], 0);
        gpio_set_level(columnas[i], 0);
    }
}

void limpiar_matriz()
{
    for(int y=0;y<8;y++){
        for(int x=0;x<8;x++){
            imagen[y][x] = 0;
        }
    }
}

// ================= PALAS =================

void actualizar_paletas()
{

    if(gpio_get_level(BTN_A_DER) == 0 && centro_P1 < 6) centro_P1++;
    else if(gpio_get_level(BTN_A_IZQ) == 0 && centro_P1 > 1) centro_P1--;

    if(gpio_get_level(BTN_B_DER) == 0 && centro_P2 < 6) centro_P2++;
    else if(gpio_get_level(BTN_B_IZQ) == 0 && centro_P2 > 1) centro_P2--;
}

// ================= PELOTA =================

void actualizar_pelota()
{
    contador_pelota++;

    // Movimiento
    ballx += dx;
    bally += dy;

    // Rebote paredes laterales
    if(ballx <= 0){
        ballx = 0;
        dx = -dx;
        contador_rebotes++;

    }
    if(ballx >= 7){
        ballx = 7;
        dx = -dx;
        contador_rebotes++;
    }

    // Rebote arriba
    if(bally == 1){
        if(ballx >= centro_P1-1 && ballx <= centro_P1+1){
            int offset = ballx - centro_P1;
            dx = offset;
            dy = 1;
            contador_rebotes++;
        }
    }

    // Rebote abajo
    if(bally == 6){
        if(ballx >= centro_P2-1 && ballx <= centro_P2+1){
            int offset = ballx - centro_P2;
            dx = offset;
            dy = -1;
            contador_rebotes++;
        }
    }

    // Reset
    if(bally <= 0 || bally >= 7){
        ballx = 3;
        bally = 4;
        dx = 0;
        dy = 0;
        r=1;
        contador_rebotes=0;

        
    }
    if (r == 1 && 
       (gpio_get_level(BTN_A_DER) == 0 ||
        gpio_get_level(BTN_A_IZQ) == 0 ||
        gpio_get_level(BTN_B_DER) == 0 ||
        gpio_get_level(BTN_B_IZQ) == 0)){
            dx = 1;
            dy = 1;
            r=0;
        }
}

// ================= DIBUJO =================

void dibujar()
{
    for(int i = -1; i <= 1; i++){
        imagen[0][centro_P1 + i] = 1;
        imagen[7][centro_P2 + i] = 1;
    }

    imagen[bally][ballx] = 1;
}

// ================= DISPLAY =================

void mostrar_matriz()
{
    for(int f = 0; f < 8; f++)
    {
        apagar_todo();

        gpio_set_level(filas[f], 1);

        for(int c = 0; c < 8; c++){
            gpio_set_level(columnas[c], imagen[f][c]);
        }

        vTaskDelay(pdMS_TO_TICKS(2));
    }
}

// ================= MAIN =================

void app_main()
{
    init_gpio();

    while(1)
    {
        contador_pelota++;
        contador_palas++;
        if(contador_pelota >= 2000-contador_rebotes*100){
            limpiar_matriz();

            
            actualizar_pelota();

            dibujar();
            contador_pelota = 0;
        }
        if (contador_palas >= 1000){
            actualizar_paletas();
            contador_palas = 0;
        }
        limpiar_matriz();
        dibujar();
        mostrar_matriz();
    }
}